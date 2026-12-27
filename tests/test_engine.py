"""Offline tests of the public game ABI. Run with python tests/test_engine.py."""

import ctypes as ct
import unittest

from xtensa import Xtensa

BASE = 0x1000
READY, SWAP, REJECT, CLEAR, FALL, MIX, WON, LOST, BONUS, GROW, BELT, STAGE = range(12)
OPEN, GAP, FROST, THICK, CHOC, FRUIT, CAGE, CHEST, GATE, GENERATOR = range(10)
JELLY_GOAL, FROST_GOAL, FRUIT_GOAL, CHOC_GOAL = 0, 7, 8, 9
HAMMER, SWITCH, SHUFFLE = 1, 2, 3
NONE, MAKE_BEAM, MAKE_NOVA, MAKE_PRISM, MAKE_COMBO, GLAZE, RESCUE = range(7)
LEVELS = 200


class Game(ct.LittleEndianStructure):
    # Same layout as engine.h, backed by the interpreter's memory.
    _fields_ = [(key, ct.c_uint8 * 56) for key in ('tiles', 'marked', 'drop')] + [
        (key, ct.c_uint32) for key in (
            'rng score moves goal chain level hintA hintB award cleared special '
            'phase from_ to duration colors'
        ).split()
    ] + [(key, ct.c_uint8 * 56) for key in ('power', 'born', 'fired', 'target')] + [
        ('combo', ct.c_uint32)
    ] + [(key, ct.c_uint8 * 56) for key in ('shape', 'queue', 'kind', 'jelly', 'hit')] + [
        ('left', ct.c_uint32 * 13), ('total', ct.c_uint32 * 13)
    ] + [(key, ct.c_uint32) for key in (
        'stars star2 star3 boosters action bonus grew turn gateColor beltStart portalIn portalOut '
        'paid expired stages difficulty roundCombos roundCleared roundChain recorded'
    ).split()] + [(key, ct.c_uint8 * 56) for key in ('item', 'fence', 'belt', 'source', 'delay', 'echo')] + [
        (key, ct.c_uint32) for key in (
            'quest remaining required pairGoal gravity stage bossHP bossMax turns attack revealed freed '
            'continued loadout cycle reserve flags'
        ).split()
    ] + [(key, ct.c_uint8 * 56) for key in ('armor', 'honey', 'glaze', 'rescue', 'feeder', 'portals')]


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


def has_match(tiles, fence=bytes(56)):
    return any(tiles[i] and tiles[i] == tiles[j] == tiles[k] and
               not (fence[i] | fence[j]) & (1 if j == i+1 else 2)
               for i, j, k in TRIPLES) or any(
        tiles[i] and tiles[i] == tiles[i+1] == tiles[i+8] == tiles[i+9] and
        not (fence[i] or fence[i+1] & 2 or fence[i+8] & 1)
        for i in range(48) if i % 8 < 7)


