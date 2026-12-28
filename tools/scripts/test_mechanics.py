"""Exercise the linked PS1 code with synthetic saves and kernel records.

Run after make verify-all. Retail versions also need retail_link.py.
"""

import struct
import unittest

from check_layouts import measure
from ps1_test import LinkedGame, offsets, profile_suite


class SamplerResults(LinkedGame):
    version = "SAMPLER"

    @classmethod
    def setUpClass(cls):
        cls.load_game()
        cls.levels, cls.row_size, cls.items, cls.inventory = measure("SAMPLER", "SAMPLER", [
            "__builtin_offsetof(BattleRewards, levels)", "sizeof(CharacterLevelData)",
            "__builtin_offsetof(BattleRewards, items)", "__builtin_offsetof(SaveWork, inventory)",
        ])

    def test_exp_display_limit(self):
        m = self.mem
        first = self.sym["g_BattleRewards"] + self.levels
        second = first + self.row_size
        m.write_bytes(self.sym["g_ResultsExpStart"], struct.pack("<3i", 7998, 5980, 0))
        m.write_bytes(self.sym["g_ResultsExpGained"], struct.pack("<3i", 10, 10, 0))
        update = self.sym["SysResultsExpUpdate"]
        for _ in range(4):
            self.assertEqual(self.call(update), 1)
            self.assertEqual(m.read32(first + 4), 7998)
        self.assertEqual(self.call(update), 1)
        self.assertEqual(m.read32(first + 4), 8000)
        self.assertEqual(m.read32(first), 0)
        self.assertEqual(m.read16(first + 8), 61)
        self.assertEqual(m.read32(second + 4), 5980)
        self.assertEqual(self.call(update), 1)
        self.assertEqual(m.read32(second + 4), 5990)
        self.assertEqual(m.read32(second), 10)
        self.assertEqual(self.call(update), 0)

    def test_item_stack_before_free_slot(self):
        m = self.mem
        inventory = self.sym["Savemap"] + self.inventory
        m.write_bytes(inventory, bytes([0xFF]) * 1024)
        m.write16(inventory + 8, (97 << 9) | 3)
        # Each reward has an item id, quantity and taken flag.
        items = self.sym["g_BattleRewards"] + self.items
        m.write_bytes(items, struct.pack("<12h", 3, 5, 1, 7, 2, 1, 8, 1, 0, -1, 1, 1))
        self.call(self.sym["SysAddBattleEarnedItems"])
        self.assertEqual(m.read16(inventory + 8), (99 << 9) | 3)
        self.assertEqual(m.read16(inventory), (2 << 9) | 7)
        self.assertEqual(m.read16(inventory + 2), 0xFFFF)



class SamplerCamera(LinkedGame):
    version = "SAMPLER"

    @classmethod
    def setUpClass(cls):
        cls.load_game("battle")

    def test_opening_stops_at_first_end(self):
        # Table entry 1 selects opening 0. Both tracks have an extra shot
        # after END. A few more frames must leave the cursors on the first END.
        m, s = self.mem, self.sym
        m.write32(s["g_BattleOpeningCamera"], 1)
        m.write8(s["g_BattleCameraVariant"], 0)
        eye = s["g_BattleCameraPosStates"]
        target = s["g_BattleCameraTargetStates"]
        for frame in range(66):
            self.call(s["BattleRunCameraScripts"], -2, 0)
            if frame == 0:
                self.assertEqual(struct.unpack("<hhh", m.read_bytes(eye, 6)), (5471, -4501, 11571))
                self.assertEqual(m.read16(s["g_BattleCameraCount"]), 3)
            if frame >= 62:
                # X, Y, Z, cursor and wait counter of the selected variant.
                self.assertEqual(struct.unpack("<hhhxxHH", m.read_bytes(eye, 12)), (1500, -2000, 3300, 46, 0))
                self.assertEqual(struct.unpack("<hhhxxHH", m.read_bytes(target, 12)), (1500, -800, 0, 35, 0))
                self.assertEqual(m.read16(s["g_BattleCameraCount"]), 0)
            # SAMPLER's caller advances the callbacks after executing the scripts.
            self.call(s["BattleCameraUpdate"])


