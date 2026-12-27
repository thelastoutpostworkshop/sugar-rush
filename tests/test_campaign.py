"""One reproducible, booster-free winning route for every campaign level."""

import unittest

from test_engine import BASE, Game, LEVELS, READY, WON
from xtensa import Xtensa


# Level -> (deal seed, swaps). A1 is top left, > goes right and v goes down.
# A change to layouts, refill order or matching rules may need a new route.
# Only drive the public engine. Never edit tiles, objectives or move limits.
ROUTES = {
    1: (1357, "H3v E2> C4v D4v"),
    2: (1358, "H6v B4> A5> C4v B6> D5> A3> D4v"),
    3: (1359, "G3> G2v C2v C4v C6> C6v"),
    4: (1360, "D3v F2> G1v C4v D5v F1v F2v F5>"),
    5: (1361, "B3v B3> E6> C1v D4> C3v"),
    6: (1362, "D6v D6v F1v B4v F3> E1v B5> C5> C6v"),
    7: (1363, "F2v F5> F6v F5v F6v D2v F1v"),
    8: (1364, "G3> D3v A3v G5v G4v G6> F4v B3>"),
    9: (1365, "G4> E5v G6v D6v E6v C3> D3> C1> C4> C4v B7> C4> C6> B3v D2> D2v B2v A5> B6>"),
    10: (1366, "B4> E5v A2v F5v H1v E4v D4> C5> D2v C4v C6v D6>"),
    11: (1367, "G6> B6> B4> A4> C4> F5> G7> D4v A4> A6> A6v"),
    12: (1368, "B4> C6v C3> G6v C5> D3> D3> E5v E3> E4v E3> E3v D3v B6v"),
    13: (1369, "A4> C6v D6v C6v G3> D3>"),
    14: (1370, "D4v E6v C5v"),
    15: (1371, "D1v A3> D2v B2> C3> C3> C3v D1v D3v C3> D2v A3v B4v F6v"),
    16: (1372, "F6> F3> G5v C4v D2> B2> B3> B4> B4> B2> C5> B5>"),
    17: (1373, "A6> B5v A6> C5v A1> B3> B2v G2> G2> G6v C2v F5v A1v A1v C1v A5>"),
    18: (1374, "C6v B1v G5v F7> A2> A3> B6v G5v F5>"),
    19: (1375, "G3v G5v C6v B6v D3> E4v C3> E6v B4v E2> F1v E2v E3v"),
    20: (1376, "E4> D5v C5> D4> F6v C3> E7> F5v C5> E6> D6v"),
    21: (1377, "F4> B6> B3> B5v G4> F5> A3v A5> G4v G4v G4v A7> A5> B6v F3> E2> B2v B2> C3v A4> A3> A2v A2v"),
    22: (1378, "G6v C2v C3> D5>"),
    23: (1379, "C6v C6v D3v D2v F5v C7> C7>"),
    24: (1380, "B5> B5v F5> G2v G3v E3v B3> D7> F5v"),
    25: (1381, "C6> C6v C1v G6v G5v D5> G5> C1v B2> E3v E2v B2v"),
    26: (2119, "E1> C6v G5v H6v F4v E6> F6v G7> F1> F7> A5> A3> B5> A5> C5v C7> F4v F5> G3> G4v"),
    27: (1383, "G6> F7> F1v F6> E6v C1v C1v E3> F5> C3> C7> F1v D2> C2v G2v G1v"),
    28: (1384, "F5> G6> G2> G7> B4> B4> C6v C7> G6v F3v F5> H6v F3> F5> B7> B4v D6> F2v F1v"),
    29: (1385, "F2v G1> C1v B7> C6v E6v D6v C2v C4v G1v F4> C4> C3v C3> E4v E2v E2v E2v F5v C3v C4v"),
    30: (1386, "G6v G2> E4> F5> E6v E7> F3> F4> B2v F6> E4v C6> D7> D4v A5> A4> A2v"),
}


class CampaignTests(unittest.TestCase):
    def test_campaign_is_winnable(self):
        cpu = Xtensa()
        game = Game.from_buffer(cpu.mem, BASE)
        self.assertEqual(set(ROUTES), set(range(1, LEVELS + 1)))

        def settle():
            for _ in range(256):
                if not game.duration:
                    return
                cpu.call('sr_step', BASE)
            self.fail('Animation or cascade failed to settle')

        for level, (seed, path) in ROUTES.items():
            with self.subTest(level=level, seed=seed):
                cpu.call('sr_start', BASE, level, seed)
                settle()
                self.assertEqual(game.level, level)
                budget = game.moves
                for turn, (col, row, direction) in enumerate(path.split(), 1):
                    self.assertEqual(game.phase, READY, f'Before turn {turn}')
                    self.assertEqual(game.moves, budget - turn + 1)
                    start = 8 * (int(row) - 1) + ord(col) - ord('A')
                    end = start + {'>': 1, 'v': 8}[direction]
                    self.assertTrue(cpu.call('sr_swap', BASE, start, end))
                    settle()
                self.assertEqual(game.phase, WON)
                self.assertEqual(game.boosters, 7)
                self.assertEqual(game.bonus + len(path.split()), budget)
                self.assertFalse(any(game.left))
                self.assertGreaterEqual(game.score, game.goal)
                self.assertEqual(game.stars, 1 + (game.score >= game.star2) +
                                 (game.score >= game.star3))


if __name__ == '__main__':
    unittest.main()