class EngineTests(unittest.TestCase):
    def setUp(self):
        self.cpu = Xtensa()
        self.game = Game.from_buffer(self.cpu.mem, BASE)
        self.assertEqual(ct.sizeof(Game), 1664)
        self.assertEqual((Game.quest.offset, Game.armor.offset), (1260, 1328))
        self.assertEqual((Game.kind.offset, Game.left.offset, Game.stars.offset), (572, 740, 844))
        self.end = BASE + ct.sizeof(Game)
        self.guard = b'\xA5' * 64
        self.cpu.mem[BASE - 64:self.end + 64] = self.guard + b'\xA5' * ct.sizeof(Game) + self.guard

    def call(self, name, *args):
        result = self.cpu.call(name, BASE, *args)
        self.assertEqual(self.cpu.mem[BASE - 64:BASE], self.guard)
        self.assertEqual(self.cpu.mem[self.end:self.end + 64], self.guard)
        return result

    def assert_playable(self):
        g = self.game
        for n, p, k in zip(g.tiles, g.power, g.kind):
            if k and k != CAGE:
                self.assertIn(k, range(GAP, GENERATOR+1))
                self.assertEqual((n, p), (0, 0))
            else:
                self.assertTrue(n <= g.colors and (n == 0) == (p == 5) and p <= 5)
        self.assertFalse(has_match(g.tiles, g.fence))
        self.assertIn(tuple(sorted((g.hintA, g.hintB))), PAIRS)
        self.assertFalse(g.kind[g.hintA] or g.kind[g.hintB])
        self.assertFalse(g.fence[min(g.hintA, g.hintB)] & (1 if abs(g.hintA-g.hintB) == 1 else 2))
        a, b = g.power[g.hintA], g.power[g.hintB]
        self.assertTrue(max(a, b) >= 4 or min(a, b) > 0 or
                        has_match(swapped(g.tiles, g.hintA, g.hintB), g.fence))

    def check_counts(self):
        g = self.game
        kinds = list(g.kind)
        self.assertEqual(g.left[JELLY_GOAL], sum(g.jelly))
        self.assertEqual(g.left[FROST_GOAL], sum(
            (1 if k == FROST and not a else max(a, 2) if k == THICK else 0)
            for k, a in zip(kinds, g.armor)))
        self.assertEqual(g.left[FRUIT_GOAL], kinds.count(FRUIT))
        self.assertEqual(g.left[CHOC_GOAL], kinds.count(CHOC))
        self.assertEqual(g.left[10], kinds.count(CAGE))
        self.assertEqual(g.left[11], list(g.item).count(1))
        self.assertEqual(g.left[12], sum(2 <= t <= 11 for t in g.item))

    def test_deal_and_hints(self):
        g = self.game
        for n in range(LEVELS+2):  # includes both clamped ends
            with self.subTest(level=n):
                level = max(1, min(n, LEVELS))
                self.call('sr_start', n, n * 1234567)
                self.assertEqual(g.level, level)
                self.assertIn(g.colors, (5, 6))
                self.assertTrue(g.moves and g.rng and 0 < g.star2 < g.star3)
                self.assertEqual((g.phase, g.score, sum(g.marked)), (MIX, 0, 0))
                self.assertEqual((g.boosters, g.action, g.stars, g.bonus, g.grew), (7, 0, 0, 0, 0))
                self.assertEqual(list(g.drop), [7] * 56)
                self.assertEqual(list(g.left), list(g.total))
                self.assertFalse(any(g.left[g.colors+1:7]))
                self.assertFalse(any(k and jelly for k, jelly in zip(g.kind, g.jelly)))
                self.assertTrue(all(jelly <= 2 for jelly in g.jelly))
                self.check_counts()
                if level == 1:
                    self.assertEqual((g.moves, g.goal, g.colors), (18, 750, 5))
                if level <= 100:
                    self.assertEqual(bool(g.goal), level <= 3)
                    self.assertEqual(any(g.left), level > 3)
                self.assertTrue(any(g.left) or g.goal or g.remaining or g.bossHP)
                self.assertEqual(g.remaining, g.required)
                self.assertEqual(g.bossHP, g.bossMax)
                self.assertEqual(g.bossMax, 10 if level % 10 == 0 and level < 200 else 0)
                self.assertLessEqual(g.gravity, 4)
                if 4 <= level <= 6:
                    self.assertEqual(max(g.jelly), 1)
                elif 7 <= level <= 9:
                    self.assertTrue(any(g.left[1:7]))
                elif 10 <= level <= 12:
                    self.assertIn(2, g.jelly)
                elif 13 <= level <= 15:
                    self.assertGreater(g.left[FROST_GOAL], 0)
                elif 16 <= level <= 18:
                    self.assertIn(GAP, g.kind)
                elif 19 <= level <= 21:
                    self.assertIn(FRUIT, g.kind)
                elif 22 <= level <= 24:
                    self.assertIn(CHOC, g.kind)
                elif 25 <= level <= 30:
                    self.assertGreaterEqual(sum(bool(x) for x in g.left), 2)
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
        # Isolate match geometry from the campaign levels and their terrain.
        g = self.game
        ct.memset(ct.addressof(g), 0, ct.sizeof(Game))
        g.rng, g.level, g.moves, g.colors = 0x12345678, 1, 18, 6
        g.goal, g.star2, g.star3, g.boosters = 1300, 1500, 2000, 7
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

    def block(self, i, k):
        g = self.game
        g.kind[i], g.tiles[i], g.power[i] = k, 0, 0
        if k != GAP:
            goal = {FROST: FROST_GOAL, THICK: FROST_GOAL, CHOC: CHOC_GOAL, FRUIT: FRUIT_GOAL}[k]
            g.left[goal] += 2 if k == THICK else 1
            g.total[goal] = g.left[goal]

    def settle(self):
        phases = []
        for _ in range(256):
            if self.game.phase in (READY, WON, LOST):
                self.assertFalse(self.game.duration)
                return phases
            self.assertGreater(self.game.duration, 0)
            phases.append(self.game.phase)
            self.call('sr_step')
        self.fail('animation step limit')

    def test_terrain_locks_and_invalid_boosters(self):
        for kind in (GAP, FROST, THICK, CHOC, FRUIT):
            with self.subTest(kind=kind):
                g = self.fixture()
                self.block(27, kind)
                g.power[26] = 4  # A normally legal Fin swap
                snapshot = bytes(g)
                for a, b in [(26, 27), (27, 26), (35, 27), (27, 35)]:
                    self.assertFalse(self.call('sr_swap', a, b))
                    self.assertFalse(self.call('sr_boost', SWITCH, a, b))
                if kind in (GAP, FRUIT):
                    self.assertFalse(self.call('sr_boost', HAMMER, 27, 0))
                self.assertEqual(bytes(g), snapshot)
        g = self.fixture()
        snapshot = bytes(g)
        for action, a, b in [(0, 0, 1), (4, 0, 1), (HAMMER, 56, 0), (HAMMER, -1, 0),
                             (SWITCH, 7, 8), (SWITCH, 12, 12), (SWITCH, 2, 4), (SWITCH, 55, 56)]:
            self.assertFalse(self.call('sr_boost', action, a, b))
            self.assertEqual(bytes(g), snapshot)

    def test_adjacent_and_direct_blocker_hits(self):
        g = self.fixture({26, 27, 28})
        for i, kind in [(19, FROST), (35, THICK), (29, CHOC), (17, CHOC)]:
            self.block(i, kind)
        g.phase = FALL
        self.call('sr_step')
        self.assertEqual((g.phase, g.kind[19], g.kind[35], g.kind[29], g.kind[17]),
                         (CLEAR, OPEN, FROST, OPEN, CHOC))
        self.assertEqual({i: k for i, k in enumerate(g.hit) if k}, {19: FROST, 35: THICK, 29: CHOC})
        self.check_counts()
        self.call('sr_step')
        self.assertTrue(g.tiles[19] and g.tiles[29])
        self.assertFalse(g.tiles[17] or g.tiles[35])
        # A Beam hits the same thick blocker directly and from two sides.
        g = self.fixture({26, 27, 28})
        g.power[27] = 1
        self.block(29, GAP)
        self.block(30, THICK)
        g.phase = FALL
        self.call('sr_step')
        self.assertEqual((g.kind[29], g.hit[29], g.kind[30], g.hit[30], g.marked[31]),
                         (GAP, 0, FROST, THICK, 1))
        self.check_counts()
        # Row boundaries are not neighbors.
        g = self.fixture({5, 6, 7})
        self.block(8, FROST)
        g.phase = FALL
        self.call('sr_step')
        self.assertEqual((g.kind[8], g.hit[8]), (FROST, 0))

    def test_jelly_and_color_orders(self):
        g = self.fixture({26, 27, 28})
        g.jelly[26], g.jelly[27] = 1, 2
        g.left[JELLY_GOAL] = g.total[JELLY_GOAL] = 3
        g.left[6] = g.total[6] = 2
        g.left[5] = g.total[5] = 8
        g.phase = FALL
        self.call('sr_step')
        self.assertEqual(list(g.left)[:7], [1, 0, 0, 0, 0, 8, 0])
        self.assertEqual(list(g.total)[:7], [3, 0, 0, 0, 0, 8, 2])
        self.assertEqual((g.jelly[26], g.jelly[27], g.hit[26], g.hit[27]), (0, 1, 1, 1))
        self.call('sr_step')
        self.assertEqual(g.jelly[27], 1)
        self.check_counts()

    def test_fin_prioritizes_objectives_over_distant_power(self):
        for goal in (JELLY_GOAL, FROST_GOAL, CHOC_GOAL, FRUIT_GOAL, 6):
            with self.subTest(goal=goal):
                g = self.fixture({12})
                g.goal = 0
                g.power[26], g.power[55] = 4, 1
                if goal == JELLY_GOAL:
                    g.jelly[12] = 1
                elif goal == FROST_GOAL:
                    self.block(12, FROST)
                elif goal == CHOC_GOAL:
                    self.block(12, CHOC)
                elif goal == FRUIT_GOAL:
                    self.block(4, FRUIT)  # The target must be the candy below it.
                g.left[goal] = g.total[goal] = 1
                self.assertTrue(self.call('sr_swap', 26, 27))
                self.call('sr_step')
                self.assertEqual((g.phase, g.fired[27], g.fired[55]), (CLEAR, 4, 0))
                self.assertEqual({i: source-1 for i, source in enumerate(g.target) if source}, {12: 27})
                self.assertEqual(self.marked(), {12, 26, 27})
                self.assertEqual(g.left[goal], int(goal == FRUIT_GOAL))
                self.check_counts()

    def test_fruit_falls_across_gap_and_exits_once(self):
        g = self.fixture()
        self.block(26, FRUIT)
        self.block(34, GAP)
        for cleared, expected in [(42, [42]), (50, [50])]:
            g.phase = CLEAR
            g.marked[:] = [int(i == cleared) for i in range(56)]
            self.call('sr_step')
            self.assertEqual(g.phase, FALL)
            self.assertEqual([i for i, k in enumerate(g.kind) if k == FRUIT], expected)
            self.assertEqual((g.kind[34], g.tiles[34], g.total[FRUIT_GOAL]), (GAP, 0, 1))
            self.assertTrue(all(bool(n) == (k == OPEN) for n, k in zip(g.tiles, g.kind)))
            self.check_counts()
        self.call('sr_step')  # Check the landing after the Fall animation.
        self.assertEqual((g.phase, g.kind[50], g.hit[50]), (CLEAR, OPEN, FRUIT))
        self.assertEqual((g.left[FRUIT_GOAL], g.total[FRUIT_GOAL]), (0, 1))
        self.call('sr_step')
        self.assertGreater(g.tiles[50], 0)
        self.check_counts()

    def test_segments_compact_around_barriers(self):
        g = self.fixture()
        self.block(25, THICK)
        self.block(41, GAP)
        g.power[1], g.power[33] = 1, 3
        g.marked[17] = g.marked[49] = 1
        g.phase = CLEAR
        self.call('sr_step')
        self.assertEqual((g.kind[25], g.kind[41]), (THICK, GAP))
        self.assertEqual((g.tiles[9], g.tiles[17], g.tiles[49]), (LATIN[1], LATIN[9], LATIN[33]))
        self.assertEqual((g.drop[9], g.drop[17], g.drop[49]), (1, 1, 2))
        self.assertEqual((g.power[9], g.power[49]), (1, 3))
        self.assertTrue(g.tiles[1] and g.tiles[33])
        self.assertFalse(g.power[1] or g.power[33])

    def test_chocolate_spreads_once_per_paid_turn(self):
        # A corner has two neighbors, never the next row's leftmost cell.
        for paid in (False, True):
            g = self.fixture()
            self.block(7, CHOC)
            g.power[55] = 4
            g.turn, g.phase = int(paid), FALL
            self.call('sr_step')
            if paid:
                self.assertEqual(g.phase, GROW)
                self.assertIn(g.grew - 1, (6, 15))
                self.assertEqual(g.kind[g.grew - 1], CHOC)
                self.call('sr_step')
            self.assertEqual((g.phase, g.left[CHOC_GOAL]), (READY, 1 + paid))
            self.check_counts()
            self.assert_playable()
        # Do not spread onto a power or cover a jelly objective.
        g = self.fixture()
        self.block(7, CHOC)
        g.power[6] = 4
        g.jelly[15] = g.left[0] = g.total[0] = 1
        g.phase, g.turn = FALL, 1
        self.call('sr_step')
        self.assertEqual((g.phase, g.power[6], g.jelly[15], g.left[CHOC_GOAL]), (READY, 4, 1, 1))
        self.check_counts()
        # A genuine swap breaks one piece and leaves the distant one alone.
        g = self.fixture({26, 27, 36})
        self.block(19, CHOC)
        self.block(55, CHOC)
        self.assertTrue(self.call('sr_swap', 36, 28))
        phases = self.settle()
        self.assertNotIn(GROW, phases)
        self.assertEqual(g.left[CHOC_GOAL], 1)
        self.check_counts()

    def test_hammer_on_candies_and_blockers(self):
        for kind, after in [(OPEN, OPEN), (FROST, OPEN), (THICK, FROST), (CHOC, OPEN)]:
            with self.subTest(kind=kind):
                g = self.fixture()
                g.power[55] = 4
                if kind:
                    self.block(26, kind)
                else:
                    g.power[26] = 1
                self.assertTrue(self.call('sr_boost', HAMMER, 26, 0))
                self.assertEqual((g.phase, g.boosters, g.moves, g.kind[26]), (CLEAR, 6, 18, after))
                if kind:
                    self.assertEqual(g.hit[26], kind)
                else:
                    self.assertEqual(self.marked(), set(range(24, 32)))
                    self.assertEqual(g.fired[26], 1)
                self.check_counts()
                self.assertFalse(self.call('sr_boost', SHUFFLE, 0, 0))
                self.settle()
                self.assertEqual((g.phase, g.moves), (READY, 18))
                self.assertFalse(self.call('sr_boost', HAMMER, 27, 0))

    def test_switch_matching_and_nonmatching(self):
        for matches in (False, True):
            g = self.fixture({26, 27, 36} if matches else ())
            g.power[55] = 4
            before = list(g.tiles)
            self.assertTrue(self.call('sr_boost', SWITCH, 36, 28))
            self.assertEqual(g.phase, SWAP)
            self.call('sr_step')
            self.assertEqual(g.phase, CLEAR if matches else FALL)
            self.assertEqual(list(g.tiles), swapped(before, 36, 28))
            self.assertEqual(g.score, 30 if matches else 0)
            self.settle()
            self.assertEqual((g.phase, g.moves, g.boosters), (READY, 18, 5))
            self.assertFalse(self.call('sr_boost', SWITCH, 36, 28))

    def test_shuffle_preserves_board_features_only_once(self):
        g = self.fixture()
        self.block(26, GAP)
        self.block(12, THICK)
        self.block(21, FRUIT)
        self.block(44, CHOC)
        g.jelly[0] = g.left[0] = g.total[0] = 2
        g.left[1] = g.total[1] = 5
        g.score = 100
        for i in range(1, 6):
            g.power[i] = i
        g.tiles[5] = 0
        before = Game.from_buffer_copy(g)
        self.assertTrue(self.call('sr_boost', SHUFFLE, 0, 0))
        self.assertEqual((g.phase, g.boosters, g.score, g.moves), (MIX, 3, 100, 18))
        self.assertNotEqual(list(g.tiles), list(before.tiles))
        for key in ('kind', 'jelly', 'left', 'total', 'power'):
            self.assertEqual(list(getattr(g, key)), list(getattr(before, key)), key)
        self.assert_playable()
        self.call('sr_step')
        self.assertFalse(self.call('sr_boost', SHUFFLE, 0, 0))
        self.call('sr_start', 1, 42)
        self.assertEqual(g.boosters, 7)

    def test_all_objectives_required_and_star_thresholds(self):
        for i in range(13):
            g = self.fixture()
            g.phase, g.goal, g.moves, g.score = FALL, 0, 0, 9999
            g.left[i] = g.total[i] = 1
            self.call('sr_step')
            self.assertEqual((g.phase, g.stars), (LOST, 0), i)
        for score, stars in [(1299, 0), (1300, 1), (1499, 1), (1500, 2), (1999, 2), (2000, 3)]:
            g = self.fixture()
            g.phase, g.moves, g.score = FALL, 0, score
            self.call('sr_step')
            self.assertEqual((g.phase, g.stars), (WON if stars else LOST, stars))

    def test_victory_bonus_uses_spare_moves(self):
        g = self.fixture()
        g.phase, g.moves, g.goal, g.total[1] = FALL, 3, 0, 6
        self.call('sr_step')
        self.assertEqual((g.phase, g.moves, g.bonus), (BONUS, 0, 3))
        self.assertEqual(sorted(p for p in g.power if p), [1, 2, 2])
        phases = self.settle()
        self.assertEqual(phases[:3], [BONUS, CLEAR, FALL])
        self.assertEqual(g.phase, WON)
        self.assertGreater(g.score, 0)
        self.assertEqual(g.stars, 1 + (g.score >= g.star2) + (g.score >= g.star3))

    def test_every_fence_edge_in_both_directions(self):
        g = self.fixture()
        for a, b in PAIRS:
            for first, second in ((a, b), (b, a)):
                g.fence[a] = 1 if b-a == 1 else 2
                self.assertFalse(self.call('sr_swap', first, second))
                self.assertFalse(self.call('sr_boost', SWITCH, first, second))
                g.fence[a] = 3 - g.fence[a]
                self.assertTrue(self.call('sr_swap', first, second))
                g.phase = READY
                g.fence[a] = 0
        for shape, i, bit in [((1, 2, 3), 1, 1), ((3, 11, 19), 11, 2),
                              ((1, 2, 9, 10), 2, 2), ((1, 2, 9, 10), 9, 1)]:
            g = self.fixture(shape)
            g.fence[i] = bit
            g.phase = FALL
            self.call('sr_step')
            self.assertNotEqual(g.phase, CLEAR)

    def test_cage_key_gate_and_bomb(self):
        g = self.fixture((26, 27, 28))
        g.kind[26], g.kind[2], g.kind[11] = CAGE, CHEST, GATE
        g.tiles[2] = g.tiles[11] = 0
        g.item[27], g.item[28] = 1, 3
        g.gateColor = 6
        for goal in (6, 10, 11, 12):
            g.left[goal] = g.total[goal] = 1
        self.assertFalse(self.call('sr_swap', 26, 27))
        g.phase = FALL
        self.call('sr_step')
        self.assertFalse(any(g.left))
        self.assertEqual([g.hit[i] for i in (26, 27, 28, 2, 11)], [6, 10, 11, 7, 8])
        self.assertFalse(any(g.kind))
        self.assertFalse(any(g.item))

    def test_countdown_waits_for_paid_turn(self):
        g = self.fixture()
        g.power[55] = 4
        g.item[12] = 2
        g.left[12] = g.total[12] = 1
        g.phase = FALL
        self.call('sr_step')
        self.assertEqual((g.phase, g.expired), (READY, 0))
        g.phase, g.paid = FALL, 1
        self.call('sr_step')
        self.assertEqual((g.phase, g.expired, g.stars), (LOST, 13, 0))

    def test_diagonal_slide_and_portal_keep_identity(self):
        for portal in (False, True):
            g = self.fixture()
            donor = 3 if portal else 17
            if portal:
                g.portalIn, g.portalOut = donor+1, 27
                g.portals[donor] = 27
            else:
                self.block(18, FROST)
            g.power[donor], g.item[donor] = 1, 7
            g.marked[26] = 1
            g.phase = CLEAR
            self.call('sr_step')
            self.assertEqual((g.source[26], g.tiles[26], g.power[26], g.item[26]),
                             (donor+1, LATIN[donor], 1, 7))
            self.assertEqual((sum(g.power), sum(g.item)), (1, 7))

    def test_belt_rolls_once_and_preserves_items(self):
        self.call('sr_start', 51, 122)
        g = self.game
        g.phase, g.paid = FALL, 1
        old = list(g.tiles)
        g.item[g.beltStart-1] = 1
        g.left[11] = g.total[11] = 1
        self.call('sr_step')
        self.assertEqual((g.phase, g.paid), (BELT, 2))
        for i, target in enumerate(g.belt):
            if target:
                self.assertEqual((g.source[target-1], g.tiles[target-1]), (i+1, old[i]))
        self.assertEqual(g.item[g.beltStart], 1)
        self.assertEqual(self.settle().count(BELT), 1)

    def test_ordered_chain_and_second_nova(self):
        g = self.fixture((26, 27, 28))
        g.power[27], g.power[30] = 1, 3
        g.phase = FALL
        self.call('sr_step')
        self.assertLess(g.delay[27], g.delay[30])
        self.assertEqual(g.echo[30], 1)
        self.call('sr_step')
        self.assertEqual(g.phase, FALL)
        self.call('sr_step')
        self.assertEqual((g.phase, g.echo[30]), (CLEAR, 2))
        self.assertTrue({21,22,23,29,30,31,37,38,39} <= self.marked())

    def test_directional_gravity(self):
        # One vacancy. A tagged power must arrive from the correct side
        # and keep its item. In alternating columns the even lanes rise.
        for mode, dst, src in [(0, 27, 19), (1, 27, 35), (2, 27, 28),
                               (3, 27, 26), (4, 26, 34), (4, 27, 19)]:
            with self.subTest(mode=mode, dst=dst):
                g = self.fixture()
                g.gravity, g.phase, g.marked[dst] = mode, CLEAR, 1
                g.power[src], g.item[src] = 1, 12
                self.call('sr_step')
                self.assertEqual((g.phase, g.tiles[dst], g.power[dst], g.item[dst]),
                                 (FALL, LATIN[src], 1, 12))
                self.assertEqual(g.source[dst], src+1)
                self.assertEqual(sum(g.power), 1)
                self.assertEqual(sum(g.item), 12)

    def test_two_independent_portals(self):
        self.call('sr_start', 161, 31)
        g = self.game
        g.phase = CLEAR
        before = list(g.tiles)
        pairs = ((1, 46, 1), (6, 41, 4))
        for src, dst, power in pairs:
            self.assertEqual(g.portals[src], dst+1)
            g.power[src] = power
            g.marked[dst] = 1
        self.call('sr_step')
        for src, dst, power in pairs:
            self.assertEqual((g.source[dst], g.tiles[dst], g.power[dst]),
                             (src+1, before[src], power))

    def test_creation_and_pair_quests(self):
        for quest, pattern in [(MAKE_BEAM, (26, 27, 28, 29)), (MAKE_NOVA, (26, 27, 28, 19, 35)),
                               (MAKE_PRISM, (24, 25, 26, 27, 28))]:
            for target in (quest, 1 + quest % 3):
                g = self.fixture(pattern)
                g.phase, g.quest, g.remaining, g.required = FALL, target, 2, 2
                self.call('sr_step')
                self.assertEqual(g.remaining, 2 - (target == quest))
        for wanted in (11, 13):
            g = self.fixture()
            g.quest, g.pairGoal, g.remaining, g.required = MAKE_COMBO, wanted, 1, 1
            g.power[26], g.power[27] = 1, 3
            self.assertTrue(self.call('sr_swap', 26, 27))
            self.call('sr_step')
            self.assertEqual((g.combo, g.remaining), (13, int(wanted != 13)))

    def test_armor_and_rescue(self):
        for strength in (3, 4, 5):
            g = self.fixture()
            self.block(27, THICK)
            g.armor[27] = g.left[FROST_GOAL] = g.total[FROST_GOAL] = strength
            self.assertTrue(self.call('sr_boost', HAMMER, 27, 0))
            self.assertEqual((g.kind[27], g.left[FROST_GOAL]), (THICK, strength-1))
            self.check_counts()
        g = self.fixture()
        self.block(27, FROST)
        g.quest = RESCUE
        g.rescue[27] = g.required = g.remaining = 1
        self.assertTrue(self.call('sr_boost', HAMMER, 27, 0))
        self.assertEqual((g.rescue[27], g.kind[27], g.remaining, g.freed), (0, OPEN, 0, 28))
        self.check_counts()

    def test_boss_damage_is_per_wave(self):
        g = self.fixture((0, 1, 2, 53, 54, 55))
        g.bossHP = g.bossMax = 10
        g.phase = FALL
        self.call('sr_step')
        self.assertEqual((g.phase, g.cleared, g.bossHP), (CLEAR, 6, 9))
        self.call('sr_step')
        self.assertEqual((g.phase, g.bossHP), (FALL, 9))

    def test_glaze_reaches_only_connected_waves(self):
        # Direct contact or an orthogonal edge carries glaze across every
        # match of the wave, even the distant cells at the top left.
        for start, painted in [(27, 5), (19, 6), (55, 0)]:
            g = self.fixture((0, 1, 2, 26, 27, 28))
            g.quest, g.remaining, g.required = GLAZE, 55, 55
            g.glaze[:] = [2] * 56
            g.glaze[start] = 1
            g.phase = FALL
            self.call('sr_step')
            self.assertEqual((g.remaining, list(g.glaze).count(2)), (55-painted, 55-painted))
            if painted:
                self.assertTrue(all(g.glaze[i] == 1 for i in self.marked()))
            fixed = bytes(g.glaze)
            self.call('sr_step')
            self.assertEqual(bytes(g.glaze), fixed)

    def test_mystery_shell_and_powers(self):
        outcomes = set()
        for seed in range(1, 11):
            g = self.fixture((26, 27, 28))
            g.rng, g.phase, g.item[27] = seed, FALL, 13
            self.call('sr_step')
            self.assertEqual((g.phase, g.revealed, g.item[27]), (CLEAR, 28, 0))
            power = g.born[27]
            outcomes.add(power)
            if power:
                self.assertEqual((g.kind[27], g.marked[27]), (OPEN, 0))
            else:
                self.assertEqual((g.kind[27], g.armor[27]), (FROST, 1))
            self.assertEqual(g.left[FROST_GOAL], 0)
            self.call('sr_step')
            self.assertEqual(g.power[27], power)
            self.check_counts()
        self.assertEqual(outcomes, {0, 1, 2, 3, 4})

    def test_paid_turn_advances_rainbow_and_honey_once(self):
        for paid in (0, 1):
            g = self.fixture()
            g.level, g.turns, g.paid, g.phase = 115, 2, paid, FALL
            g.kind[27], g.honey[27] = CAGE, 1
            g.left[10] = g.total[10] = 1
            g.item[10], g.power[55] = 12, 4
            before = g.tiles[10]
            self.call('sr_step')
            self.assertEqual(g.tiles[10], before % g.colors + 1 if paid else before)
            self.assertEqual(sum(g.honey), 1 + paid)
            if paid:
                self.assertTrue(any(g.honey[i] for i in (19, 26, 28, 35)))
            self.settle()
            self.assertEqual((g.turns, g.left[10], sum(g.honey)), (2+paid, 1+paid, 1+paid))
            self.check_counts()

    def test_feeders_and_boss_attacks(self):
        for active in (0, 1):
            g = self.fixture()
            g.level, g.turns, g.paid, g.phase = 179, 2, 1, FALL
            g.power[55] = 4
            g.feeder[1:4] = [1, 2, 3]
            g.item[15] = 8 if active else 0
            g.left[12] = g.total[12] = active
            self.call('sr_step')
            self.assertIn(g.power[1], (1, 2, 3, 4))
            self.assertEqual(g.item[2], 11 if active else 0)
            self.assertEqual((g.kind[3], g.armor[3], g.left[12]), (FROST, 1, 2*active))
            self.check_counts()
        for turn in (2, 3):
            g = self.fixture()
            g.level, g.turns, g.paid, g.phase = 10, turn, 1, FALL
            g.bossHP = g.bossMax = 10
            g.power[55] = 4
            self.call('sr_step')
            self.assertEqual(bool(g.attack), turn == 3)
            if g.attack:
                i = g.attack-1
                self.assertEqual((g.kind[i], g.armor[i]), (FROST, 1))
            self.check_counts()

    def test_skipped_bonus_preserves_result(self):
        g = self.fixture()
        g.score, g.moves, g.phase = g.goal, 10, FALL
        self.call('sr_step')
        self.assertEqual(g.phase, BONUS)
        initial = bytes(g)
        self.settle()
        self.assertEqual(g.phase, WON)
        outcome = bytes(g)
        ct.memmove(ct.addressof(g), initial, len(initial))
        self.call('sr_skip')
        self.assertEqual(bytes(g), outcome)

    def test_second_stage_uses_remaining_budget(self):
        for level in range(191, 201):
            self.call('sr_start', level, 31)
            g = self.game
            self.assertEqual(g.stage, 1)
            # Isolate the transition. CampaignTests earns both boards normally.
            self.fixture()
            g.level, g.stage, g.goal, g.moves, g.phase = level, 1, 0, 7, FALL
            self.call('sr_step')
            self.assertEqual(g.phase, STAGE)
            self.settle()
            self.assertEqual((g.phase, g.level, g.stage, g.moves), (READY, level, 2, 7))
            self.assertEqual(g.bossHP, 10 if level == 200 else 0)
            self.assert_playable()

    def test_seeded_rounds_and_last_move(self):
        g = self.game
        # Level 1 seed 5 opens with 30 points, then a cascade reaches 90.
        for level, seed, final in [(1, 17, None), (12, 71, None), (21, 17, None),
                                   (30, 71, None), (1, 5, WON), (1, 5, LOST)]:
            with self.subTest(level=level, seed=seed, final=final):
                self.call('sr_start', level, seed)
                if final:
                    g.moves, g.goal = 1, 40 if final == WON else 999999
                for _ in range(500):
                    if g.phase in (WON, LOST):
                        break
                    if g.phase == READY:
                        self.assert_playable()
                        self.check_counts()
                        moves = g.moves
                        self.assertTrue(self.call('sr_swap', g.hintA, g.hintB))
                        self.call('sr_step')
                        self.assertEqual((g.phase, g.moves, g.chain), (CLEAR, moves - 1, 1))
                        if final:
                            self.assertLess(g.score, g.goal)
                    else:
                        self.call('sr_step')
                won = g.score >= g.goal and not (any(g.left) or g.remaining or g.bossHP)
                self.assertEqual(g.phase, WON if won else LOST)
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
