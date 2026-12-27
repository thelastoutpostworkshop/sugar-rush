"""Economy and progression through the linked Xtensa entry points."""
import ctypes as ct
import unittest
from test_engine import BASE, Game, Xtensa, READY, WON, LOST, HAMMER, SHUFFLE, SWITCH

SAVE = BASE + 2048


class Progress(ct.LittleEndianStructure):
    _fields_ = [('stars', ct.c_uint8 * 200)] + [(name, ct.c_uint32) for name in (
        'unlocked best coins hammer switch shuffle streak peakStreak played won '
        'combos cleared bestChain hardWins dailyWins achievements chests day '
        'lastSpin lastDaily prize earned'
    ).split()]


class ProgressTests(unittest.TestCase):
    def setUp(self):
        self.cpu = Xtensa()
        self.g = Game.from_buffer(self.cpu.mem, BASE)
        self.p = Progress.from_buffer(self.cpu.mem, SAVE)
        self.assertEqual(ct.sizeof(Progress), 288)
        ct.memset(ct.addressof(self.p), 0, ct.sizeof(Progress))
        self.p.unlocked, self.p.day = 1, 1000
        self.call = self.cpu.call

    def start(self, mode=0, daily=0, seed=42):
        self.call('sr_open', BASE, SAVE, self.p.unlocked, seed, mode, daily)
        self.call('sr_step', BASE)
        self.assertEqual(self.g.phase, READY)

    def finish(self, stars, daily=0):
        self.g.phase = WON if stars else LOST
        self.g.stars = stars
        self.assertTrue(self.call('sr_record', BASE, SAVE, daily))
        after = bytes(self.p)
        self.assertFalse(self.call('sr_record', BASE, SAVE, daily))
        self.assertEqual(bytes(self.p), after)

    def test_unique_stars_and_chest(self):
        p = self.p
        for i in range(5):
            self.assertFalse(self.call('sr_chest', SAVE))
            self.start()
            self.finish(2)
            self.assertEqual((p.unlocked, p.stars[i], p.earned), (i+2, 2, 9))
        self.assertTrue(self.call('sr_chest', SAVE))
        self.assertFalse(self.call('sr_chest', SAVE))
        self.assertEqual((p.coins,p.chests,p.hammer,p.switch,p.shuffle), (65,1,1,1,1))
        self.call('sr_open', BASE,SAVE,1,42,0,0)
        self.finish(1)
        self.assertEqual((p.unlocked,p.stars[0],p.earned), (6,2,5))

    def test_modes_streak_and_loss(self):
        p = self.p
        for mode, expected in enumerate([18,14,12]):
            self.start(mode)
            self.assertEqual((self.g.moves,self.g.difficulty), (expected, mode))
        for streak, gift in [(2,1),(3,3),(5,5)]:
            p.streak=streak
            self.start()
            self.assertIn(gift,self.g.power)
        self.g.roundCombos, self.g.roundCleared, self.g.roundChain = 10,112,6
        self.finish(3)
        self.assertEqual((p.streak,p.peakStreak,p.cleared,p.achievements), (6,6,112,15))
        self.start(1)
        self.finish(2)
        self.assertEqual((p.hardWins,p.earned,p.achievements), (1,14,31))
        self.start()
        self.finish(0)
        self.assertEqual((p.streak,p.earned,p.won,p.played), (0,0,2,3))

    def test_spin_once_per_day(self):
        p = self.p
        for prize in range(1,7):
            p.day+=1
            self.assertTrue(self.call('sr_spin', SAVE, prize-1))
            self.assertEqual((p.prize,p.lastSpin), (prize,p.day))
            self.assertFalse(self.call('sr_spin', SAVE, 1))
        self.assertEqual((p.coins,p.hammer,p.switch,p.shuffle), (50,1,1,1))
        p.day-=1
        self.assertFalse(self.call('sr_spin', SAVE, 1))

    def test_daily_is_fixed_and_separate(self):
        p = self.p
        p.streak=8
        self.start(daily=1)
        board=bytes(self.g)
        self.finish(3,1)
        self.start(2,1,456)
        self.assertEqual(board,bytes(self.g))
        self.finish(3,1)
        self.assertEqual((p.coins,p.dailyWins,p.unlocked,p.streak,sum(p.stars)),(25,1,1,8,0))
        p.day+=1
        self.start(daily=1)
        self.assertNotEqual(board,bytes(self.g))
        self.finish(1,1)
        self.assertEqual((p.coins,p.dailyWins), (50,2))

    def test_stock_only_after_valid_use(self):
        p=self.p
        self.start()
        for item, cost in [(HAMMER,15), (SWITCH,20), (SHUFFLE,10)]:
            p.coins=cost-1
            self.assertFalse(self.call('sr_buy',SAVE,item))
            p.coins+=1
            self.assertTrue(self.call('sr_buy',SAVE,item))
            self.assertEqual(p.coins,0)
        self.assertTrue(self.call('sr_tool',BASE,SAVE,SHUFFLE,0,0))
        self.assertEqual(p.shuffle,1)
        self.assertFalse(self.call('sr_tool',BASE,SAVE,SHUFFLE,0,0))
        self.call('sr_step',BASE)
        self.assertTrue(self.call('sr_tool',BASE,SAVE,SHUFFLE,0,0))
        self.assertEqual(p.shuffle,0)
        self.call('sr_step',BASE)
        self.assertFalse(self.call('sr_tool',BASE,SAVE,SHUFFLE,0,0))
        self.g.boosters=0
        self.assertFalse(self.call('sr_tool',BASE,SAVE,SWITCH,0,2))
        self.assertEqual((self.g.boosters,p.switch), (0,1))

    def test_opening_powers_and_costumes(self):
        p, g = self.p, self.g
        for choice, power in enumerate((1, 3, 5), 1):
            self.call('sr_open',BASE,SAVE,1,42,0,0)
            p.coins = choice * 5 - 1
            self.assertFalse(self.call('sr_launch',BASE,SAVE,choice))
            self.assertEqual(g.loadout,0)
            p.coins += 1
            self.assertTrue(self.call('sr_launch',BASE,SAVE,choice))
            self.assertEqual((p.coins,g.loadout),(0,choice))
            self.assertIn(power,g.power)
            p.coins = 50
            self.assertFalse(self.call('sr_launch',BASE,SAVE,choice))
            self.assertEqual(p.coins,50)
        self.call('sr_open',BASE,SAVE,1,42,0,1)
        self.assertFalse(self.call('sr_launch',BASE,SAVE,1))
        for mask, last in ((0,0),(0x81,1),(0x3f,3),(255,4)):
            p.achievements = mask
            self.assertEqual(self.call('sr_outfit',SAVE,last),last)
            self.assertEqual(self.call('sr_outfit',SAVE,last+1),0)

    def test_extra_moves_once(self):
        p, g = self.p, self.g
        self.start()
        p.coins = 24
        g.phase, g.moves = LOST, 0
        self.assertFalse(self.call('sr_continue',BASE,SAVE))
        p.coins, g.expired = 50, 1
        self.assertFalse(self.call('sr_continue',BASE,SAVE))
        g.expired = 0
        self.assertTrue(self.call('sr_continue',BASE,SAVE))
        self.assertEqual((p.coins,g.moves,g.phase),(25,5,READY))
        g.phase, g.moves = LOST, 0
        self.assertFalse(self.call('sr_continue',BASE,SAVE))
        self.finish(0)
        self.assertEqual((p.coins,p.played),(25,1))

    def test_last_level_and_all_badges(self):
        p=self.p
        p.unlocked=200
        p.stars[:199]=[1]*199
        p.combos,p.bestChain,p.streak,p.dailyWins=10,5,2,1
        self.start(2)
        self.finish(3)
        self.assertEqual((p.unlocked,p.stars[199],p.achievements), (200,3,255))


if __name__ == '__main__':
    unittest.main()
