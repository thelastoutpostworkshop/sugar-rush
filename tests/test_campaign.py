"""One reproducible, booster-free winning route for every campaign level."""

from pathlib import Path
import re
import unittest

from test_engine import BASE, Game, LEVELS, OPEN, PAIRS, READY, REJECT, WON
from xtensa import Xtensa


# Level -> (deal seed, swaps). A1 is top left, > goes right and v goes down.
# A change to layouts, refill order or matching rules may need a new route.
# Only drive the public engine. Never edit tiles, objectives or move limits.
ROUTES = {
    1: (1357, "H3v E2> C4v D4v"),
    2: (1358, "H6v B4> A5> C4v B6> D5> A3> D4v"),
    3: (1359, "G3> G2v C2v C4v C6> C6v"),
    4: (1360, "D3v F2> G1v C4v D5v F1v F2v F5>"),
    5: (1361, "B3v B3> E6> E4> F4v G6>"),
    6: (1362, "D6v D6v F1v B4v F3> E1v B5> C5> C6v"),
    7: (1363, "F2v E5> C4> C3v E2v E3> B4> G6v E5> D2v"),
    8: (1364, "G3> D3v A3v G5v G4v G6> F4v B3>"),
    9: (1365, "G4> E5v G6v D6v E6v C3> D3> C1> C4> C4v B7> C4> C6> B3v D2> D2v B2v A5> B6>"),
    10: (1366, "B4> E5v A2v F5v H1v E4v D4> C5> D2v C4v C6v D6>"),
    11: (1367, "G6> B6> B4> A4> C4> F5> G7> D4v A4> A6> A6v"),
    12: (1368, "B4> C6v C3> G6v C5> D3> D3> E5v E3> E4v E3> B6v B2v C2> D4v D4v C6v D1> E2v"),
    13: (1369, "A4> C6v D6v C6v G3> D3>"),
    14: (1370, "D4v E6v C5v C1v B4> C5v G6> F1v"),
    15: (1371, "D1v A3> D2v B2> C3> C3> C3v D1v D3v C3> D2v A3v B4v F6v"),
    16: (1372, "F6> F3> G5v C4v D2> B2> B3> B4> B4> B2> C5> B5>"),
    17: (1373, "A6> B5v A6> C5v A1> B3> B2v G2> G2> G6v C2v F5v A1v A1v C1v A5>"),
    18: (1374, "C6v B1v G5v F7> A2> A3> B6v G5v F5>"),
    19: (1375, "G3v G5v C6v B6v D3> E4v C3> A2v A4v E6v"),
    20: (1376, "E4> D5v C5> D4> F6v C3> E7> E5v F2v F4v"),
    21: (1377, "F4> B6> B3> B5v G4> F5> A3v A5> G4v G4v G4v A7> A5> B6v F3> E2> B2v B2> C3v A4> A3> A2v A2v"),
    22: (1378, "G6v C2v C3> D5>"),
    23: (1379, "C6v C6v D3v D2v"),
    24: (1380, "B5> B5v F5> G2v G3v E3v B3> D7> F5v"),
    25: (1381, "C6> C1> C4> C4> B6v F5> F3v G6> F4>"),
    26: (2119, "E1> C6v G5v H6v F4v E6> F6v G7> F1> F7> A5> A3> B5> A5> C5v C7> F4v F5> G3> G4v"),
    27: (1383, "G6> G6v C1v F1v F6v E6v C5> C1v F5> C3v C2> F2v F3v B5> F2v B4>"),
    28: (1384, "F5> G6> F7> B4> B4v C6v G5> B3v B2> B6> B6v E7> G1v B3v G2> A4> A5> F4>"),
    29: (1385, "F2v G1> C1v B7> C6v E6v D6v C2v C4v G1v F4> C4> C3v C3> E4v E2v E2v E2v F5v C3v C4v"),
    30: (1386, "G6v G2> D5> B3> B2> E6v A6> A5> B2v H4v G5v D4v G5v F7>"),
    31: (1387, "C2> E4> C2v"),
    32: (1388, "E3> E4v E6v C2v"),
    33: (1389, "D5> D3> D1> G3> G5> G2> C4v C4v D4>"),
    34: (1390, "E1v D5> D6>"),
    35: (1391, "D4v F1> E4v E5>"),
    36: (1392, "C6> B5v A5v A5v F6> A6> B7> C5>"),
    37: (1393, "F6> E3> D7> D7> F4> F5v"),
    38: (1394, "G6v G6> E1> E2v C2v E1v E3v B4v C4v D1> E5v D1> C2v F5v E3> E1> D2v E1v F1v E2v D2>"),
    39: (1395, "H6v D1v F2v F2> G1v F1> G4v G4v E2> E4> C5> C5v"),
    40: (1396, "C3> A1v A6> F5> G5> G6> H3v H5v H4v B2> B2v D4> E4> E5> C5v F4v E5>"),
    41: (1397, "B6v F5v F3> F4v A2>"),
    42: (1398, "D5v B5> C6> D6v"),
    43: (1399, "D6v E6> E7> F5>"),
    44: (1400, "C6v C6v E4v A3v A6v C6v"),
    45: (1401, "D2v B3> D2> C4v A1> A3> B5v H2v F4> A2> B1v G1> A6> F3v"),
    46: (1402, "F6> A3v A5v B6> A6v B6v G4> F5> E1v D1v C3>"),
    47: (1403, "F3> B5> A5> F5v A4v A6v F5> G6v C3> B1>"),
    48: (1404, "F4> G5v E6v H4v G7> E6> E7> D4> F5> F3v E1> F2> C1v C1v C5> C4v B2> D6v"),
    49: (1405, "D5v G1> E1v H6v C5v D6v E1v F3> G1> F2> D3v B1v A3> B4v F1v C2v C1v D1> B2v F7>"),
    50: (1406, "D3v G4v F2> D6v D4v B3> E3> D4> G5v G6v B3v D1v B1>"),
    51: (1407, "C2> G4> A3>"),
    52: (1408, "D2v F3v F3> F2v E2v D2v D2> C5>"),
    53: (1409, "A3> B1v D3v F3> H2v E4> E6> E5v E6v"),
    54: (1410, "A3> C2> D6> G3> C3v A4> C5v C3> B4v C2v"),
    55: (1411, "D5v H2v F2v B6v C3> C3> C5v B5> C5> D5v E5> C3v B1v"),
    56: (1412, "B3> E3v G4> H4v H3v F4v A5> C2> C2v F7> D4v A4> D4> A5>"),
    57: (1413, "C1> F3v G2v B7> B6v H2v H4v B6v F4> C5> F6> F6v E6v"),
    58: (1414, "C7> B2> D3> C3> F6> F4> C4>"),
    59: (1415, "F1v E3> C6> B6> F4v F1> G5> C3v A6v"),
    60: (1416, "B5> H2v B1v F5v H3v E3v G3v B2v B2v F5> G7> B3> B4v D5>"),
    61: (1417, "D2>"),
    62: (1418, "D7> B3> G6> F3v C6v C6v C5> C6>"),
    63: (2156, "E2v E2v D4v F2> C7>"),
    64: (1420, "E2v C6v C5v E3>"),
    65: (1421, "E1v D4v F7> C5> C5> C6> C6> F6>"),
    66: (1422, "D1v D1> A4> G1v A6v B7>"),
    67: (1423, "E2v E4v B4> D3> C6v B6> B3>"),
    68: (1424, "C3> A4> G4v G6> A4> G4> E4> F4> G2>"),
    69: (1425, "G2v F7> B2v H6v F1v E3> F1v C7> E2v C7> C4v A4v G1> G4v G4v G6v G2> G2v"),
    70: (1426, "G1v B2v G3> F4v A3> B3> D6v B5v E6v"),
    71: (1427, "C3v F3> H4v F3> F4>"),
    72: (1428, "D2v D2> E6v C7> D1v D2v"),
    73: (2166, "B3v E7> E5> D2v E5> D5v"),
    74: (1430, "A3> A5v"),
    75: (1431, "F4> A3> A5v G2> G2v E1v E6v G4> G5v D6v E5v D5> E6v B6> C6> D6v"),
    76: (1432, "G6> B2v D1v E4> E4v D4> E5> D4> G3> F3> B4> C5> F1v A5>"),
    77: (1433, "E6v E6v D5> C2v B5v C4v C3> C4v F2> G5>"),
    78: (1434, "E3v E3> C5> E4v E4>"),
    79: (3646, "A7> E5v B6v C6v B6> B6v C6> D6> C6v A6> C3> A6v G5v F3> A5> H3v G3> G2v G7>"),
    80: (1436, "C4v C4v C6> A5> F7> B2v E5> D5> G6> G5> H5v D5v A5> G4> H5v D5> D5>"),
    81: (1437, "E6>"),
    82: (1438, "B1v A3> G5v G5v C3v F5> F2v"),
    83: (1439, "E1v E4> C2> C3>"),
    84: (1440, "D2> E5> C3v B5> B6> B6v"),
    85: (1441, "G2v A6> B2v A2v A4v A3> B4> D1v C6> F1v C3v B4v A5v A5> B3v F5v F6v G7> E7> D6v E7> A5> A4v A6>"),
    86: (1442, "D6v C6v E2v A3v A5v"),
    87: (1443, "E4v B1> F7> F6v E2> D5> G6> A7> A5> F3v H3v"),
    88: (1444, "E1v F2> E2> A3v E7> E3v B4v B2> B5> D4> C6v B4v B3v B2v"),
    89: (1445, "F2> D7> D5v A2v B3> A2v D1v E7> B4v A4v B1> B4> B2> G3> D2> G3v E4v"),
    90: (2183, "F6v A6> A4> D2> B1v A1> C3> B3v E5> B3> B5> A3> A2> D2> E1v G2> H3v C4> E1v D3> D3> D4v E5> E7> F6v"),
    91: (1447, "E5v C4v C5v C5v A5v H4v C6v A5> C1v A2v A4v A2v"),
    92: (1448, "F3> B3> D2> G1> B3> G7> G3> A2> A2> G1v G3> B3v B5> G6v F2v F1v F2v"),
    93: (1449, "B1> F7> B4v B4> B4> D6v C5> C2v C6v C6>"),
    94: (4398, "D4v B4v C3> D4v D5> D6v E2v F3v E6> E5> D6> F2v E5> C3v E6v C7> F4v B4> C3v"),
    95: (1451, "C7> D6v E6> B1v F4v"),
    96: (1452, "H1v D5v B7> G6> D2> C2> E3v E2v C6> D4v D5> E7> D6> C7>"),
    97: (1453, "E3> G4v B1> F1v F1> D6> F5v F6v E5v"),
    98: (1454, "C5> G4> C6> G3v H6v F5> H6v A6v A3v B4> B5v A5> B5v A5> B5v D6> F6> D3v C4v A1> D5v"),
    99: (2192, "A6> F1v G3v G2v G3v G5> F6> B2v A3v C5v B4> A6> H4v G4> H5v"),
    100: (1456, "F3v C5> C5> C4> C5v D6> E5v C4v G6> C5> F6>"),
}