class Mechanics(LinkedGame):
    version = "PREVIEWS"

    @classmethod
    def setUpClass(cls):
        version = cls.version
        cls.load_game("batres", "namemenu")
        cls.sym = cls.entry["batres"] | cls.main
        cls.work = offsets(version, "SaveWork", "party partyID materia memory_bank_1 memory_bank_2 phs_visibility_mask")
        cls.char = offsets(version, "SavePartyMember",
                           "level limit_level kill_count limitUseCount curHP hp_base curMP mp_base exp "
                           "materia_weapon materia_armor")
        cls.record = offsets(version, "KernelCharRecord", "startLevelBias killsToLevel")
        cls.stride, cls.weapon_growth, cls.armor_growth, cls.results = measure("PREVIEWS", version, [
            "sizeof(SavePartyMember)", "__builtin_offsetof(ActiveCharacterData, weapon.materiaGrowth)",
            "__builtin_offsetof(ArmorRecord, materiaGrowth)", "__builtin_offsetof(BattleRewards, levels)",
        ])

        cls.orb = offsets(version, "MateriaData", "materiaType materiaAttributes elementIndex")
        cls.active = offsets(version, "ActiveCharacterData",
                             "physicalAttackElements halvedElements nullifiedElements absorbedElements")
        cls.materia_size, cls.support, cls.elemental = measure("PREVIEWS", version, [
            "sizeof(MateriaData)", "MATERIA_TYPE_SUPPORT", "MATERIA_SUPPORT_ELEMENTAL",
        ])

        cls.battle = offsets(version, "BattleState", "combatant scriptOpponentAliveMask scriptTargetMask")
        cls.unit_size, cls.hp = measure("PREVIEWS", version, [
            "sizeof(BattleUnit)", "__builtin_offsetof(BattleUnit, curHP)",
        ])

        cls.field = offsets(version, "FieldState", "pressedKeysRaw pressedKeys characterLock")
        cls.window = offsets(version, "WindowData", "state")
        cls.text_done, cls.down, cls.confirm = measure("PREVIEWS", version, ["WSTATE_TXT_DONE", "PAD_DOWN", "PAD_CIRCLE"])
        cls.event_size, cls.hit, cls.sequence = measure("PREVIEWS", version, [
            "sizeof(BattleEvent)", "__builtin_offsetof(BattleEvent, u.hit)", "BATTLE_EVENT_TARGET_SEQUENCE",
        ])

    def setUp(self):
        super().setUp()
        m = self.mem
        self.save = self.sym["Savemap"]
        self.member = self.save + self.work.party
        self.kernel = self.sym["g_CharacterTable"]
        m.write_bytes(self.save + self.work.partyID, bytes([0, 0xFF, 0xFF]))
        m.write8(self.member + self.char.level, 1)
        # With a multiplier of ten, the first two level thresholds are 1 and 1 + 4.
        m.write8(self.sym["g_StatGrowthCurves"], 10)

    def test_limit_levels(self):
        m = self.mem
        # The tenth kill unlocks the first limit of level two. Two uses unlock its second.
        m.write_bytes(self.kernel + self.record.killsToLevel, struct.pack("<8H", 10, 50, 5, 6, 2, 4, 3, 5))
        m.write8(self.member + self.char.limit_level, 2)
        m.write16(self.member + self.char.kill_count, 9)
        m.write_bytes(self.member + self.char.limitUseCount, struct.pack("<3H", 7, 1, 9))
        learn = self.entry["batres"]["LearnLimitBreaks"]
        self.assertEqual(self.call(learn, self.member, 1, 1), 0x18)
        self.assertEqual(self.call(learn, self.member, 0, 1), 0)
        self.assertEqual(m.read_bytes(self.member + self.char.limitUseCount, 6), struct.pack("<3H", 7, 3, 9))
        m.write8(self.member + self.char.limit_level, 4)
        m.write16(self.member + self.char.curHP, 123)
        self.call(learn, self.member, 0, 5)
        self.assertEqual(m.read16(self.member + self.char.curHP), 123)  # HP follows the three counters

    def test_growth_tiers(self):
        m = self.mem
        row = 0x80120000
        m.write32(row + 0x28, self.kernel)  # LevelUpRow.curve
        for tier in range(8):
            m.write8(self.sym["g_StatGrowthCurves"] + 2 * tier, (tier + 1) * 10)
        for overlay in self.entry:
            for level, tier in ((10, 0), (11, 1), (60, 5), (61, 6), (80, 6), (81, 7)):
                with self.subTest(overlay=overlay, level=level):
                    exp = self.call(self.entry[overlay]["SelectGrowthTierAndCalcExp"], row, level)
                    self.assertEqual(m.read32(row), tier)
                    self.assertEqual(exp, (tier + 1) * sum(i * i for i in range(1, level + 1)))

    def test_scripted_join(self):
        m = self.mem
        m.write8(self.kernel + self.record.startLevelBias, 1)  # odd startLevelBias
        m.write8(self.save + self.work.memory_bank_1 + 2, 3)  # BANK1_JOIN_LEVEL
        m.write32(self.member + self.char.exp, 999)
        self.call(self.entry["namemenu"]["JoinParty"], self.member)
        self.assertEqual(m.read8(self.member + self.char.level), 3)
        self.assertEqual(m.read32(self.member + self.char.exp), 5)
        self.assertEqual(m.read8(self.sym["g_KernRndTablePos"]), 16)  # eight rolls per level

    def test_average_join(self):
        m = self.mem
        # The joining member is visible too. The others occupy slots different from their IDs.
        m.write16(self.save + self.work.phs_visibility_mask, (1 << 0) | (1 << 3) | (1 << 1))
        m.write_bytes(self.member + self.stride, bytes([3, 3]))
        m.write_bytes(self.member + 2 * self.stride, bytes([1, 5]))
        m.write8(self.kernel + self.record.startLevelBias, 2)
        m.write32(self.member + self.char.exp, 1)
        self.call(self.entry["namemenu"]["JoinParty"], self.member)
        self.assertEqual(m.read8(self.member + self.char.level), 5)
        self.assertEqual(m.read32(self.member + self.char.exp), 31)  # previous EXP + 1 + 4 + 9 + 16
        self.assertEqual(m.read8(self.sym["g_KernRndTablePos"]), 32)

    def test_ko_in_reserve(self):
        m = self.mem
        m.write8(self.save + self.work.partyID, 1)
        m.write8(self.member, 3)  # character 3 in save slot 0
        m.write16(self.member + self.char.hp_base, 1)
        m.write16(self.member + self.char.mp_base, 1)
        m.write_bytes(self.sym["g_StatGrowthRolls"] + 12, bytes([100] * 24))  # HP and MP gain 100%
        m.write32(self.sym["g_BattleRewards"], 3)
        self.call(self.entry["batres"]["GiveReserveExp"], 1 << 3)
        self.assertEqual(m.read32(self.member + self.char.exp), 1)
        self.assertEqual(m.read8(self.member + self.char.level), 2)
        self.assertEqual(m.read16(self.member + self.char.hp_base), 11)
        self.assertEqual(m.read16(self.member + self.char.mp_base), 2)
        revived = self.version in ("PREVIEWS", "JP")
        self.assertEqual(m.read16(self.member + self.char.curHP), 10 if revived else 0)
        self.assertEqual(m.read16(self.member + self.char.curMP), 1 if revived else 0)

    def test_results_count_up(self):
        m = self.mem
        self.call(self.sym["SysResultsExpInit"], 6)
        self.call(self.entry["batres"]["GivePartyMemberExp"], self.member, 5, 0)
        self.assertEqual(m.read8(self.member + self.char.level), 3)
        self.assertEqual(m.read32(self.member + self.char.exp), 5)
        shown = self.sym["g_BattleRewards"] + self.results
        self.assertEqual(self.call(self.sym["SysResultsExpUpdate"], 0), 1)
        self.assertEqual(m.read8(shown + 9), 1)
        self.assertEqual(m.read32(shown + 4), 0)
        self.assertEqual(self.call(self.sym["SysResultsExpUpdate"], 1), 0)
        self.assertEqual(m.read8(shown + 9), 3)
        self.assertEqual(m.read32(shown + 4), 5)

    def test_elemental_pair(self):
        m = self.mem
        character = self.sym["g_ActiveCharacters"]
        m.write32(self.sym["s_Character"], character)
        support = self.sym["g_MateriaData"]
        paired = support + self.materia_size
        m.write_bytes(support, struct.pack("<4H", 1, 2, 0xFFFF, 0xFFFF))
        m.write8(support + self.orb.materiaType, self.support)
        m.write8(support + self.orb.materiaAttributes, self.elemental)
        m.write8(paired + self.orb.elementIndex, 2)
        effects = ("physicalAttackElements", "halvedElements", "nullifiedElements", "absorbedElements")
        for effect in effects:
            m.write16(character + getattr(self.active, effect), 0)

        def equip(left, right, armor, slots=(6, 7)):
            self.call(self.sym["SysApplyLinkedSlots"], *slots, left, right, 0, 0, armor)
            return tuple(m.read16(character + getattr(self.active, name)) for name in effects)

        # Only the linked slots apply the second materia's element. Either order works.
        self.assertEqual(equip(0, 1, 0, slots=(5, 5)), (0, 0, 0, 0))
        self.assertEqual(equip(0, 1, 0), (4, 0, 0, 0))
        self.assertEqual(equip(1, 0, 1, slots=(2, 3)), (4, 4, 0, 0))
        self.assertEqual(equip(100 << 8, 1, 1), (4, 4, 4, 0))
        self.assertEqual(equip(1, 200 << 8, 1), (4, 4, 4, 4))

    def test_mastered_materia(self):
        m = self.mem
        inventory = self.save + self.work.materia
        weapon = self.member + self.char.materia_weapon
        armor = self.member + self.char.materia_armor
        m.write32(inventory, 0xFFFFFFFF)
        m.write_bytes(weapon, b"\xff" * 64)
        m.write8(self.sym["g_ActiveCharacters"] + self.weapon_growth, 2)
        m.write8(self.sym["g_ArmorTable"] + self.armor_growth, 1)
        # One more star at 100 AP, mastery at 200. The same orb in armor earns half as much.
        m.write_bytes(self.sym["g_MateriaData"], struct.pack("<4H", 1, 2, 0xFFFF, 0xFFFF))
        m.write32(weapon, 0)
        m.write32(weapon + 4, 0x122C)  # Enemy Skill
        m.write32(armor, 0)
        self.call(self.sym["SysGiveApToEquippedMateria"], 0, 100)
        self.assertEqual(m.read32(weapon), 0xFFFFFF00)
        self.assertEqual(m.read32(weapon + 4), 0x122C)
        self.assertEqual(m.read32(armor), 100 << 8)
        self.assertEqual(m.read16(self.sym["g_MateriaLevelUpMasks"]), 0x101)
        self.assertEqual(m.read32(inventory), 0)
        self.assertEqual(m.read8(self.sym["g_ObtainedMateriaCount"]), 1)

    def test_full_materia_inventory(self):
        m = self.mem
        inventory = self.save + self.work.materia
        # The first lowest-ranked orb wins a tie even when it has more AP.
        m.write_bytes(self.sym["g_MateriaRanks"], bytes([7, 2, 2]))
        m.write_bytes(inventory, struct.pack("<3I", 0, (200 << 8) | 1, 2))
        m.write_bytes(inventory + 12, bytes(197 * 4))
        self.call(self.sym["SysAddMateriaReplacingLowest"], 3)
        self.assertEqual(m.read_bytes(inventory, 12), struct.pack("<3I", 0, 3, 2))
        self.assertEqual(m.read8(self.sym["g_ObtainedMateriaCount"]), 0)

    def test_opening_reaches_formation_camera(self):
        s = self.load_overlay("battle")
        m = self.mem
        camera, = measure("PREVIEWS", self.version, ["__builtin_offsetof(BattleData, activeEncounter.camera[1])"])
        placement = s["g_BattleData"] + camera
        m.write_bytes(placement, struct.pack("<6h", 600, -200, 3200, 40, 300, -70))
        m.write8(s["g_BattleOpeningCamera"], 0)
        m.write8(s["g_BattleCameraPlacement"], 1)
        eye, target = s["g_BattleCameraPosStates"], s["g_BattleCameraTargetStates"]
        for frame in range(61):
            # PREVIEWS and the releases advance the callbacks inside this function.
            self.call(s["BattleRunCameraScripts"], -2, 0)
            if frame == 0:
                self.assertEqual(struct.unpack("<hhh", m.read_bytes(eye, 6)), (1000, -32000, 1000))
                self.assertEqual(struct.unpack("<hhh", m.read_bytes(target, 6)), (-1000, -1000, -1000))
                self.assertEqual(m.read16(s["g_BattleCameraCount"]), 6)
            if frame == 30:
                self.assertEqual(struct.unpack("<hhh", m.read_bytes(eye, 6)), (800, -16100, 2100))
        self.assertEqual(m.read16(s["g_BattleCameraCount"]), 0)
        self.assertEqual(m.read_bytes(eye, 6), m.read_bytes(placement, 6))
        self.assertEqual(m.read_bytes(target, 6), m.read_bytes(placement + 6, 6))

    def test_ai_lowest_living_hp(self):
        battle = self.load_overlay("battle")
        state = battle["g_BattleState"]
        m = self.mem
        script = 0x80180000
        m.write32(battle["g_CurrentAction"], 0x80181000)  # space for BattleScriptVm
        # The example in BattleOpcodeCycle, followed by END.
        m.write_bytes(script, bytes.fromhex("12 70 20 02 A0 20 03 60 41 80 85 90 73"))
        for slot, hp in enumerate([8, 41, 8, 0]):
            m.write32(state + self.battle.combatant + slot * self.unit_size + self.hp, hp)
        for living, expected in ((0b111, 0b101), (0b110, 0b100), (0b010, 0b010), (0, 0)):
            with self.subTest(living=living):
                m.write16(state + self.battle.scriptOpponentAliveMask, living)
                m.write16(state + self.battle.scriptTargetMask, 0xFFFF)
                self.call(battle["BattleOpcodeCycle"], 4, script, 0)
                self.assertEqual(m.read16(state + self.battle.scriptTargetMask), expected)

    def test_ask_cursor_and_control(self):
        field = self.load_overlay("field")
        m = self.mem
        state = field["g_FieldState"]
        window = field["g_WindowData"]
        answer = self.save + self.work.memory_bank_1 + 12
        script = 0x80180000
        # ASK in window zero, lines 2 through 4, using byte 12 of the first bank.
        m.write_bytes(script, bytes([0x48, 1, 0, 0, 2, 4, 12]))
        m.write32(field["g_FieldScripts"], script)
        m.write32(field["g_FieldStatePtr"], state)
        m.write8(field["g_CurrentEntity"], 0)
        if self.version != "JP_INT":  # International has no field event debugger.
            m.write8(field["g_DebugLevel"], 0)
        self.silence(field["AkaoExec"])
        for lock in (0, 1):
            with self.subTest(previous_lock=lock):
                m.write8(field["g_CharacterLock"], lock)
                m.write8(field["g_WindowToEntity"], 0)
                m.write8(field["g_WindowCount"], 1)
                m.write16(field["g_FieldScriptPC"], 0)
                m.write16(window + self.window.state, self.text_done)
                m.write8(answer, 2)
                m.write32(state + self.field.pressedKeysRaw, self.down)
                m.write32(state + self.field.pressedKeys, 0)
                self.assertEqual(self.call(field["OpcodeFuncAsk"]), 1)
                self.assertEqual(m.read8(answer), 3)
                self.assertEqual(m.read16(field["g_FieldScriptPC"]), 0)
                self.assertEqual(m.read8(state + self.field.characterLock), 1)
                # With a minimum-size window, confirmation and the next update suffice.
                m.write32(state + self.field.pressedKeysRaw, 0)
                m.write32(state + self.field.pressedKeys, self.confirm)
                self.assertEqual(self.call(field["OpcodeFuncAsk"]), 1)
                self.assertEqual(m.read16(field["g_FieldScriptPC"]), 0)
                m.write32(state + self.field.pressedKeys, 0)
                self.assertEqual(self.call(field["OpcodeFuncAsk"]), 0)
                self.assertEqual(m.read16(field["g_FieldScriptPC"]), 7)
                self.assertEqual(m.read8(state + self.field.characterLock), lock)
                self.assertEqual(m.read8(answer), 3)


