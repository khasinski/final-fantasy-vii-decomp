# Reading the battle and save headers

An offset beside a field counts **bytes from the start of its own record**, in hexadecimal.
The size at the end includes alignment padding. An enum annotation gives the value in C, including
gaps in the sequence. For example, the action effect of Missing Score is
`ACTION_EFFECT_POWER_FROM_AP` (0x20). Its handler in
[BattleApplyActionEffect](../src/PREVIEWS/overlays/battle/battle_turn.c) calls
`BattleSetPowerFromWeaponMateriaAp`.

## From an AI address to HP

In PREVIEWS and the releases, [BattleScriptResolveAddr](../src/PREVIEWS/overlays/battle/battle_turn.c)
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

## Maintaining the comments

Run from the root with Clang on PATH, or set `CLANG` to its executable. No disc or MIPS backend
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
