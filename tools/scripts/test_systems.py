"""Run CD, card, menu and encounter code against the linked PS1 images."""

import binascii
import struct
import unittest

from check_layouts import measure
from ps1_test import LinkedGame, offsets, profile_suite


class Drive(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game()

    def setUp(self):
        super().setUp()
        s = self.sym
        self.request = s["g_CdRequest"]
        self.wait = s["s_CdTimeout"] + 4 if "s_CdTimeout" in s else s["s_CdWaitFrames"]
        self.frame = 1
        self.status = 0
        self.commands = []
        self.services[s["CdControlF"]] = lambda cmd, *_: self.commands.append(cmd) or 1
        self.services[s["CdSync"]] = lambda *_: self.status
        self.services[s["VSync"]] = lambda *_: self.frame
        self.services[s["CdPlayErrorSound"]] = lambda *_: 0

    def tick(self, expected):
        self.assertEqual(self.call(self.sym["SystemCdromReadChain"]), expected)
        self.assertEqual(self.mem.read32(self.request), expected)

    # CdOp values are also the indices in the original handler table.
    def test_seek_destinations(self):
        self.status = 2  # CdlComplete
        for start, success in ((1, 17), (3, 5), (11, 13)):
            self.mem.write32(self.request, start)
            self.tick(start + 1)
            self.tick(success)
        self.assertEqual(self.commands, [2, 2, 2])  # CdlSetloc

    def test_disk_error_resets_retry_count_on_each_seek(self):
        self.status = 5  # CdlDiskError
        retries = self.sym["s_CdSeekRetries"]
        for start in (1, 3, 11):
            self.mem.write32(self.request, start)
            for _ in range(17):
                self.tick(start + 1)
                self.assertEqual(self.mem.read32(retries), 0)
                self.tick(start)
                self.assertEqual(self.mem.read32(retries), 1)

    def test_completion_and_callback_take_separate_ticks(self):
        s, m = self.sym, self.mem
        events = []
        callback = 0x801B0000
        self.services[callback] = lambda *_: events.append(m.read32(self.request)) or 0
        offset = measure("PREVIEWS", self.version, ["__builtin_offsetof(CdRequest, callback)"], header="main/cd.h")[0]
        m.write32(self.request + offset, callback)
        m.write32(self.request, 17)
        self.tick(16)
        self.assertFalse(events)
        self.tick(0)
        self.assertEqual(events, [0])

    def test_timeout_counts_distinct_frames_including_pause(self):
        for start in (1, 3, 11, 19):
            self.mem.write32(self.request, start)
            self.tick(start + 1)
            self.mem.write32(self.wait, 3598)
            self.frame += 1
            self.tick(start + 1)
            self.tick(start + 1)
            self.assertEqual(self.mem.read32(self.wait), 3599)
            self.frame += 1
            self.tick(start)


class CardImage(LinkedGame):
    def setUp(self):
        super().setUp()
        # The PS1 sprintf entry jumps to the BIOS. Use the actual format
        # and filename pointers selected by the menu.
        def format_path(dst, pattern, filename, _):
            fmt = self.mem.read_bytes(pattern, 16).split(b"\0")[0]
            name = self.mem.read_bytes(filename, 32).split(b"\0")[0]
            path = fmt % name
            self.mem.write_bytes(dst, path + b"\0")
            return len(path)

        self.services[self.sym["sprintf"]] = format_path

    @classmethod
    def setUpClass(cls):
        cls.load_game("savemenu")


class Card(CardImage):
    def setUp(self):
        super().setUp()
        s = self.sym
        self.paths = []
        self.closed = []
        self.services[s["close"]] = lambda fd, *_: self.closed.append(fd) or 0
        self.services[s["open"]] = self.open_file

    def open_file(self, path, mode, *_):
        self.paths.append(self.mem.read_bytes(path, 32).split(b"\0")[0])
        return 7

    def transfer(self, operation, responses):
        calls = []
        replies = iter(responses)

        def transfer_bytes(fd, address, count, _):
            self.assertEqual(fd, 7)
            calls.append((address, count))
            return next(replies, count)

        self.services[self.sym[operation]] = transfer_bytes
        return calls

    def test_preview_partial_read_restarts_at_buffer_start(self):
        calls = self.transfer("read", [128])
        self.assertEqual(self.call(self.sym["LoadSaveHeader"], 0x1E), 0)
        base = self.sym["g_SaveFile"]
        self.assertEqual(calls, [(base, 640), (base, 512)])
        self.assertTrue(self.paths[0].startswith(b"bu10:"))
        self.assertTrue(self.paths[0].endswith(b"-S15"))
        self.assertEqual(self.closed, [7])

    def test_save_preview_and_restore(self):
        # Only the card device is simulated. The linked menu builds the block,
        # populates the preview cache and restores both the save and live colors.
        s, m = self.sym, self.mem
        work = offsets(self.version, "SaveWork", "partyID gil time inventory")
        header = offsets(self.version, "SaveHeader", "party_portraits gil time menu_color")
        save_size, header_size = measure("PREVIEWS", self.version, ["sizeof(SaveWork)", "sizeof(SaveHeader)"])
        save, block = s["Savemap"], s["g_SaveFile"]
        slot = 2
        preview = s["g_SaveHeaders"] + slot * header_size
        colors = bytes(range(12, 24))
        party = bytes([1, 0xFF, 2])
        m.write_bytes(save + work.partyID, party)
        m.write32(save + work.gil, 123456)
        m.write32(save + work.time, 6543)
        m.write16(save + work.inventory, (7 << 9) | 42)
        m.write_bytes(s["g_MenuColors"], colors)
        card = bytearray()

        def write_block(fd, address, count, _):
            self.assertEqual((fd, count), (7, 8192))
            card.extend(m.read_bytes(address, count))
            return count

        def read_block(fd, address, count, _):
            self.assertEqual(fd, 7)
            m.write_bytes(address, bytes(card[:count]))
            return count

        modes = iter([-1] * 10 + [6, 7])
        self.services[s["open"]] = lambda *_: next(modes)
        self.services[s["write"]] = write_block
        self.assertEqual(self.call(s["SaveGameToCard"], slot), 0)
        payload = card[512:512 + save_size]
        self.assertEqual(struct.unpack_from("<I", payload)[0], binascii.crc_hqx(payload[4:], 0xFFFF) ^ 0xFFFF)
        self.assertEqual(payload[header.party_portraits:header.party_portraits + 3], party)
        self.assertEqual(struct.unpack_from("<I", payload, header.gil)[0], 123456)
        self.assertEqual(struct.unpack_from("<I", payload, header.time)[0], 6543)
        self.assertEqual(payload[header.menu_color:header.menu_color + len(colors)], colors)
        self.assertEqual(m.read_bytes(preview, header_size), payload[:header_size])

        self.services[s["open"]] = self.open_file
        self.services[s["read"]] = read_block
        m.write_bytes(block, bytes(8192))
        m.write_bytes(preview, bytes(header_size))
        m.write_bytes(save, bytes(save_size))
        m.write_bytes(s["g_MenuColors"], bytes(len(colors)))
        self.assertEqual(self.call(s["LoadSaveHeader"], slot), 0)
        self.assertEqual(m.read_bytes(preview, header_size), payload[:header_size])
        self.assertEqual(m.read_bytes(save, save_size), bytes(save_size))
        m.write_bytes(block, bytes(8192))
        self.assertEqual(self.call(s["LoadSaveFile"], slot), 0)
        self.assertEqual(m.read_bytes(save, save_size), payload)
        self.assertEqual(m.read16(save + work.inventory), (7 << 9) | 42)
        self.assertEqual(m.read_bytes(s["g_MenuColors"], len(colors)), colors)

    def test_preview_retry_limit(self):
        reads = self.transfer("read", [-1] * 30)
        self.assertEqual(self.call(self.sym["LoadSaveHeader"], 0), 2)
        self.assertEqual(len(reads), 30)
        self.assertEqual(self.closed, [7])

    def test_full_read_keeps_retrying_past_preview_limit(self):
        reads = self.transfer("read", [-1] * 31 + [128])
        self.assertEqual(self.call(self.sym["LoadSaveFile"], 0), 0)
        self.assertEqual(len(reads), 33)
        base, length = reads[0]
        self.assertEqual(reads[-1], (base, length - 128))
        self.assertEqual(self.closed, [7])

    def test_open_failure_does_not_close(self):
        self.services[self.sym["open"]] = lambda *_: -1
        for name in ("LoadSaveFile", "LoadSaveHeader"):
            self.assertEqual(self.call(self.sym[name], 0), 1)
        self.assertFalse(self.closed)

    def test_partial_write_reuses_buffer_and_formats_play_time(self):
        s = self.sym
        modes = iter([-1] * 10 + [6, 7])
        self.services[s["open"]] = lambda *_: next(modes)
        writes = self.transfer("write", [128])
        time = offsets(self.version, "SaveWork", "time").time
        self.mem.write32(s["Savemap"] + time, 12 * 3600 + 34 * 60 + 59)
        self.assertEqual(self.call(s["SaveGameToCard"], 0), 0)
        base, length = writes[0]
        self.assertEqual(writes, [(s["g_SaveFile"], length), (base, length - 128)])
        self.assertEqual(self.closed, [6, 7])
        self.assertEqual(self.mem.read_bytes(base, 4), b"SC\x11\x01")
        self.assertIn("１２：３４".encode("shift_jis"), self.mem.read_bytes(base + 4, 64))

    def test_write_failures_by_phase(self):
        for code, sequence, closed in ((1, [-1] * 40, []), (2, [-1] * 10 + [6] + [-1] * 30, [6]),
                                       (3, [-1] * 10 + [6, 7], [6, 7])):
            with self.subTest(code=code):
                self.closed.clear()
                modes = iter(sequence)
                self.services[self.sym["open"]] = lambda *_: next(modes)
                writes = self.transfer("write", [-1] * 30)
                self.assertEqual(self.call(self.sym["SaveGameToCard"], 0), code)
                self.assertEqual(len(writes), 30 if code == 3 else 0)
                self.assertEqual(self.closed, closed)


class InternationalCard(CardImage):
    version = "JP_INT"

    def test_prefer_international_when_both_exist(self):
        s = self.sym
        paths = []

        def capture(path, *_):
            paths.append(self.mem.read_bytes(path, 32).split(b"\0")[0])
            return -1

        self.services[s["open"]] = capture
        for mask in (1, 2, 3):
            self.mem.write32(s["g_SaveFileMask"], mask << 4)
            self.call(s["LoadSaveHeader"], 0x12)
        self.assertEqual(paths, [b"bu10:BISLPS-00700FF7-S03"] + [b"bu10:BISLPS-01057FF7-S03"] * 2)


class Field(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game("field")
        cls.state = offsets(cls.version, "FieldState", "eventCmdParam battlesDisabled encounterTableId")
        cls.speed = offsets(cls.version, "FieldEntity", "moveSpeed").moveSpeed
        cls.steps, cls.preemptive = measure("PREVIEWS", cls.version, [
            "__builtin_offsetof(SaveWork, memory_bank_4) + STEP_COUNTER", "EVENT_BATTLE_PREEMPTIVE",
        ], header="field/field_private.h")

    def setUp(self):
        super().setUp()
        m, s = self.mem, self.sym
        self.table = 0x801B0000
        m.write32(s["g_FieldEncounters"], self.table)
        m.write16(s["g_PlayerModelId"], 0)
        m.write16(s["g_FieldEntity"] + self.speed, 256)
        m.write16(s["g_FieldMoviePlaying"], 0)
        m.write8(s["g_FieldState"] + self.state.battlesDisabled, 0)
        m.write8(s["g_FieldState"] + self.state.encounterTableId, 0)
        m.write8(s["g_EncounterRate"], 16)
        m.write8(s["g_PreemptiveRate"], 16)
        m.write16(s["g_EncounterDanger"], 0)
        for name in ("g_FieldStepId", "g_FieldStepOffset", "g_EncounterRandomIndex",
                     "g_EncounterTriggered", "g_EncounterCheckTimer"):
            m.write8(s[name], 0)
        self.services[s["StopFieldMapPreload"]] = lambda *_: 0
        self.bells = 0

        def bell(*_):
            self.bells += 1
            return 0

        self.services[s["SysUpdateCatsBell"]] = bell

    def step(self):
        for _ in range(8):
            self.call(self.sym["FieldBattleCheck"])

    def test_disabled_still_counts_steps_and_cats_bell(self):
        m, s = self.mem, self.sym
        counter = s["Savemap"] + self.steps
        m.write16(counter, 0xFFFF)
        m.write16(self.table, 0x101)
        m.write8(s["g_FieldState"] + self.state.battlesDisabled, 1)
        for _ in range(7):
            self.call(s["FieldBattleCheck"])
        self.assertEqual(self.bells, 0)
        self.call(s["FieldBattleCheck"])
        self.assertEqual(self.bells, 1)
        self.assertEqual(m.read16(counter), 0xFF00)
        self.assertEqual(m.read8(s["g_FieldStepId"]), 0)

    def select(self, rolls, specials=(0, 0, 0, 0)):
        m, s = self.mem, self.sym
        m.write_bytes(self.table, struct.pack("<12H", 0x101, (8 << 10) | 42, 0, 0, 0, 0, 99, *specials, 0))
        m.write_bytes(s["g_RandomTable"] + 1, bytes(rolls))
        self.step()
        self.assertEqual(m.read8(s["g_EncounterTriggered"]), 1)
        return m.read16(s["g_FieldState"] + self.state.eventCmdParam)

    def test_signed_weight_wraps_instead_of_capping_at_64(self):
        # A six-bit weight of 32 sets the sign bit of the packed s16.
        # The right shift contributes 224 to the byte threshold, so
        # even the maximum roll (63) selects the first special.
        self.assertEqual(self.select([255, 0], ((32 << 10) | 17, 0, 0, 0)), 17)

    def test_danger_threshold_is_strict_and_consumes_two_step_rolls(self):
        m, s = self.mem, self.sym
        m.write16(self.table, 0x101)
        m.write_bytes(s["g_RandomTable"] + 1, bytes([15, 1]))
        self.step()
        self.assertEqual(m.read16(s["g_EncounterDanger"]), 256)
        self.assertEqual(m.read8(s["g_FieldStepId"]), 2)
        self.assertEqual(m.read8(s["g_BattleModeFlags"]), self.preemptive)
        self.assertEqual(m.read8(s["g_EncounterTriggered"]), 0)
        self.assertEqual(m.read8(s["g_EncounterRandomIndex"]), 0)

    def test_sixth_on_reroll_leaves_previous_formation_stale(self):
        m, s = self.mem, self.sym
        m.write16(s["g_PrevEncounterId"], 42)
        self.assertEqual(self.select([0, 0, 255]), 99)
        self.assertEqual(m.read16(s["g_PrevEncounterId"]), 42)
        self.assertEqual(m.read8(s["g_EncounterRandomIndex"]), 3)

    def test_back_attack_clears_preemptive(self):
        self.assertEqual(self.select([4, 0], ((2 << 10) | 17, 0, 0, (1 << 10) | 18)), 17)
        self.assertEqual(self.mem.read8(self.sym["g_BattleModeFlags"]), 0)

    def test_mastered_halves_back_attack_but_pincer_keeps_flag(self):
        self.mem.write8(self.sym["g_PreemptiveRate"], 0x90)
        self.assertEqual(self.select([4, 0], ((2 << 10) | 17, 0, 0, (2 << 10) | 18)), 18)
        self.assertEqual(self.mem.read8(self.sym["g_BattleModeFlags"]), self.preemptive)


class Shop(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game("shopmenu")
        cls.save = offsets(cls.version, "SaveWork", "inventory gil party phs_visibility_mask materia")
        cls.gear = offsets(cls.version, "SavePartyMember", "weapon armor accessory")
        cls.weapon, cls.accessory = measure("PREVIEWS", cls.version, [
            "INV_TYPE_WEAPON_START", "INV_TYPE_ACCESSORY_START",
        ], header="item.h")

    def setUp(self):
        super().setUp()
        m, s = self.mem, self.sym
        self.prices = s["g_ShopPriceTable"]
        m.write32(s["g_ShopPrices"], self.prices)
        self.inventory = s["Savemap"] + self.save.inventory
        self.gil = s["Savemap"] + self.save.gil
        self.item = s["g_Shops"] + 8  # first ShopEntry.id
        m.write32(s["g_ShopId"], 0)
        m.write16(s["g_Shops"] + 4, 0)  # SHOP_ENTRY_ITEM
        m.write32(self.item, 1)
        m.write_bytes(self.inventory, b"\xff\xff" * 320)
        m.write16(s["Savemap"] + self.save.phs_visibility_mask, 1)
        m.write32(s["g_ShopFadeState"], 1)
        m.write32(s["g_ShopPanelSlide"], 0)
        m.write32(self.prices + 4, 11)
        m.write32(self.gil, 1000)
        # Drive the whole update, including inventory changes, without a GPU,
        # the kernel text resource, cursor polling or AKAO.
        for name, address in s.items():
            if name.startswith(("SysMenuDraw", "ShopDraw")) or name in (
                "SysKernGetString", "SysGetSingleStringWidth", "SysMenuDebugMark",
                "SysMenuSetDrawenv", "SysMenuSetDrawMode", "SysMenuSetWindowRect",
                "SysMenuHandleButtons", "PlaySfx",
            ):
                self.services[address] = lambda *_: 0

    def test_materia_sale_ap_mastered_and_one_gil(self):
        m, s = self.mem, self.sym
        price = self.prices + 4 * (0x180 + 2)
        m.write32(price, 100)
        sell = s["ShopGetMateriaSellPrice"]
        self.assertEqual(self.call(sell, 0xFFFFFFFF), 0)
        self.assertEqual(self.call(sell, (777 << 8) | 2), 777)
        self.assertEqual(self.call(sell, 0xFFFFFF02), 7000)
        self.assertEqual(self.call(s["ShopGetMateriaMasterPrice"], 2), 7000)
        m.write32(price, 1)
        self.assertEqual(self.call(sell, 0xFFFFFF02), 1)
        self.assertEqual(self.call(sell, (777 << 8) | 2), 1)

    def test_selling_materia_clears_slot_and_credits_ap_once(self):
        m, s = self.mem, self.sym
        for name in ("SysGetMateriaName", "SysMenuGetMateriaColor", "SysParseMateriaEquip"):
            self.services[s[name]] = lambda *_: 0
        slot = s["Savemap"] + self.save.materia
        m.write32(s["g_ShopState"], 3)
        m.write32(slot, (777 << 8) | 2)
        m.write32(self.prices + 4 * (0x180 + 2), 100)
        self.update(pressed=0x20)
        self.assertEqual(m.read32(slot), 0xFFFFFFFF)
        self.assertEqual(m.read32(self.gil), 1777)
        self.update(pressed=0x20)
        self.assertEqual(m.read32(self.gil), 1777)

    def test_equipped_weapon_counts_towards_stack_limit(self):
        m, s = self.mem, self.sym
        m.write32(self.item, self.weapon + 3)
        m.write16(self.inventory, (97 << 9) | (self.weapon + 3))
        m.write8(s["Savemap"] + self.save.party + self.gear.weapon, 3)
        self.assertEqual(self.call(s["ShopGetBuyLimit"]), 1)
        m.write16(s["Savemap"] + self.save.phs_visibility_mask, 0)
        self.assertEqual(self.call(s["ShopGetBuyLimit"]), 2)

    def test_accessory_counter_uses_armor_in_early_versions(self):
        party = self.sym["Savemap"] + self.save.party
        self.mem.write8(party + self.gear.armor, 4)
        self.mem.write8(party + self.gear.accessory, 7)
        counter = self.sym["ShopCountEquippedItem"]
        self.assertEqual(self.call(counter, self.accessory + 7), int(self.version.startswith("PAL")))
        self.assertEqual(self.call(counter, self.accessory + 4), int(not self.version.startswith("PAL")))

    def update(self, repeat=0, pressed=0):
        m, s = self.mem, self.sym
        m.write16(s["g_Pad0KeysRepeat"], repeat)
        m.write16(s["g_Pad0KeysPressed"], pressed)
        self.call(s["ShopUpdate"], 0)
        return m.read32(s["g_ShopQuantity"])

    def test_buy_ten_stops_short_but_single_step_reaches_limit(self):
        m, s = self.mem, self.sym
        m.write32(s["g_ShopState"], 4)
        m.write16(self.inventory, (88 << 9) | 1)
        m.write32(s["g_ShopQuantity"], 1)
        self.assertEqual(self.update(0x1000), 1)  # up
        m.write32(s["g_ShopQuantity"], 10)
        m.write32(self.gil, 120)
        self.assertEqual(self.update(0x2000), 10)  # right, one gil short
        m.write32(self.gil, 121)
        self.assertEqual(self.update(0x2000), 11)
        self.update(pressed=0x20)
        self.assertEqual(m.read32(self.gil), 0)
        self.assertEqual(m.read16(self.inventory), (99 << 9) | 1)
        self.assertEqual(m.read32(s["g_ShopState"]), 1)

    def test_sale_rounds_down_before_multiplying(self):
        m, s = self.mem, self.sym
        m.write32(s["g_ShopState"], 5)
        m.write16(self.inventory, (13 << 9) | 1)
        m.write32(s["g_ShopQuantity"], 3)
        self.assertEqual(self.update(0x1000), 3)
        self.assertEqual(self.update(0x4000), 1)  # down
        m.write32(s["g_ShopQuantity"], 3)
        self.update(pressed=0x20)
        self.assertEqual(m.read32(self.gil), 1015)
        self.assertEqual(m.read16(self.inventory), (10 << 9) | 1)
        self.assertEqual(m.read32(s["g_ShopState"]), 2)


class World(LinkedGame):
    @classmethod
    def setUpClass(cls):
        cls.load_game("world")

    def test_lure_away_and_mastered_preemptive(self):
        s = self.sym
        for rate, effective in ((0, 0), (8, 8), (16, 16), (17, 34), (32, 64)):
            self.mem.write8(s["g_EncounterRate"], rate)
            self.assertEqual(self.call(s["WorldGetEncounterRate"]), effective)
            for mastered in (0, 1):
                self.mem.write8(s["g_PreemptiveRate"], rate | (mastered << 7))
                self.assertEqual(self.call(s["WorldGetPreemptiveRate"]), effective)
                self.assertEqual(self.call(s["WorldHasLessBackAttacks"]), mastered)

    def test_encounter_clock_counts_only_horizontal_movement(self):
        m, s = self.mem, self.sym
        disabled = offsets(self.version, "FieldState", "battlesDisabled").battlesDisabled
        m.write8(s["g_FieldState"] + disabled, 0)
        m.write32(s["g_WorldEncountersOn"], 1)
        m.write32(s["g_WorldBattleSteps"], 0)
        for name in ("WorldGetMapId", "WorldTrackIsMoving", "WorldGetPcEntityWalkmeshKind"):
            self.services[s[name]] = lambda *_: 0
        for name in ("WorldIsInputOn", "WorldIsPcEntityModelInMask"):
            self.services[s[name]] = lambda *_: 1

        def position(address, *_):
            m.write_bytes(address, struct.pack("<iii", dx, 1, 0))
            return 0

        def previous(address, *_):
            m.write_bytes(address, bytes(12))
            return 0

        events = []
        self.services[s["WorldGetPosFromPcEntity"]] = position
        self.services[s["WorldGetPos2FromPcEntity"]] = previous
        self.services[s["SysUpdateCatsBell"]] = lambda *_: events.append(("bell", frame)) or 0
        self.services[s["WorldSelectBattle"]] = lambda *_: events.append(("check", frame)) or -1
        for frame in range(18):
            dx = int(frame != 0)
            self.call(s["WorldUpdateEncounter"])
        self.assertEqual(events, [("bell", 9), ("bell", 17), ("check", 17)])
        self.assertEqual(m.read32(s["g_WorldBattleSteps"]), 0)

    def test_entry_clears_danger_delay_only_changes_steps(self):
        m, s = self.mem, self.sym
        m.write32(s["g_WorldBattleDanger"], 1000)
        self.call(s["WorldEncounterDelay"])
        self.assertEqual(m.read32(s["g_WorldBattleSteps"]), (-30) & 0xFFFFFFFF)
        self.assertEqual(m.read32(s["g_WorldBattleDanger"]), 1000)
        self.call(s["WorldEncounterInit"])
        self.assertEqual(m.read32(s["g_WorldBattleSteps"]), (-140) & 0xFFFFFFFF)
        self.assertEqual(m.read32(s["g_WorldBattleDanger"]), 0)


def load_tests(loader, tests, pattern):
    suite = loader.loadTestsFromTestCase(InternationalCard)
    for case in (Drive, Card, Field, Shop):
        suite.addTests(profile_suite(loader, case))
    suite.addTests(profile_suite(loader, retail=World))
    return suite


if __name__ == "__main__":
    unittest.main()
