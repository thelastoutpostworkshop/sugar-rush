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
    return any(tiles[i] == tiles[j] == tiles[k] for i, j, k in TRIPLES)


class EngineTests(unittest.TestCase):
    def setUp(self):
        self.cpu = Xtensa()
        self.game = Game.from_buffer(self.cpu.mem, BASE)
        self.assertEqual(ct.sizeof(Game), 232)
        self.end = BASE + ct.sizeof(Game)
        self.guard = b'\xA5' * 64
        self.cpu.mem[BASE - 64:self.end + 64] = self.guard + b'\xA5' * 232 + self.guard

    def call(self, name, *args):
        result = self.cpu.call(name, BASE, *args)
        self.assertEqual(self.cpu.mem[BASE - 64:BASE], self.guard)
        self.assertEqual(self.cpu.mem[self.end:self.end + 64], self.guard)
        return result

    def assert_playable(self):
        g = self.game
        self.assertTrue(all(1 <= n <= g.colors for n in g.tiles))
        self.assertFalse(has_match(g.tiles))
        self.assertIn(tuple(sorted((g.hintA, g.hintB))), PAIRS)
        self.assertTrue(has_match(swapped(g.tiles, g.hintA, g.hintB)))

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

    def test_clear_sets_and_cascade_scoring(self):
        g = self.game
        row, col = set(range(24, 32)), set(range(3, 56, 8))
        # Insert only color 6. Explicit expected sets avoid mirroring sr_scan.
        cross = {26, 27, 28, 19, 35}
        five = {0, 1, 2, 3, 4, 55}
        six = {1, 9, 17, 25, 33, 41, 54}
        for chain, placed, expected, special in [
            (0, cross, cross, 0),
            (1, {27, 28, 29, 30}, row, 1),
            (2, {27, 35, 43, 51}, col, 1),
            (3, five, five, 2),
            (4, six, six, 2),
            (8, {24, 25, 26, 27, 3, 11, 19, 35, 55}, row | {3, 11, 19, 35, 55}, 3),
        ]:
            with self.subTest(chain=chain):
                self.call('sr_start', 12, 42)
                g.tiles[:] = [6 if i in placed else value for i, value in enumerate(LATIN)]
                g.phase, g.chain, g.score = FALL, chain, 100
                moves = g.moves
                self.call('sr_step')
                self.assertEqual({i for i, v in enumerate(g.marked) if v}, expected)
                self.assertEqual((g.phase, g.cleared, g.special), (CLEAR, len(expected), special))
                points = 10 * len(expected) * min(chain + 1, 5)
                self.assertEqual((g.award, g.score, g.chain, g.moves),
                                 (points, 100 + points, chain + 1, moves))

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