class CampaignTests(unittest.TestCase):
    def test_campaign_layouts(self):
        # Catch mistakes that still fill 80 bytes, e.g. a seven-cell row
        # followed by a nine-cell row, or a belt crossing a blocker.
        source = (Path(__file__).resolve().parents[1] / 'levels.h').read_text()
        records = re.split(r'^\s*\.long\s+', source, flags=re.M)[1:]
        self.assertEqual(len(records), LEVELS)
        seen = set()
        chapters = ('ak', 'p', 'b', 'x', '|-', 'g', 'u')
        for level, record in enumerate(records, 1):
            with self.subTest(level=level):
                moves, colors, goal, star2, star3 = map(int, record.splitlines()[0].split(','))
                orders = re.search(r'\.byte\s+([\d, ]+)', record)[1]
                first, count, second, count2 = map(int, orders.split(','))
                self.assertIn(colors, (5, 6))
                self.assertTrue(0 < moves and goal < star2 < star3)
                for color, amount in ((first, count), (second, count2)):
                    self.assertTrue((color, amount) == (0, 0) or
                                    (1 <= color <= colors and 0 < amount <= 255))
                self.assertFalse(second and second == first)
                rows = re.findall(r'\.ascii\s+"([^"]*)"', record)
                self.assertEqual(len(rows), 7)
                for row in rows:
                    self.assertRegex(row, r'^[.jJfFcv#aktpqbx|gu-]{8}$')
                board = ''.join(rows)
                goals = bool(goal) + bool(first) + bool(second)
                goals += sum(any(ch in board for ch in group)
                             for group in ('jJ', 'fF', 'v', 'c', 'a', 'k', 'x'))
                self.assertIn(goals, (1, 2, 3))
                if level > 30:
                    self.assertNotIn(board, seen)
                    self.assertTrue(any(ch in board for ch in chapters[(level-31)//10]))
                seen.add(board)
                self.assertEqual('k' in board, 't' in board)
                self.assertFalse('u' in board and not first)
                self.assertFalse('g' in board and 'c' not in board)
                self.assertEqual(board.count('p'), board.count('q'))
                self.assertLessEqual(board.count('p'), 1)
                if 'p' in board:
                    entry, exit_ = board.index('p'), board.index('q')
                    self.assertLess(entry // 8, exit_ // 8)
                    self.assertNotEqual(entry % 8, exit_ % 8)
                self.assertLessEqual(board.count('b'), 1)
                for i, cell in enumerate(board):
                    if cell == 'b':
                        self.assertTrue(i % 8 <= 5 and i < 48)
                        self.assertTrue(all(board[i+d] == '.' for d in (1, 2, 8, 9, 10)))
                        # Conveyors rotate candy. Fruit stays in its exit lane.
                        for x in range(i % 8, i % 8 + 3):
                            self.assertNotIn('v', board[x:i:8])
                    elif cell == '|':
                        self.assertLess(i % 8, 7)
                        self.assertIn(board[i+1], '.|-')
                    elif cell == '-':
                        self.assertLess(i, 48)
                        self.assertIn(board[i+8], '.|-')
                    elif cell == 'v':
                        self.assertFalse(set(board[i+8::8]) & set('#g'))

    def test_campaign_is_winnable(self):
        cpu = Xtensa()
        game = Game.from_buffer(cpu.mem, BASE)
        self.assertEqual(set(ROUTES), set(range(1, LEVELS + 1)))

        def settle():
            for _ in range(256):
                if not game.duration:
                    return
                cpu.call('sr_step', BASE)
                self.assertNotEqual(game.phase, REJECT)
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
                    self.assertIn((start, end), PAIRS)
                    self.assertEqual((game.kind[start], game.kind[end]), (OPEN, OPEN))
                    self.assertFalse(game.fence[start] & (1 if direction == '>' else 2))
                    self.assertTrue(cpu.call('sr_swap', BASE, start, end))
                    settle()
                self.assertEqual(game.phase, WON)
                self.assertFalse(game.expired)
                self.assertEqual(game.boosters, 7)
                self.assertEqual(game.bonus + len(path.split()), budget)
                self.assertFalse(any(game.left))
                self.assertGreaterEqual(game.score, game.goal)
                self.assertEqual(game.stars, 1 + (game.score >= game.star2) +
                                 (game.score >= game.star3))


if __name__ == '__main__':
    unittest.main()
