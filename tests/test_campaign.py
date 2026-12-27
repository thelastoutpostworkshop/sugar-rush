"""One reproducible, booster-free winning route for every campaign level."""

import csv
from pathlib import Path
import re
import unittest

from test_engine import (BASE, Game, GLAZE, LEVELS, MAKE_COMBO, OPEN, PAIRS,
                         READY, REJECT, RESCUE, STAGE, WON)
from xtensa import Xtensa


# Level -> (deal seed, swaps). A1 is top left, > goes right and v goes down.
# Reproduce with tests/simulate.py --routes out/routes.txt (one entry per line).
# A change to layouts, refill order or matching rules may need a new route.
# Only drive the public engine. Never edit tiles, objectives or move limits.
ROUTES = {
    1: (2654435769, "D4v D2v F1v B5v D4v"),
    2: (1013904242, "E3v B4v C4v D6v B2v E1v F4v"),
    3: (3668340011, "E5v B2v D6> G6v C5v B3v B1v C1v E2v C3> C1> A1> F1v"),
    4: (2027808484, "E4v E3v D5> C5v"),
    5: (387276957, "B5v G6v B5v F3v G4v E2> F5> B1v B2v B2v D1v G1v"),
    6: (4145227971, "C2v C3v G6v G3> F4v E3v F4v F4v F7> E3v D3v G6v G1v A4> C2v C4v"),
    7: (1401181199, "C4v B6v A3> B1v A7> G1> F2> C1v B4v"),
    8: (4055616968, "C2v C5v C4v"),
    9: (3518600686, "F4v F4v A2v E1> A6> B1> H4v"),
    10: (774553914, "G2v G4v C4> E3v B1> F2v C5v H4v E6> A2v B3v B1> C1>"),
    11: (1460146561, "F3> F2v C4> E3v E6v E5v B2v E3> D3v E3> D4v F2v F4v F2v E4v A2> B3v A5> B3v B4v"),
    12: (804036595, "B5v F2v B3> C3> C2> E2> D3v D4v D1v B5> D3v D5v C4v F3v G6v A1> A1> B2v C5v"),
    13: (147926629, "C2v C5> B2v D2v D4> F4> B1v F4>"),
    14: (2802362398, "C4> C5> A2> D3> A1> A1v A2> C2v D4v D4v E5v C6v E4> E1v E3v"),
    15: (2265346116, "B6> C1> G1v F4> F5v E4v D7>"),
    16: (3816266640, "E6> F2v F5> F5> B3v F5v E2v E2> C2> D2> F2> A3v D4> D2v B4v"),
    17: (2175735113, "H1v F1> A3> G3> D3> D3> B2> B5> A1v C5>"),
    18: (2742234076, "G5v D3> C6> D5v A2v A4v A4> B1> C2v C1v B1v"),
    19: (3189639355, "D6v D4v C6> E2> C2> C1> D1v C6> D3v D1v B1v E1v C5v D4v F2> E2v"),
    20: (1549107828, "E7> E7> F7> G4v E4v C4> B5> C2v C4> C1> C1> D2v B2v D1v G2v D1v C7> B3v A6> B6v"),
    21: (2115606791, "C6v D3> D3> B5> F6> B3v C4v B3v C5> B1v A3v A4> E3> B1> C2> F1> G1> B1> A1> B1v B2v"),
    22: (2563012070, "D2v F4v G4v D2v D3v B4> C2v D5>"),
    23: (922480543, "B4> F6v B2v C2v E6v G1v G6> G4v C3v D4v A2>"),
    24: (3696009996, "B3v E5> F5v F5v D1v E1v C2v D1v C1> D1> E1v"),
    25: (1936384785, "D3> F2> G1v A3> D5v B6> B5v B5v C2v G5> A1v E2> C2v G2v F2v E3v"),
    26: (2502883748, "A5> F5> F5> C6v D6v D1v G3v F1> F1v A3v A6v C4> E6v C2v C5v B2v E1v E1v C1v E4> G4v A5v E1v A3> C3v A7>"),
    27: (4053804272, "E6v D1v C6> F2> F1v D5v D1v B2> D2v C3> B1v"),
    28: (1309757500, "F3> B5> F3> D6v A3> H6v E6> D7> B6> B6> B5> B3> H3v G3v H4v G3v A4> C3v C3v D1v C1v C3v D4> E1v G1> A2> B1> C1v"),
    29: (3964193269, "B6v B6v A3> B4> G4> A6> G1v B1v G3> C5> B4> D5> E5> B3> E3> E4> A1> D4v B4> F2v E4v B5v"),
    30: (2323661742, "G2v B5v D7> G2> E3v D3> D3> D3v D4> B1v D1v G5> G2> D1> C3> D2> F1> G3> D1> E1v G2v D1> G2> C3> E2v A4> C4v"),
    31: (683130215, "C4> C4> G1> G2v D2> E3v C4> E4>"),
    32: (3337565984, "E3> E5v B3v B6v D5v B7>"),
    33: (2800549702, "F2> C5> D3v D1> C1v B4v B4v C2> C1v D1v B5v C3> E1v F6v F3v E4> D3v D3> E2v"),
    34: (56502930, "C1> B4v B2v"),
    35: (2710938699, "F1v E2v C4> C2> D2v F4v C5v B4> C4v F5v"),
    36: (1070407172, "D6v D5> B4> F1v E2v E2> D2v E2v D3> D3> F2> G2v D3v D4v D4v"),
    37: (3724842941, "A4> D6> B1> D1v F1> G5> G2> D1v B1v C6v E3> G1v F3v E2> F1v E1v A4>"),
    38: (3187826659, "C3> E1v C3> A4> G2> F1v A6> B6v E7> D5> H1v D2> D3> C3v D4v B4v D4v D5> G2>"),
    39: (443779887, "B2v A5> E7> E2v B6v C5v E6v E3v E5v E5> F6v F4v F2v G2v G6v"),
    40: (3098215656, "C3> C3v D5> D2v F3> F2v F3v F2> A3v A3> B3> C3v C7> D3> E3v D4v C7> D7> B3v C5v B2> B2v"),
    41: (1457684129, "D1v E4v B3v D6v"),
    42: (4112119898, "D3v E3v D4> F2v A6> A6> B6v D6> D5v"),
    43: (2471588371, "C4v D2v C2> A2> A1> C1v D2v D2v D2v D3> B1v D3v E5v F5v E1v D2v E1v D1v F1v C1>"),
    44: (1934572089, "B2v B6v A7> D1v D3v B1v"),
    45: (3485492613, "D2> F5v B2> B5> C5v C1v C6> C2v B2v A1> F1v E3>"),
    46: (1844961086, "E4v E3> G1v E3> C3> C1> A5v E5> B1v C1v B1v B2> F3v F4v E6v C6v"),
    47: (204429559, "D1v F3> G4v G4v D3> D3v C4> B4v C4v C1> C2> F1v E2> A1> D1v C3> C2> B1>"),
    48: (2858865328, "B2v B3v B5> F5v G3> C1v D1v B1v C3> D2v E2v F5> G5> C3> G3> C6> B6> B5v E1v E2> F6> E2>"),
    49: (1218333801, "E5> E5> F1v E2> G2> C7> A2> B6v C2> G1v D2v D1v E3v B1v E1v E2v E2v"),
    50: (681317519, "B6> D1> E4> G3v E4> G4v D1v D5v D5v"),
    51: (2232238043, "D1> G4> G2v G4v A1>"),
    52: (591706516, "C6v F1v B1> F2v D2v C2v C2v"),
    53: (3246142285, "G1v G3> E3> G3v D4> F3v"),
    54: (2709126003, "F2v F2v C3v B2> D6> D6v E2v D5v E4v"),
    55: (4260046527, "D5v E4v E2v C2> D1v D4> D1v F3v D1> D5> E3> F1v D5> G4v B5>"),
    56: (2619515000, "C3v G4> B3> C2v C3> A1v F1v H5v E4> F3v D4> F5v"),
    57: (978983473, "E1v E5v C3> D1v E1v G3v C4> E4v E2v E2> C1v F1v C4> C1> D2v C1v F3v D3> C3v D6v"),
    58: (3633419242, "E2> G3v C1> D2v B1> C6v D7> F3v D6v D6v"),
    59: (1008466154, "B6v G5v A5> D4> B6> A5> H5v B4> D3v C5> G5> A5v G6> G6> B5v E5> A1v E3v D3> E5v C4> D4v D6>"),
    60: (352356188, "B2v F5v D1> G4v D1v D1v C7> B2v B4v G4v E6v G2> C7> F3v D1> E5v D4v H1v B2v E3v F4v"),
    61: (3006791957, "G2v D1v D3v A2> D1> C2> D1> D1> D1v"),
    62: (1366260430, "B2> B3v"),
    63: (829244148, "E3> C5v E6v A6> C5v D5> E1v E1> A2> B2v A6>"),
    64: (3483679917, "D3> F5> A2v C4> A5v"),
    65: (739633145, "E3v C6> D6v"),
    66: (3394068914, "C5v D2v C2v B2v D6>"),
    67: (1753537387, "C2> F3> F3v G6> H4v D6v B2v F4v E1> E1v F1v E2> E2v"),
    68: (113005860, "D5v E3v E5> D6> C3v E2v F5> E6> D6v B5v F4v D6v"),
    69: (2886535313, "G4v B4v G3> G2> F1v G3v F3> F5> F5v F5v C1v G2v B1> D1v C1v C5> B4v F3> F4> G3> G3v"),
    70: (2230425347, "B2> F2> B5> B5v D6v B2v C1v A3> A2v G6v G4v F1> G2v"),
    71: (3781345871, "C2v E6v C2v E6v G2> G4v G4v G2v F3> F4v B1> A3v"),
    72: (2140814344, "B2> D2> B4> C3v D2v F2v F1v F5v G1v F1v F2v C6v B2v C2v C1v B4>"),
    73: (500282817, "F2v C3v F5v C1v D5> D1v C2v C1> D2v D3>"),
    74: (4258233831, "E5> E5> D2v E3> D3>"),
    75: (1514187059, "C3v B4v A6> B3v E3> E2> D1v E2v E3> D2> F3> D1> F1v F1v B1> A3> A2> B2v B2v C5>"),
    76: (977170777, "G3v G4> E6v A2> B7> D1> B1v C2v F2> F1v D1> F3> F5v G1v G1v E3> F2> E6v E1> D6v C4>"),
    77: (3631606546, "F6> G6v D5> B5> D5> D3> B1v C2> D1v C5v C5v B6> B5v"),
    78: (887559774, "C1v F2> C6v E4v H1v E1> E1> A1> C1v F6v A1> E3v C3v F3v C1v D1> D1v B1v G2v F1v E2v B1v"),
    79: (2676667666, "C1v B6v C1v D6v D7> F4v D2v F1v G2v F5> F4v A3v"),
    80: (2020557700, "B5> E3v C7> C2v B1> F1v C1> G3> E2v F5v D5> E3> D4> C3v C1v B2v"),
    81: (260932489, "F3v"),
    82: (2915368258, "F6v E5v F6v E5v B1v C2> D5> G1v A3v B1v A4v"),
    83: (2378351976, "A2v B3> B3v F3v E4v E4v E5v G3v F3v D2v C5v D2> C2>"),
    84: (3929272500, "F4v G5v C1v F4v B5> C5v C2v C3v"),
    85: (2288740973, "B2v A1v C2v C3> B7> F2v B4> B4> B2v C3v C6v D2v C4> C4v C4v B3v C3v B1v C1v E1v C1v"),
    86: (648209446, "E1v B6> C1v D6v F1v F1v F1v F1v E1v D1v B2v C3> E1v D1> G1v D1v G1> C2> C3> E4v D5v"),
    87: (3302645215, "G2v F2> F2> G2v E1v D1v G3v F4v D1v D3>"),
    88: (1662113688, "B4v G6v F5> B5> A5> F6> F6> G7> D2v C3> C3> D2v C4> B6v E2v C1v C4v D2> E2v C4v E3> F3v A2v D3v B1> F3v"),
    89: (140675845, "A6> C2v B3> D1v B2v E2> D2v C2v E1v D1> B2v H4v E4v E1v G5v F4v F2v G2v B6v"),
    90: (3898626859, "D4v A4v D7> D3> A4v D4v F4v D7> B4v A5> A6> H1v E3> B5v D1> G3v G3> G3v A4> B5> D5v A3> G5> F3v G4v E3v G1v"),
    91: (1035486403, "G4v F5v C5> A2v B4> B3> C5> C2v B1> C1> B1v A1v B2> G2v E1v F1> G1v G1> B4> F2v E2v E4>"),
    92: (3689922172, "G5v G6v G6v E1v G1v C1v B1v B3v C4v A1v"),
    93: (2049390645, "D1> B6> F6v D3v G1v C7> C7> B1v D4> B4> D1v D4v"),
    94: (527952802, "B5> A5> G4v G6v G5v B6> A5> B4v F7> F5> G5v G4v B6v A3v B5> D3v B1> B2v D2v D2v C4> F5v D6v"),
    95: (3063294887, "C1v F6> F2v E3> F3> E6v D6v F6v D2v C6> A1> G2> A3> A3v A5v"),
    96: (1422763360, "B1v F2> B5v F5v A2> B2> E6> F6> A3> E1v D7> F4v E5v G1v C1>"),
    97: (4077199129, "E1v D1v D5v D1v F2> E5v F6v F1v E1> G3> E1v G1> G1> C2> D1> C1v"),
    98: (348730796, "D3> G6v G5v G6v G6v G5v B4v B4> A5> B5v B6v F4v D4v D5v B5v"),
    99: (3003166565, "G5v E6v A6> D1v D1v C1v H5v G5> D6v C6v G4v F1v E2v A5v B5v A3> B5> A2> F3v D2> B1v B4v B1> D2> C2> C2v B4> C2v B3>"),
    100: (3450571844, "B3> B3> F3> F4> B5v B6v B4v D6> D5v F4v A4> E4v A1> C4v F2v A6> B4> E4v E5> G5v E3v G2v G3> C3v D3v B1v"),
    101: (1810040317, "F5v E4v C1v D3> B2v B2v E1v D2v A3> B1v C4v D3v F2> D2v C3v B3>"),
    102: (169508790, "E4> E5v F6v F6> E6> D4v G4v D4> C4> D5v B1v A4v B2> E1v B3v B4> C3v D2> D1v"),
    103: (2823944559, "D5v F3v D6v C3v D2v E5> D1v E1> D1> C1v C2v"),
    104: (2286928277, "F6v D5v C5v B5v B3> E1v C3v A1> C1v B3v"),
    105: (646396750, "A6v C2v F3> B2> F5v A3> E2> E5> C5> D2v C3v C4> D1v C3v G7> F4v F2v F3> C2> C3v G3> F3v C3> E4> F5v G6v"),
    106: (109380468, "F6v F5> E2> C6> C2v E1v E1v B4v E2v"),
    107: (556785747, "G3v E3v D4> G3v E3v E5v B2v C3v B3v E1v B5>"),
    108: (19769465, "F1v D2v D2v F4v"),
    109: (1570689989, "D5v D6> C5v B6> E2v E6> E1v F5v"),
    110: (4225125758, "E4> F5v D5v C5> A6> A2v D3v B2> B2> C1v G2v F3v G4v C1v A3> B1v"),
    111: (2584594231, "D6v E4v D4v B3v B3v F5v F6>"),
    112: (944062704, "B2> E3v B4v F5v B5v E5v F3v C5v D2v C4> D6v D6v D6v E4v G1v F3v G6v F2v E6v E5v"),
    113: (3598498473, "C3v E5> F5v C1> D3> A5> A1v A3> A3v A2>"),
    114: (4164997436, "F3> C2v G7>"),
    115: (317435419, "B4v G5v A5> H5v G3v D5> C6v D5> B4v B2> B2>"),
    116: (2971871188, "A1> C2v F2v D4v G6v F7>"),
    117: (1331339661, "A1> D3> F1v C6v C6> F3v A3> G6v G6v D2v E6v G4v C2> D5v"),
    118: (3001353869, "C4> D5v D7>"),
    119: (2345243903, "F2> G3> C3> F3v A2> H4v F5v F5v G2v F5v"),
    120: (704712376, "E3v C3> F6> A6> D3> D3v F6v G1v F3v F6v F6v D6v"),
    121: (3359148145, "D5> B2v B4> B1v E2> E2> E2v F2> D3v D4v G4>"),
    122: (2822131863, "D6v G3v C6v E6v C3> B2v C3> E3> D6v C4v B5v"),
    123: (2285115581, "E5v B6v F2> G3> F2> E3> D3> C1v C2> B2v B4> C1v B3v D2v B4v C2v D3v D4v F2v E4> C1v E4> E4v C4v"),
    124: (2732520860, "C2v C1v F5v F1> F1v F1v F2v G3v F1v E4> E3> D4> C3v C4v B1v C6> E1> D1> C2> A1v C1> B1> B1> C2v C1v B2>"),
    125: (2195504578, "E3v C2> G3> G3v E3v E4v E6v E3> E1v E1> G1> B1> C1v F1v B2v A5>"),
    126: (3746425102, "D5v B6> D2v D4> B1v F6> C1v C2v C5v E2v D3v E1v E2v"),
    127: (3209408820, "D5> C5> A3> H3v G4> E1> E1> C7> B3> C3v D3v C3v D2> B3v C2v C3v A2v C3v"),
    128: (465362048, "C3> D1> B3> F3> C5> F5> D4v F5> D6> D6> E4v E6> E6> G5v C3> D5v C7> E6v B1> A2> F1v G1> F1v H1v F3> C5>"),
    129: (3119797817, "D2> D4v D3v B6> F2v F5> F4v C6> F3v D1v G3v E2v C3> B4v"),
    130: (1479266290, "A1> E6> E4> B5> D3> B4v B5> E2v E3v A1> D5v D5v B1v E2v B4v C4v D4> F1v C4v C1>"),
    131: (4133702059, "B4v C6v G3> G5v A4> E4v E2v B6v"),
    132: (1508748971, "D1v E3v D1v D4v G5v A2v B2v A2v G5> F1> G1> G2> E2> E1v"),
    133: (852639005, "A2> C4> G7> A3v B1> B3v B4v H2v G4v G2v B2v B3v A2v G1v F1v G2v F3>"),
    134: (3507074774, "G2v B2> B3> C5> C3v D4> B3v G4v G2v D4v G6v D5v E5v B3v B1> E4v F4>"),
    135: (1866543247, "F3v A5>"),
    136: (1329526965, "G4v E6v G3> E1> B1> C6> C7> G5> F5v E5> F5> G7> C6> A6v B6v E5v B3>"),
    137: (3983962734, "D5> G1v C7> E3v B4> F4> F5v B2> B5v C6v C1v"),
    138: (1239915962, "A1>"),
    139: (3894351731, "D3> D2> E2v E2> F3v C3> E6> D4v F3v C4v"),
    140: (3357335449, "C3> D3v C3v D4v B3v B5> C5v F6v F1> E2v"),
    141: (613288677, "C4v C3v C3v F4v"),
    142: (3267724446, "D2v D4v B2v"),
    143: (1627192919, "C4v D6> C4v A6v D5v F4v C5v E4v C2v E5> A6v E1v"),
    144: (4281628688, "F5v A3> B4v A5> C4v B2v C4v B5> E5v"),
    145: (2641097161, "B2v B4> E6v G3v E4> G6v D3v C6v"),
    146: (1000565634, "C6v B2>"),
    147: (3655001403, "D6> D6> A7>"),
    148: (3117985121, "A5v H5v D1v D5v B6> E6v A4> F5v A4> E2v B2>"),
    149: (373938349, "A1>"),
    150: (3028374118, "H1v G6> B3v A4v B3v A3v A6v G6> A6v G3v F5v G6v C2v B2v G3v F5v B1>"),
    151: (2491357836, "F1v G1> H2v H1v A5v B3> F5> F5v F5> A1> B7> F6v G7> B5v C6> C6v"),
    152: (850826309, "A4v A1> A6v H6v H4v D1v D1v F2v D4> B5v D5v B6v G1v D2v F6v E4v B3> C6v"),
    153: (313810027, "H5v E2v C1v F1v F6v E3> A6> B6v C4> A4v B5> G4> H3v F7> D4v H4v C3v A4v C5v B4v G5> H4v B2v B7> G5> G5> G1v F4v"),
    154: (761215306, "A4> C3> B1> F3v E3v C6v F1> E1v H5v H5v G3v F4> G5v D4v D4v D7> D3v D1v F4v D3> F3v F4v A1>"),
    155: (224199024, "B6v A7> A2v H1v H2v E1> F3v H1v G5> F7> G1v B6> A5v E1v E1v E2v"),
    156: (2878634793, "G6> D1> H2v A3> D2v A1v C3v F7> F1v A5v G5> C2v C1> E2v D3>"),
    157: (134588021, "C6v H2v E1> F1> H6v C7> A5v D5v D5v B2> B6v B7> E4v G3v G1> G3v B4> C4v E6v F4v F7> F5v E3v G4v F3> G2v C1> G2v B4v B4v"),
    158: (2789023790, "B5> F5v A6> E6> D1> H4v C1v D1v G4v G3> A2> F3v C4v B5>"),
    159: (3355522753, "H2v A1> D7> E1v A7> A5> A3v A4v C6v B2v B3v H3v E6> F4v F1v A1> H3v H4v E6> G5v G1v E6> E6v F5> D1> F2> F3v C4v B3>"),
    160: (1714991226, "G1> C7> A5v E6v D2> C2> B1> G3v A3> G5> H6v D4v A3v B6v B7> E6v E7> E6v E5v F1v F1v H1v G2v G1v E1> F2v F4v F4>"),
    161: (2162396505, "F5> E4v G6v E5v C2> C3> D3> E2v E1v G1v E2> G2v E4> E4v"),
    162: (521864978, "G4v E1v C1v C1v C1> D2> D3v C4>"),
    163: (3176300747, "D3> B2v C4v B3v B2v C4v C4v C3v B4> B2v B3v B3v F4v E5>"),
    164: (1535769220, "C4> F4v C4v D4v D5> E5v D7>"),
    165: (4190204989, "A4v C2v E4v C1v B1v F1v E2v A3> A1> B2> A2> C1> C3> E1v C2v A1> D3v D3v"),
    166: (2549673462, "B4> D2v D3> D3v A3v F3v B1v C1> A2> C2v D4> E3v F2v F4> F4> E5v B6v G3v"),
    167: (909141935, "A1>"),
    168: (1475640898, "A1> E1> H1v A4v B1> A1> A6v D7> F1> H1v B5v A2v G4> E3v G5v D6> C4> D5>"),
    169: (1923046177, "G5v F6> E5v D5v E3v E1v A2>"),
    170: (282514650, "E3v B6v E3v C4v F4> F4> C3v C3v F4> B1v A2v C2v C3v C4v B1v B2v B1v E3v F1v F1v B6> C5v"),
    171: (2936950419, "C5> C5v A2> D1> D4v D5> D1> G4v E1v D1> E4v E3> E5>"),
    172: (1296418892, "E1v F4v E4v D5> B2> G2v G3v"),
    173: (3950854661, "D4> C2> D4> C3v E1v C3v B1v G1v F3v B4> C3v B1v A1> D1v C1v A2> B2v"),
    174: (2310323134, "G4v G3v"),
    175: (669791607, "B1v B2v A3> A5> F6> F5v A1> D4v D3v C3v C4> H1v H1v B2v A3v E3v A1>"),
    176: (3324227376, "B5v C1v D1v D1> F2> B1v B2v F6> E2v C4v B6v F2v B2> E6v"),
    177: (1683695849, "A1>"),
    178: (43164322, "B1v E1v D1v B2> D1> F2v B7> A3v B4v C6> B3v A5> E5v C3v A6v C6v D2v C5> A7>"),
    179: (2697600091, "C5> C4v B5v F1> D3> G3v G3v F2v E3v G2v"),
    180: (1057068564, "C4> C5> F2v G1v E5> E5v B1v"),
    181: (3711504333, "C2> F1v B2> F1v B4> B4v G1> B2v G2> G2v F2v F1> G1v G1> D3> B1v B1v F1v E1> E1v"),
    182: (2070972806, "A4> G4v F2v D7> E2v B3> E2> E3> C1v C3> D2v D2> B4> C6v D1> E2v E1> A3> A1>"),
    183: (430441279, "E3> A4> B1v C1v A2v E3v G4> F4v E3v D1v C2v C3v D5v B2> A1v B2v D2v D1v F1> G1v"),
    184: (3084877048, "D2v E4> C3> A1v G2v F3v G2v D1v D2v C6> B3>"),
    185: (1444345521, "D3> D3> D4> D4> D3v C3v A2v C3v F3>"),
    186: (4098781290, "D3> D3> E4v E6v G2> F4v D1> B1v E2v F3v D2v E1v D2v F1v"),
    187: (3561765008, "E3v D6> F2v D1v D3> D3v G3v A5> C2v B5v C6>"),
    188: (817718236, "A3> A6v D6v D1> E1> E6v D1> G5v F1v D1> F3v B1v"),
    189: (280701954, "H3v G2> A4> H6v B2> B2> G4v F5v F6> G5v D1> B1v"),
    190: (1831622478, "B3v B4v B5> A3> B1v C2v C2> A5> A4> G1> G2v G1v E4> A2v B5v G6v F1> F2v F1v C1v C3v C5>"),
    191: (191090951, "C2> D1v C2v B3> C6v C6v E1> G5v C6v E1> C1> G1> F1> G1v E1> E3v B1> G1v"),
    192: (3949041965, "E2> E6> F5v C5v D1v B4> A7> F4> E4v"),
    193: (1204995193, "F6v E5v F1v D1> E5v E3> D1> A1> G1v D1> G2v C3v B4> B4> A1v C3v C2v C2> B1> B2v A3> A3v C3> B1v D3v"),
    194: (3859430962, "D6> E1v D5v D4v C2> D6v E3v C2v C3v D6v D5v F2v D1v A4> B3v G4> B4> A4> C3v B1> B6v D6v B3v E7> G4v E1>"),
    195: (2218899435, "B3v B3v C4v B2v G5v B4> B2v E2> F1v E4> D3v E1v B3v C4v C6> C1v D2v C5v E4v E4> G1v C4v C6v B1v D1v C4> B2v B1v G3v C6v"),
    196: (578367908, "A1> D2> B2v C3v B6> B6> D1> D1> C6v C2v E2v C6> C2v D4> E1v D3v E4v"),
    197: (3232803677, "E3v D3v C3> C7> B4v B4v C5> B4> C4v F2v E1> F3v E1> C1> F3v C1> C2>"),
    198: (607850589, "B5v B6v B5v F1v B6v G1v A1> C2v E4> F4v H6v B6v G4v A2> G3> C2v E1v B2> C4> G6v H1v G1> A2> B3v B1v B1>"),
    199: (4246707919, "C2v A4> H4v F3v E4> E3v E2v F3v E2v F5v A4> A1> D1> B3v"),
    200: (2606176392, "A1> B2> B4> B1> B5v F2> D3> E2v E5v B1v F2> G3v D1> C4> E4> D1> F2v"),
}