class RetailMechanics(Mechanics):
    def test_knight_sequence(self):
        # Run the parent timeline. Leave file requests in BATTLE's ring and
        # record the handoff to each model without loading textures or skeletons.
        s = self.load_overlay("battle") | self.load_overlay("magic_knights")
        m = self.mem
        slot = s["g_BattleEffectSlots"]
        queued = s["g_BattleEventWriteIndex"]
        m.write16(s["g_BattleEffectCursor"], 0)
        m.write32(s["g_BattleEffectCallbacks"], s["MagicUpdateKnights"])
        m.write32(queued, 0)
        m.write32(slot, 0)
        m.write8(s["g_BattlePaused"], 0)
        for name in ("CompMatrix", "MagicAnimationRegister", "MagicSpawnShake", "BattleAkaoCommand",
                     "BattleStartStageFade", "BattleWaitCdrom", "BattleSetLoadTimToVram"):
            self.services[s[name]] = lambda *_: 0

        starts, fades = [], []

        def start(file, model, callback, _):
            starts.append((m.read16(slot + 2), file, model, callback, m.read32(queued)))
            return 0

        self.services[s["MagicStartKnight"]] = start
        self.services[s["BattleDetachedRegister"]] = lambda fn, *_: fades.append((m.read16(slot + 2), fn)) or 0
        for frame in range(1131):
            if frame == 169:
                m.write8(s["g_BattlePaused"], 1)
                self.call(s["MagicUpdateKnights"])
                self.assertEqual(m.read16(slot + 2), frame)
                self.assertEqual(len(starts), 1)
                m.write8(s["g_BattlePaused"], 0)
            self.call(s["MagicUpdateKnights"])

        buffers = struct.unpack("<II", m.read_bytes(s["g_MagicKnightFiles"], 8))
        self.assertNotEqual(*buffers)
        self.assertEqual(m.read32(queued), 15)
        file_id, buffer, load = measure("PREVIEWS", self.version, [
            "__builtin_offsetof(BattleEvent, u.file)", "__builtin_offsetof(BattleEvent, buffer)",
            "BATTLE_EVENT_LOAD_FILE",
        ])
        for i in range(15):
            event = s["g_BattleEventArgs"] + i * self.event_size
            self.assertEqual(m.read32(s["g_BattleEventTypes"] + i * 4), load)
            self.assertEqual(m.read16(event + file_id), 0xB + i)
            # Scene and final textures use A. The 13 models alternate A, B, A...
            self.assertEqual(m.read32(event + buffer), buffers[0 if i in (0, 14) else (i - 1) % 2])

        frames = [115, 169, 228, 272, 336, 387, 429, 493, 536, 652, 718, 779, 895]
        self.assertEqual(len(starts), len(frames))
        models = [starts[0][2], starts[1][2]]
        self.assertEqual(models[0], s["g_MagicKnightModels"])
        self.assertNotEqual(*models)
        knights = ["FirstKnight", *(f"Knight{i}" for i in range(2, 13)), "Arthur"]
        self.assertEqual(starts, [
            (frame, buffers[i % 2], models[i % 2], s["MagicUpdate" + knights[i]], i + 2)
            for i, frame in enumerate(frames)
        ])
        self.assertEqual(fades, [(1130, s["BattleFadeInAfterSummon"])])
        self.assertEqual(m.read16(slot), 0xFFFF)

    def test_knight_damage(self):
        battle = self.load_overlay("battle")
        magic = self.load_overlay("magic_knights")
        m = self.mem
        cursor = magic["g_MagicTargetCursor"]
        queued = battle["g_BattleEventWriteIndex"]
        damage = magic["MagicQueueKnightDamage"]
        # A repeated slot and a decreasing slot each begin the next knight's hit.
        slots = [3, 5, 5, 7, 3]
        m.write_bytes(battle["g_BattleTargetSlots"], bytes(slots + [0xFF]))
        m.write32(cursor, 0)
        m.write32(queued, 0)
        m.write8(battle["g_BattlePaused"], 1)
        self.call(damage)
        self.assertEqual(m.read32(cursor), 0)
        self.assertEqual(m.read32(queued), 0)
        m.write8(battle["g_BattlePaused"], 0)
        for end in (2, 4, 5, 5):
            self.call(damage)
            self.assertEqual(m.read32(cursor), end)
            self.assertEqual(m.read32(queued), end)
        for hit, target in enumerate(slots):
            event = battle["g_BattleEventArgs"] + hit * self.event_size
            self.assertEqual(m.read32(battle["g_BattleEventTypes"] + hit * 4), self.sequence)
            self.assertEqual(m.read16(event), target)
            self.assertEqual(m.read16(event + self.hit), hit)

    def test_yuffie_encounter(self):
        world = self.load_overlay("world")
        m = self.mem
        player = 0x801A0000
        m.write32(world["g_WorldPlayer"], player)
        m.write8(world["g_EncounterRate"], 16)
        m.write8(self.save + self.work.memory_bank_2 + 0x85, 1)  # BANK2_YUFFIE_ENCOUNTER
        self.silence(world["PlayMusicTrack"])

        def encounter(region, terrain, level, roll):
            m.write16(player + 0x4A, region << 9 | terrain)  # WorldActor.walkmesh
            m.write8(self.member + self.char.level, level)
            m.write32(world["g_WorldBattleDanger"], 0x10000)
            m.write32(world["g_WorldRandomIndex"], 0)
            m.write_bytes(world["g_WorldRandom"] + 1, bytes([0, roll, 255, 255, 255, 255, 0, 0]))
            return self.call(world["WorldSelectBattle"])

        grass, forest, jungle = 0, 1, 25
        yuffie = 0x40000000
        self.assertEqual(encounter(2, forest, 20, 0), yuffie | 268)
        self.assertEqual(m.read32(world["g_WorldRandomIndex"]), 2)
        self.assertEqual(encounter(2, forest, 21, 0), yuffie | 270)
        self.assertEqual(encounter(5, jungle, 21, 0), yuffie | 271)
        # Region 2 uses 16 chances in 256 in JP and 32 in the later releases.
        self.assertEqual(encounter(2, forest, 20, 16) & yuffie, 0 if self.version == "JP" else yuffie)
        self.assertEqual(encounter(2, forest, 20, 32) & yuffie, 0)
        # With one active member there is no side attack roll. The six remaining
        # rolls are danger, Yuffie, preemptive, back attack, pincer, normal scene.
        self.assertEqual(encounter(2, grass, 20, 0) & yuffie, 0)
        self.assertEqual(m.read32(world["g_WorldRandomIndex"]), 6)

    def test_hidden_snow_ghost(self):
        snow = self.load_overlay("snobo2")
        m = self.mem
        # Slot zero records. Slot one plays back course one.
        ghost = snow["g_SnowGhosts"] + (12 if self.version == "JP" else 16)
        m.write16(snow["g_SnowCourseChoice"], 1)
        m.write16(snow["g_SnowGhostStyle"], 2 if self.version == "JP" else 0)
        m.write_bytes(ghost, struct.pack("<hhh", 1, -1, 2))  # valid, current frame, frame count
        for active, expected in ((1, 0), (0, 0), (1, 1), (1, 1)):
            m.write16(snow["g_SnowRunActive"], active)
            self.call(snow["SnowUpdateGhost"])
            self.assertEqual(m.read16(ghost + 2), expected)


def load_tests(loader, tests, pattern):
    tests = loader.loadTestsFromTestCase(SamplerResults)
    tests.addTests(loader.loadTestsFromTestCase(SamplerCamera))
    tests.addTests(profile_suite(loader, Mechanics, RetailMechanics))
    return tests


if __name__ == "__main__":
    unittest.main()
