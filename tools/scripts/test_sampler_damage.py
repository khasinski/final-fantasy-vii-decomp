"""Hit rolls and damage in the early SAMPLER battle overlay."""

import unittest

from ps1_test import LinkedGame, constants, game_layout, offsets


class SamplerDamage(LinkedGame):
    version = "SAMPLER"

    @classmethod
    def setUpClass(cls):
        cls.load_game("battle")
        cls.flags = constants(cls.version, """
            FORMULA_PHYSICAL FORMULA_MAGICAL FORMULA_MAGICAL_POWER FORMULA_FIXED FORMULA_HALF_HP
            UNIT_BACK_ROW UNIT_DEFENDING UNIT_STOPPED TARGET_TOGGLE_MULTIPLE HIT_CRITICAL
            HIT_HEAL HIT_NO_NUMBER AFFINITY_DEATH AFFINITY_NULLIFY AFFINITY_ABSORB AFFINITY_HALF
            AFFINITY_DOUBLE AFFINITY_SURE_HIT ATTACK_ALWAYS_CRITICAL
        """.split())
        cls.unit = offsets(cls.version, "BattleUnit", "level physAttack magAttack accuracy status curHP")
        cls.attack = offsets(cls.version, "BattleAttackInfo", "targetCount targetFlags affinity")
        cls.units, cls.size = game_layout(cls.version, ["__builtin_offsetof(BattleState, units)", "sizeof(BattleUnit)"])

    def setUp(self):
        super().setUp()
        m, s = self.mem, self.sym
        self.attacker = s["g_BattleState"] + self.units
        self.target = self.attacker + self.size
        self.info = s["g_BattleAttackInfo"]
        self.hit = s["g_BattleHitFlags"]
        self.index = s["g_KernRndTablePos"]
        m.write_bytes(self.attacker, bytes(2 * self.size))
        m.write32(self.hit, 0)
        m.write32(self.info + self.attack.affinity, 0)
        m.write32(self.info + self.attack.targetFlags, 0)
        m.write8(self.index, 0)
        m.write8(s["g_KernRndTablePos2"], 0)
        m.write_bytes(s["g_KernRndTable"], bytes(256))

    def test_only_ffff_rolls_one_hundred(self):
        s, m = self.sym, self.mem
        for high, low, expected in ((0, 0, 1), (255, 254, 99), (255, 255, 100)):
            m.write8(self.index, 0)
            m.write8(s["g_KernRndTablePos2"], 1)
            m.write_bytes(s["g_KernRndTable"], bytes([high, low]))
            self.assertEqual(self.call(s["BattleGetRndPercent"]), expected)
            self.assertEqual(m.read8(s["g_KernRndTablePos2"]), 5)

    def test_physical_strict_hit_inclusive_critical(self):
        m, s = self.mem, self.sym
        m.write16(self.attacker + self.unit.level, 1)
        m.write16(self.attacker + self.unit.accuracy, 1)
        self.assertEqual(self.call(s["BattleRollPhysicalHit"], 0, 1), 0)
        self.assertEqual(m.read8(self.index), 1)
        m.write16(self.attacker + self.unit.accuracy, 2)
        self.assertEqual(self.call(s["BattleRollPhysicalHit"], 0, 1), 1)
        self.assertEqual(m.read8(self.index), 3)
        self.assertEqual(m.read32(self.hit), self.flags.HIT_CRITICAL)

    def test_guaranteed_hits_consume_different_rolls(self):
        m, s, f = self.mem, self.sym, self.flags
        m.write32(self.target + self.unit.status, f.UNIT_STOPPED)
        self.assertEqual(self.call(s["BattleRollPhysicalHit"], 0, 1), 1)
        self.assertEqual(m.read8(self.index), 0)
        m.write32(self.info + self.attack.affinity, f.AFFINITY_SURE_HIT)
        self.assertEqual(self.call(s["BattleRollMagicalHit"], 0, 1, f.ATTACK_ALWAYS_CRITICAL), 1)
        self.assertEqual(m.read8(self.index), 1)
        self.assertEqual(m.read32(self.hit), 0)
        m.write32(self.info + self.attack.affinity, 0)
        self.assertEqual(self.call(s["BattleRollMagicalHit"], 0, 1, f.ATTACK_ALWAYS_CRITICAL), 1)
        self.assertEqual(m.read32(self.hit), f.HIT_CRITICAL)

    def damage(self, formula, power=16):
        return self.call(self.sym["BattleCalcDamage"], 0, 1, power, formula)

    def test_physical_rows_defend_and_triple_critical(self):
        m, f = self.mem, self.flags
        m.write16(self.attacker + self.unit.physAttack, 64)
        m.write32(self.attacker + self.unit.status, f.UNIT_BACK_ROW)
        m.write32(self.target + self.unit.status, f.UNIT_BACK_ROW | f.UNIT_DEFENDING)
        m.write32(self.hit, f.HIT_CRITICAL)
        # 64 * 240/256 = 60, both rows divide by three, defend halves, critical triples.
        self.assertEqual(self.damage(f.FORMULA_PHYSICAL), 30)
        self.assertEqual(self.damage(f.FORMULA_PHYSICAL, 0), 1)

    def test_magic_split_and_variance(self):
        m, f = self.mem, self.flags
        m.write16(self.attacker + self.unit.level, 10)
        m.write32(self.info + self.attack.targetFlags, f.TARGET_TOGGLE_MULTIPLE)
        m.write32(self.info + self.attack.targetCount, 1)
        self.assertEqual(self.damage(f.FORMULA_MAGICAL), 56)
        m.write32(self.info + self.attack.targetCount, 2)
        self.assertEqual(self.damage(f.FORMULA_MAGICAL), 37)
        # (60 + 22) * 2/3 truncates to 54 before 240/256 is applied.
        self.assertEqual(self.damage(f.FORMULA_MAGICAL_POWER, 1), 50)
        self.assertEqual(m.read8(self.index), 3)

    def test_affinity_priority_and_half_hp_without_variance(self):
        m, f = self.mem, self.flags
        m.write32(self.target + self.unit.curHP, 101)
        self.assertEqual(self.damage(f.FORMULA_HALF_HP), 50)
        affinity = self.info + self.attack.affinity
        m.write32(affinity, f.AFFINITY_HALF | f.AFFINITY_DOUBLE)
        self.assertEqual(self.damage(f.FORMULA_FIXED, 11), 5)
        m.write32(affinity, f.AFFINITY_NULLIFY | f.AFFINITY_ABSORB)
        self.assertEqual(self.damage(f.FORMULA_FIXED), 0)
        self.assertEqual(m.read32(self.hit), 0)
        m.write32(affinity, f.AFFINITY_ABSORB)
        self.assertEqual(self.damage(f.FORMULA_FIXED), 16)
        self.assertEqual(m.read32(self.hit), f.HIT_HEAL)
        m.write32(affinity, f.AFFINITY_DEATH | f.AFFINITY_NULLIFY)
        self.assertEqual(self.damage(f.FORMULA_FIXED), 101)
        self.assertEqual(m.read32(self.hit), f.HIT_NO_NUMBER)
        self.assertEqual(m.read8(self.index), 0)


if __name__ == "__main__":
    unittest.main()
