"""Offline tests of the public game ABI. Run with python tests/test_engine.py."""

import ctypes as ct
import unittest

from xtensa import Xtensa

BASE = 0x1000
READY, SWAP, REJECT, CLEAR, FALL, MIX, WON, LOST = range(8)


class Game(ct.LittleEndianStructure):
    # Same layout as engine.h, backed by the interpreter's memory.
    _fields_ = [(key, ct.c_uint8 * 56) for key in ('tiles', 'marked', 'drop')] + [
        (key, ct.c_uint32) for key in (
            'rng score moves goal chain level hintA hintB award cleared special '
            'phase from_ to duration colors'
        ).split()
    ] + [(key, ct.c_uint8 * 56) for key in ('power', 'born', 'fired', 'target')] + [
        ('combo', ct.c_uint32), ('shape', ct.c_uint8 * 56), ('queue', ct.c_uint8 * 56)
    ]


# No two equal neighbors, even two places apart. Color 6 is free for fixtures.
LATIN = [(2 * (i // 8) + i % 8) % 5 + 1 for i in range(56)]
PAIRS = ([(i, i + 1) for i in range(56) if i % 8 < 7] +
         [(i, i + 8) for i in range(48)])
TRIPLES = ([(i, i + 1, i + 2) for i in range(56) if i % 8 < 6] +
           [(i, i + 8, i + 16) for i in range(40)])


def swapped(tiles, a, b):
    copy = list(tiles)
    copy[a], copy[b] = copy[b], copy[a]
    return copy


def has_match(tiles):
    return any(tiles[i] and tiles[i] == tiles[j] == tiles[k] for i, j, k in TRIPLES) or any(
        tiles[i] and tiles[i] == tiles[i+1] == tiles[i+8] == tiles[i+9]
        for i in range(48) if i % 8 < 7)


class EngineTests(unittest.TestCase):
    def setUp(self):
        self.cpu = Xtensa()
        self.game = Game.from_buffer(self.cpu.mem, BASE)
        self.assertEqual(ct.sizeof(Game), 572)
        self.end = BASE + ct.sizeof(Game)
        self.guard = b'\xA5' * 64
        self.cpu.mem[BASE - 64:self.end + 64] = self.guard + b'\xA5' * 572 + self.guard

    def call(self, name, *args):
        result = self.cpu.call(name, BASE, *args)
        self.assertEqual(self.cpu.mem[BASE - 64:BASE], self.guard)
        self.assertEqual(self.cpu.mem[self.end:self.end + 64], self.guard)
        return result

    def assert_playable(self):
        g = self.game
        self.assertTrue(all(0 <= n <= g.colors and (n == 0) == (p == 5) and 0 <= p <= 5
                            for n, p in zip(g.tiles, g.power)))
        self.assertFalse(has_match(g.tiles))
        self.assertIn(tuple(sorted((g.hintA, g.hintB))), PAIRS)
        a, b = g.power[g.hintA], g.power[g.hintB]
        self.assertTrue(max(a, b) >= 4 or min(a, b) > 0 or has_match(swapped(g.tiles, g.hintA, g.hintB)))

    def test_deal_and_hints(self):
        g = self.game
        for level in range(14):  # includes both clamped ends
            with self.subTest(level=level):
                self.call('sr_start', level, level * 1234567)
                self.assertEqual(g.level, max(1, min(level, 12)))
                self.assertEqual(g.colors, 5 if g.level < 5 else 6)
                self.assertTrue(g.moves and g.goal and g.rng)
                self.assertEqual((g.phase, g.score, sum(g.marked)), (MIX, 0, 0))
                self.assertEqual(list(g.drop), [7] * 56)
                self.assert_playable()
                self.call('sr_step')
                self.assertEqual(g.phase, READY)

    def test_invalid_and_unproductive_swaps(self):
        g = self.game
        self.call('sr_start', 1, 42)
        self.assertFalse(self.call('sr_swap', 0, 1))  # still mixing
        self.call('sr_step')
        initial = bytes(g)
        for a, b in [(-1, 0), (55, 56), (7, 8), (8, 7), (9, 9), (10, 12), (0, 9)]:
            self.assertFalse(self.call('sr_swap', a, b))
            self.assertEqual(bytes(g), initial)
        before, moves = list(g.tiles), g.moves
        a, b = next((a, b) for a, b in PAIRS if before[a] != before[b]
                    and not has_match(swapped(before, a, b)))
        self.assertTrue(self.call('sr_swap', a, b))
        self.assertEqual(g.phase, SWAP)
        self.assertFalse(self.call('sr_swap', 0, 1))
        self.call('sr_step')
        self.assertEqual((g.phase, list(g.tiles)), (REJECT, swapped(before, a, b)))
        self.call('sr_step')
        self.assertEqual((g.phase, list(g.tiles), g.moves, g.score), (READY, before, moves, 0))

    def test_dead_board_remixes_for_free(self):
        g = self.game
        self.call('sr_start', 6, 123)
        self.assertFalse(any(has_match(swapped(LATIN, a, b)) for a, b in PAIRS))
        g.tiles[:], g.phase, g.score = LATIN, FALL, 70
        moves = g.moves
        self.call('sr_step')
        self.assertEqual((g.phase, g.moves, g.score), (MIX, moves, 70))
        self.assert_playable()

    def fixture(self, pattern=()):
        self.call('sr_start', 12, 42)
        g = self.game
        g.tiles[:] = [6 if i in pattern else v for i, v in enumerate(LATIN)]
        g.phase = READY
        return g

    def marked(self):
        return {i for i, v in enumerate(self.game.marked) if v}

    def test_creation_and_cascade_scoring(self):
        for chain, (pattern, kind, anchor) in enumerate([
            ({2, 3, 4}, 0, None),
            ({3, 11, 19, 27}, 1, 3),
            ({27, 28, 29, 30}, 2, 27),
            ({26, 27, 28, 19, 35}, 3, 27),
            ({26, 27, 28, 35, 43}, 3, 27),
            ({27, 28, 29, 35, 43}, 3, 27),
            ({46, 47, 54, 55}, 4, 46),
            ({0, 1, 2, 3, 4}, 5, 0),
            ({1, 9, 17, 25, 33, 41}, 5, 1),
        ]):
            with self.subTest(pattern=pattern):
                g = self.fixture(pattern)
                g.phase, g.chain, g.score = FALL, chain, 100
                self.call('sr_step')
                expected = pattern - {anchor}
                self.assertEqual(self.marked(), expected)
                self.assertEqual((g.phase, g.cleared, g.special), (CLEAR, len(expected), 6 if kind else 0))
                self.assertEqual(sum(g.born), kind)
                points = 10 * len(expected) * min(chain + 1, 5)
                self.assertEqual((g.award, g.score, g.chain, g.moves), (points, 100 + points, chain + 1, 18))
                if kind:
                    self.assertEqual(g.born[anchor], kind)
                    dst = anchor + 8 * len(expected.intersection(range(anchor+8, 56, 8)))
                    self.call('sr_step')
                    self.assertEqual((g.power[dst], g.tiles[dst]), (kind, 0 if kind == 5 else 6))

    def test_special_pairs_both_directions(self):
        for left in (0, 26, 54):
            for a in range(1, 6):
                for b in range(a, 6):
                    for first in (left, left+1):
                        with self.subTest(left=left, a=a, b=b, first=first):
                            g = self.fixture()
                            for i, p in ((left, a), (left+1, b)):
                                g.power[i] = p
                                if p == 5:
                                    g.tiles[i] = 0
                            dest = 2 * left + 1 - first
                            self.assertTrue(self.call('sr_swap', first, dest))
                            self.call('sr_step')
                            code = 10 * (1 if a == 2 else a) + (1 if b == 2 else b)
                            self.assertEqual((g.phase, g.combo, g.moves), (CLEAR, code, 17))
                            self.assertEqual((g.fired[left], g.fired[left+1]), (b, a))
                            self.assertEqual((g.cleared, g.score), (len(self.marked()), len(self.marked()) * 10))
                            self.assertTrue({left, left+1} <= self.marked())
                            if code == 55:
                                self.assertEqual(g.cleared, 56)
                            if code == 44:
                                self.assertEqual(sum(bool(t) for t in g.target), 3)
                            if code in (11, 13, 33):
                                expected = set()
                                for i in range(56):
                                    dx = abs(i % 8 - dest % 8)
                                    dy = abs(i // 8 - dest // 8)
                                    hit = max(dx, dy) <= 2 if code == 33 else min(dx, dy) <= int(code == 13)
                                    if hit:
                                        expected.add(i)
                                self.assertEqual(self.marked(), expected)

    def test_chained_powers_and_newborn_survivor(self):
        g = self.fixture({26, 27, 28, 29})
        g.phase = FALL
        g.power[29], g.power[24], g.power[0] = 1, 2, 3
        self.call('sr_step')
        self.assertEqual((g.fired[29], g.fired[24], g.fired[0]), (1, 2, 3))
        expected = set(range(24, 32)) | set(range(0, 56, 8)) | {1, 9}
        self.assertEqual(self.marked(), expected - {26})
        self.assertEqual(g.born[26], 2)
        self.call('sr_step')
        self.assertEqual(sum(g.power), 2)

    def test_compaction_and_fall_distances(self):
        self.call('sr_start', 7, 89)
        g = self.game
        g.phase = CLEAR
        g.tiles[:] = LATIN
        holes = set(range(0, 56, 8)) | {1, 50, 19, 35, 51, 12, 20, 28, 36, 44}
        g.marked[:] = [int(i in holes) for i in range(56)]
        self.call('sr_step')
        self.assertEqual(g.phase, FALL)
        self.assertTrue(all(1 <= n <= g.colors for n in g.tiles))
        for x in range(8):
            column = list(range(x, 56, 8))
            kept = [i for i in column if i not in holes]
            count = 7 - len(kept)
            self.assertEqual([g.drop[i] for i in column[:count]], [count] * count)
            for src, dst in zip(kept, column[count:]):
                self.assertEqual((g.tiles[dst], g.drop[dst]), (LATIN[src], (dst - src) // 8))

    def test_seeded_rounds_and_last_move(self):
        g = self.game
        # The last seed opens with a three, then a cascade that crosses 40.
        for level, seed, final in [(1, 17, None), (12, 71, None),
                                   (12, 0x12345678, WON), (12, 0x12345678, LOST)]:
            with self.subTest(level=level, seed=seed, final=final):
                self.call('sr_start', level, seed)
                if final:
                    g.moves, g.goal = 1, 40 if final == WON else 999999
                for _ in range(300):
                    if g.phase in (WON, LOST):
                        break
                    if g.phase == READY:
                        self.assert_playable()
                        moves = g.moves
                        self.assertTrue(self.call('sr_swap', g.hintA, g.hintB))
                        self.call('sr_step')
                        self.assertEqual((g.phase, g.moves, g.chain), (CLEAR, moves - 1, 1))
                        if final:
                            self.assertLess(g.score, g.goal)
                    else:
                        self.call('sr_step')
                self.assertEqual(g.phase, WON if g.score >= g.goal else LOST)
                if final or g.phase == LOST:
                    self.assertEqual(g.moves, 0)
                if final:
                    self.assertEqual(g.phase, final)
                    self.assertGreater(g.chain, 1)
                state = bytes(g)
                self.call('sr_step')
                self.assertEqual(bytes(g), state)


if __name__ == '__main__':
    unittest.main()
