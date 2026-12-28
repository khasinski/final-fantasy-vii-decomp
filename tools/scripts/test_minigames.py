"""Gameplay checks for the four retail minigame overlays."""

import struct
import unittest

from ps1_test import LinkedGame, game_layout, offsets, profile_suite


class Snowboard(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game("snobo")

    def score(self, time, crashes, balloons):
        m, s = self.mem, self.sym
        m.write32(s["g_SnowRunTime"], time)
        m.write16(s["g_SnowCrashCount"], crashes)
        m.write16(s["g_SnowBalloonCount"], balloons)
        self.call(s["SnowCalcRunScore"])
        return tuple(m.read16(s["g_Snow" + name + "Score"]) for name in ("Tech", "Time", "Balloon", "Total"))

    def test_bcd_rounding_and_caps(self):
        self.assertEqual(self.score(0x01599999, 0, 41), (30, 30, 40, 100))
        self.assertEqual(self.score(0x02019999, 1, 23), (29, 30, 23, 82))
        self.assertEqual(self.score(0x02020000, 1, 23), (29, 29, 23, 81))
        self.assertEqual(self.score(0x03020000, 31, 0), (0, 0, 0, 0))

    def test_first_fork_latches_score_once(self):
        m, s = self.mem, self.sym
        m.write16(s["g_SnowRunScored"], 0)
        m.write16(s["g_SnowCurSec"], 277)
        self.call(s["SnowScoreBeforeFork"])
        self.assertEqual(m.read16(s["g_SnowRunScored"]), 0)
        m.write16(s["g_SnowCurSec"], 278)
        m.write16(s["g_SnowBalloonCount"], 13)
        self.call(s["SnowScoreBeforeFork"])
        m.write16(s["g_SnowBalloonCount"], 40)
        self.call(s["SnowScoreBeforeFork"])
        self.assertEqual(m.read16(s["g_SnowBalloonScore"]), 13)
        self.assertEqual(m.read16(s["g_SnowRunScoredCopy"]), 1)


class Highway(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game("highway")
        (cls.size, cls.status, cls.x, cls.z, cls.width, cls.player, cls.boss,
         cls.enemy, cls.inactive) = game_layout(cls.version, [
            "sizeof(HighwayRider)", "__builtin_offsetof(HighwayRider, state.common.status)",
            "__builtin_offsetof(HighwayRider, state.common.x)", "__builtin_offsetof(HighwayRider, state.common.z)",
            "__builtin_offsetof(HighwayRoadSegment, width)", "HIGHWAY_PLAYER", "HIGHWAY_BOSS",
            "HIGHWAY_ENEMY0", "HIGHWAY_RIDER_INACTIVE",
        ], header="src/retail/highway/highway_private.h")

    def test_spawn_rolls_include_occupied_slots(self):
        m, s = self.mem, self.sym
        first = s["g_HighwayRiders"] + self.enemy * self.size + self.status
        for i in (0, 2):
            m.write32(first + i * self.size, self.inactive)
        m.write32(first + self.size, 0)
        rolls = iter([60, 0, 1])
        spawned = []
        self.services[s["rand"]] = lambda *_: next(rolls)
        self.services[s["HighwayEnemySpawn"]] = lambda index, *_: spawned.append(index) or 0
        m.write8(s["g_HighwayEnemiesDisabled"], 1)
        m.write8(s["g_HighwayEnemySpawnDelay"], 2)
        self.call(s["HighwayEnemiesSpawn"])
        m.write8(s["g_HighwayEnemiesDisabled"], 0)
        self.call(s["HighwayEnemiesSpawn"])
        self.assertEqual(m.read8(s["g_HighwayEnemySpawnDelay"]), 0)
        self.assertFalse(spawned)
        self.call(s["HighwayEnemiesSpawn"])
        self.assertEqual(spawned, [self.enemy])
        self.assertEqual(list(rolls), [])

    def test_boss_keeps_extra_distance_from_both_edges(self):
        m, s = self.mem, self.sym
        m.write32(s["g_HighwayTrackPos"], 0)
        m.write16(s["g_HighwayRoad"] + self.width, 1024)
        for rider, limit in ((self.player, 416), (self.boss, 296)):
            base = s["g_HighwayRiders"] + rider * self.size
            for sign in (-1, 1):
                m.write32(base + self.z, 0)
                m.write32(base + self.x, sign * 512 * 256)
                self.call(s["HighwayRiderClamp"], rider)
                self.assertEqual(m.read32(base + self.x), sign * limit * 256 & 0xFFFFFFFF)


class Condor(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game("condor")
        header = "src/retail/condor/combat.h"
        cls.unit = offsets(cls.version, "CondorUnit", "flags hp frame attack unitClass hitTimer stepTimer damage",
                           header=header)
        cls.arrow, cls.hurt, cls.data, cls.hit_size = game_layout(cls.version, [
            "CONDOR_FRAME_ARROW", "CONDOR_UNIT_HURT", "CONDOR_DATA", "sizeof(CondorHit)",
        ], header=header)

    def setUp(self):
        super().setUp()
        m, s, u = self.mem, self.sym, self.unit
        self.weapon, self.first, self.second = 0x801C0000, 0x801C0100, 0x801C0200
        # The map normally supplies this match-up table. Attack class 1
        # against class 2 does 75% of the attack, rounded down.
        m.write16(self.data + 2 * 12, 0x100)
        m.write8(self.data + 0x100 + 20 + 2, 75)
        m.write8(self.weapon + u.unitClass, 1)
        m.write8(self.weapon + u.attack, 11)
        m.write16(s["g_CondorCurUnit"], -1)
        m.write16(s["g_CondorHitCount"], 2)
        for i, target in enumerate((self.first, self.second)):
            m.write32(s["g_CondorHits"] + i * self.hit_size, target)
            m.write8(target + u.unitClass, 2)
            m.write8(target + u.hp, 20)
            m.write16(target + u.stepTimer, 5)
        for name in ("CondorFindOverlaps", "CondorResetUnitAnim", "CondorInitPopupDigits", "AkaoExec"):
            self.services[s[name]] = lambda *_: 0

    def test_arrow_rehits_first_without_extending_timer(self):
        m, u = self.mem, self.unit
        m.write8(self.weapon + u.frame, self.arrow + 1)
        m.write16(self.first + u.flags, self.hurt)
        m.write16(self.first + u.hitTimer, 7)
        self.assertEqual(self.call(self.sym["CondorHitEnemies"], self.weapon), 1)
        self.assertEqual(m.read8(self.first + u.hp), 12)
        self.assertEqual(m.read16(self.first + u.hitTimer), 7)
        self.assertEqual(m.read16(self.first + u.stepTimer), 0)
        self.assertEqual(m.read8(self.second + u.hp), 20)

    def test_area_damage_requires_clear_flag_and_expired_timer(self):
        m, u = self.mem, self.unit
        m.write8(self.weapon + u.frame, self.arrow + 2)
        m.write16(self.first + u.flags, self.hurt)
        m.write16(self.second + u.hitTimer, 1)
        self.assertEqual(self.call(self.sym["CondorHitEnemies"], self.weapon), 0)
        self.assertEqual([m.read8(t + u.hp) for t in (self.first, self.second)], [20, 20])
        m.write16(self.first + u.flags, 0)
        m.write16(self.second + u.hitTimer, 0)
        self.assertEqual(self.call(self.sym["CondorHitEnemies"], self.weapon), 0)
        for target in (self.first, self.second):
            self.assertEqual(m.read8(target + u.hp), 12)
            self.assertEqual(m.read16(target + u.hitTimer), 40)
            self.assertTrue(m.read16(target + u.flags) & self.hurt)

    def test_shot_at_allies_skips_first_hurt_unit(self):
        m, u = self.mem, self.unit
        m.write16(self.first + u.flags, self.hurt)
        m.write16(self.second + u.hitTimer, 4)
        self.assertEqual(self.call(self.sym["CondorHitAllies"], self.weapon), 1)
        self.assertEqual(m.read8(self.first + u.hp), 20)
        self.assertEqual(m.read8(self.second + u.hp), 12)
        self.assertEqual(m.read16(self.second + u.hitTimer), 4)


class Chocobo(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game("chocobo")
        header = "src/retail/chocobo/chocobo_retail.h"
        cls.racer = offsets(cls.version, "Chocobo", """
            segment nextSegment speed targetSpeed runSpeed topSpeed paceSpeed cooperation stamina maxStamina
            dashTime animation laneWeight laneStep rank spurtSegment speedChange acceleration
            autoControl raceStyle canSpurt spurtLane smoothLane
        """, header=header)
        cls.size, cls.segment_size, cls.lines, cls.dash, cls.tired = game_layout(cls.version, [
            "sizeof(Chocobo)", "sizeof(ChocoboTrackSegment)", "__builtin_offsetof(ChocoboTrack, racingLines)",
            "CHOCOBO_ANIM_DASH", "CHOCOBO_ANIM_TIRED",
        ], header=header)

    def setUp(self):
        super().setUp()
        m, s, r = self.mem, self.sym, self.racer
        self.bird = bird = s["g_ChocoboRacers"]
        m.write_bytes(bird, bytes(self.size))
        track, segments, lines = 0x801B0000, 0x801B1000, 0x801B2000
        m.write32(s["g_ChocoboTrack"], track)
        m.write32(s["g_ChocoboSegments"], segments)
        m.write32(track + self.lines, lines)
        m.write32(s["g_ChocoboSegCount"], 40)
        # A straight stretch, crossing edge 11 at z=0. The next edge
        # lies ahead in the negative z direction.
        for i in range(40):
            z = (11 - i) * 100
            m.write_bytes(segments + i * self.segment_size, struct.pack("<8h", -256, 0, z, 0, 256, 0, z, 0))
        m.write32(s["g_ChocoboPlayerRacing"], -1)
        m.write32(s["g_ChocoboRaceStarted"], 1)
        m.write32(s["g_ChocoboLastRacerId"], 5)
        m.write32(s["g_ChocoboButtons"], 0)
        for field, value in ((r.segment, 10), (r.nextSegment, 11), (r.cooperation, 64),
                             (r.runSpeed, 1024), (r.topSpeed, 1600), (r.acceleration, 100),
                             (r.laneWeight, 128), (r.laneStep, 8), (r.rank, 3), (r.spurtSegment, 30)):
            m.write16(bird + field, value)
        m.write32(bird + r.stamina, 100)
        m.write32(bird + r.maxStamina, 3000)
        self.services[s["rand"]] = lambda *_: 0

    def test_spurt_ai_blends_lane_twice_and_starts_dash(self):
        m, s, r = self.mem, self.sym, self.racer
        m.write16(self.bird + r.autoControl, 1)
        m.write16(self.bird + r.raceStyle, 3)  # RACE_STYLE_SPURT
        m.write16(self.bird + r.spurtSegment, 10)
        m.write16(self.bird + r.canSpurt, 1)
        m.write16(self.bird + r.spurtLane, 192)
        m.write16(self.bird + r.smoothLane, 128)
        m.write16(self.bird + r.laneStep, 4)
        self.call(s["ChocoboMoveRacer"], 0)
        # 128 -> 136 in the style branch -> 143 in the common spurt path.
        self.assertEqual(m.read16(self.bird + r.smoothLane), 135)
        # Steering then takes one step back towards racing line zero.
        self.assertEqual(m.read16(self.bird + r.laneWeight), 139)
        self.assertEqual(m.read16(self.bird + r.dashTime), 49)
        self.assertEqual(m.read32(s["g_ChocoboFinalSpurt"]), 0xFFFFFFFF)

    def test_manual_dash_and_lane_limit(self):
        m, s, r = self.mem, self.sym, self.racer
        m.write16(self.bird + r.laneWeight, 214)
        m.write32(s["g_ChocoboButtons"], 0x8020)  # left and circle
        self.call(s["ChocoboMoveRacer"], 0)
        self.assertEqual(m.read16(self.bird + r.segment), 11)
        self.assertEqual(m.read16(self.bird + r.nextSegment), 12)
        self.assertEqual(m.read16(self.bird + r.dashTime), 1)
        self.assertEqual(m.read32(self.bird + r.stamina), 90)
        self.assertEqual(m.read16(self.bird + r.animation), self.dash)
        self.assertEqual(m.read16(self.bird + r.speed), 1600)
        self.assertEqual(m.read16(self.bird + r.laneWeight), 216)

    def test_exhaustion_on_last_dash_tick(self):
        m, r = self.mem, self.racer
        m.write16(self.bird + r.dashTime, 1)
        m.write32(self.bird + r.stamina, 9)
        self.call(self.sym["ChocoboMoveRacer"], 0)
        self.assertEqual(m.read16(self.bird + r.dashTime), 0)
        self.assertEqual(m.read32(self.bird + r.stamina), 0)
        self.assertEqual(m.read16(self.bird + r.animation), self.tired)
        self.assertEqual(m.read16(self.bird + r.speed), 1200)

    def test_speed_order_caps_at_five_quarters(self):
        m, r = self.mem, self.racer
        m.write16(self.bird + r.targetSpeed, 1270)
        m.write16(self.bird + r.speedChange, 10)
        self.call(self.sym["ChocoboMoveRacer"], 0)
        self.assertEqual(m.read16(self.bird + r.targetSpeed), 1280)
        self.assertEqual(m.read16(self.bird + r.speedChange), 9)
        self.assertEqual(m.read32(self.bird + r.stamina), 98)


def load_tests(loader, tests, pattern):
    suite = unittest.TestSuite()
    for case in (Snowboard, Highway, Condor, Chocobo):
        suite.addTests(profile_suite(loader, retail=case))
    return suite


if __name__ == "__main__":
    unittest.main()