class CampaignTests(unittest.TestCase):
    def test_balance_and_map_ratings(self):
        root = Path(__file__).resolve().parents[1]
        with (root / 'tests/balance.csv').open(encoding='utf-8') as stream:
            rows = list(csv.DictReader(stream))
        header = (root / 'difficulty.h').read_text()
        values = re.search(r'levelRating\[\d+\]\s*=\s*\{([^}]*)\}', header)[1]
        ratings = list(map(int, re.findall(r'\d+', values)))
        self.assertEqual((len(rows), len(ratings)), (LEVELS, LEVELS))
        for level, row in enumerate(rows, 1):
            with self.subTest(level=level):
                self.assertEqual(int(row['level']), level)
                wins, attempts = int(row['wins']), int(row['seeds'])
                self.assertGreaterEqual(attempts, 200)
                self.assertTrue(0 < wins <= attempts)
                self.assertEqual(int(row['first_win_seed']), ROUTES[level][0])
                self.assertAlmostEqual(float(row['win_rate_pct']), 100*wins/attempts, places=2)
                rating = 0 if 2*wins >= attempts else 1 if 4*wins >= attempts else 2
                self.assertEqual(ratings[level-1], rating)
                self.assertEqual(row['difficulty'], ('normal', 'hard', 'extreme')[rating])
                flag = 10*min(attempts-wins, int(row['wide_wins'])) >= attempts
                self.assertEqual(row['luck_sensitive'], 'yes' if flag else 'no')

    def test_campaign_layouts(self):
        # Catch mistakes that still fill 80 bytes, e.g. a seven-cell row
        # followed by a nine-cell row, or a belt crossing a blocker.
        root = Path(__file__).resolve().parents[1]
        source = (root / 'levels.h').read_text()
        records = re.split(r'^\s*\.long\s+', source, flags=re.M)[1:]
        self.assertEqual(len(records), LEVELS)
        header, extra = (root / 'adventure.h').read_text().split('sr_second:')
        stages = re.split(r'^\s*\.long\s+', extra, flags=re.M)[1:]
        self.assertEqual(len(stages), 10)
        quests = [tuple(map(int, values.split(',')))
                  for values in re.findall(r'\.byte\s+([\d, ]+)', header)]
        self.assertEqual(len(quests), LEVELS-100+len(stages))
        quests = [(0, 0, 0, 0)] * 100 + quests
        seen = set()
        chapters = ('ak', 'p', 'b', 'x', '|-', 'g', 'u', 'h', 'r', '345',
                    '', 'm', 'z', 'P', 'dew', 's')
        for i, record in enumerate(records + stages):
            level = i+1 if i < LEVELS else i+1-len(stages)
            with self.subTest(level=level, second=i >= LEVELS):
                quest, required, pair, gravity = quests[i]
                self.assertIn(quest, range(RESCUE+1))
                self.assertEqual(bool(quest), bool(required))
                self.assertIn(gravity, range(5))
                if quest == MAKE_COMBO:
                    self.assertIn(pair, (11, 13, 14, 15, 33, 34, 35, 44, 45, 55))
                else:
                    self.assertEqual(pair, 0)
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
                    self.assertRegex(row, r'^[.jJfFcv#aktpqbx|guhrm345zsdewPQ-]{8}$')
                board = ''.join(rows)
                goals = bool(goal) + bool(first) + bool(second) + bool(quest)
                goals += sum(any(ch in board for ch in group)
                             for group in ('jJ', 'fF345s', 'v', 'c', 'ah', 'k', 'x'))
                self.assertIn(goals, (1, 2, 3))
                if level > 30:
                    self.assertNotIn(board, seen)
                if 30 < level <= 190:
                    feature = chapters[(level-31)//10]
                    if feature:
                        self.assertTrue(any(ch in board for ch in feature))
                    else:
                        self.assertNotEqual(gravity, 0)
                seen.add(board)
                if quest == GLAZE:
                    self.assertEqual(required, 56-board.count('z')-board.count('#'))
                if quest == RESCUE:
                    self.assertEqual(required, board.count('s'))
                self.assertEqual(quest == GLAZE, 'z' in board)
                self.assertEqual(quest == RESCUE, 's' in board)
                self.assertFalse('e' in board and 'x' not in board)
                self.assertEqual('k' in board, 't' in board)
                self.assertFalse('u' in board and not first)
                self.assertFalse('g' in board and 'c' not in board)
                for inlet, outlet in ('pq', 'PQ'):
                    self.assertEqual(board.count(inlet), board.count(outlet))
                    self.assertLessEqual(board.count(inlet), 1)
                    if inlet in board:
                        entry, exit_ = board.index(inlet), board.index(outlet)
                        self.assertLess(entry // 8, exit_ // 8)
                        self.assertNotEqual(entry % 8, exit_ % 8)
                self.assertLessEqual(board.count('b'), 1)
                for i, cell in enumerate(board):
                    if cell == 'b':
                        self.assertTrue(i % 8 <= 5 and i < 48)
                        self.assertTrue(all(board[i+d] in '.z' for d in (1, 2, 8, 9, 10)))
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
                if game.phase == STAGE:
                    self.assertEqual(game.stage, 2)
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
                self.assertEqual(game.stage, 2 if level > 190 else 0)
                self.assertFalse(game.remaining or game.bossHP or game.continued or game.loadout)
                self.assertEqual(game.boosters, 7)
                self.assertEqual(game.bonus + len(path.split()), budget)
                self.assertFalse(any(game.left))
                self.assertGreaterEqual(game.score, game.goal)
                self.assertEqual(game.stars, 1 + (game.score >= game.star2) +
                                 (game.score >= game.star3))


if __name__ == '__main__':
    unittest.main()
