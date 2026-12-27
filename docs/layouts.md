# Reading the battle and save headers

An offset beside a field counts **bytes from the start of its own record**, in hexadecimal.
The size at the end includes alignment padding. An enum annotation gives the value in C, including
gaps in the sequence. For example, the action effect of Missing Score is
`ACTION_EFFECT_POWER_FROM_AP` (0x20). Its handler in
[BattleApplyActionEffect](../src/common/battle/battle_turn.c) calls
`BattleSetPowerFromWeaponMateriaAp`.

## From an AI address to HP

In PREVIEWS and the releases, [BattleScriptResolveAddr](../src/common/battle/battle_turn.c)
decodes script addresses in **bits**. For addresses from `SCRIPT_ADDR_UNIT` (0x4000), first select
`g_BattleState.combatant[unitSlot]`. The field `curHP` is at byte 0x2C of that
[BattleUnit](../include/PREVIEWS/battle/battle.h), so a word read at 0x4160 accesses HP
(0x4000 + 8 × 0x2C). The offset of the combatant array in `BattleState` is already accounted for.
The VM's operand stack and its access widths are in
[battle_private.h](../include/PREVIEWS/battle/battle_private.h).

[SAMPLER](../include/SAMPLER/battle/battle.h) uses a different record. Its `curHP` is a signed
word at 0x04. Each `BattleUnit` occupies 0x3C bytes, and `BattleState.units` has 11 entries.
Use the separate limits for units and animated actors in that header when reading array indices.
For save data, compare the [SAMPLER](../include/SAMPLER/game.h) and
[PREVIEWS](../include/PREVIEWS/game.h) definitions of `SavePartyMember` and `SaveWork`.

## Reading addresses shared by several names

After a retail build, run `python3 tools/scripts/check_data_names.py`. Check the **module and
release** before combining names. The same address can have several uses.

- [BATRES](../include/PREVIEWS/battle/battle.h) overlays the experience summary and saved enemy HP
  in `BatresShared`. `g_ResultsExp` starts at the same address as the union.
- [CHOCOBO](../src/retail/chocobo/gpu_buffer.c) passes the first member of its draw state to Kawai
  as the buffer index. [CONDOR](../src/retail/condor/condor.h) addresses the opcode of `g_AkaoCmd`
  separately as `g_CondorSoundCmd`.
- [Gospel](../src/retail/magic/gospel_start.c) uploads the texture before registering
  `MagicFlipPage`. Later frames select a primitive buffer in the same space.
- Both battle message lookups point to `0x800150EC` in JP. In JP International the raw pointer
  lookup is at `0x800151D0` and the lookup by ID is at `0x800151F8`. Keep the distinction at
  the [call sites](../src/common/battle/battle_turn.c).
- The Spanish [name menu](../src/PREVIEWS/overlays/namemenu/namemenu.c) has two unused kana
  paths that both resolve to the Latin table. Combining them changes the generated switch.

Zero-initialized data can also be ambiguous during discovery. For example, the
[save menu](../src/PREVIEWS/overlays/savemenu/savemenu.c) stores a four-byte `g_SaveNameLength`
between the filename and title tables. Check the addresses used by `SetNameLength` and `CopyName`
against `build/<version>/link/savemenu/module.map` before accepting a new candidate. The variable
is at `0x801E2E50` in JP International and `0x801E2D48` in PAL German.

## Maintaining the comments

Run `make check-layouts` from the root with Clang on PATH, or set `CLANG` to its executable. No disc or MIPS backend
is needed. The script asks Clang to evaluate the sizes, offsets and constants in a 32-bit
little-endian MIPS translation unit and reads the resulting integers from LLVM IR.

```sh
python3 tools/scripts/check_layouts.py
python3 tools/scripts/test_layouts.py
```

To add a flat typedef, add its name to `TYPES` in [check_layouts.py](../tools/scripts/check_layouts.py).
Keep one member per line. The tool rejects nested declarations, bit fields, multiple declarators
and conditional branches inside a selected record. It checks PREVIEWS headers with each of the
eight retail defines as well as the demo. For instance, the width of `SceneEnemy.name` changes after
the first Japanese release. This moves `SceneContainer.formationAI` from 0xA50 to 0xC80, so a single
annotation in the shared header would be misleading.

```sh
python3 tools/scripts/check_layouts.py --write
make format FILE=include/PREVIEWS/battle/battle.h
python3 tools/scripts/check_layouts.py
```

Format the headers you changed and review the diff. The check compares comments against the C
declarations. Only a build and comparison with the disc can verify the declarations themselves.
