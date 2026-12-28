# What the FF7 wiki already documents

[Engine walkthrough](engine.md) · [Battle tests](battle-rules.md) · [Disc comparisons](cross-disc.md)

This review compares the PS1 builds with indexed copies of the [Final Fantasy Inside FF7 wiki](https://wiki.ffrtt.ru/index.php/FF7)
and the *Gears* PDF on the same host. The live index requested browser verification. Indexed copies
can lag behind edits. A missing result says nothing about who discovered something first.

## Three discrepancies to reproduce

### Who rides the Chocobo?

The [Savemap](https://wiki.ffrtt.ru/index.php/FF7/Savemap) identifies byte `0x0DAA` as the jockey.
Its labels for values 1 and 2 are reversed relative to the US PS1 captures.

| Value | Wiki | US PS1 model | Input on controller 2 during loading |
|---|---|---|---|
| 0 | Cloud | 6 · Cloud | Start with zero and leave the selection unchanged |
| 1 | Tifa | 7 · Cid | All four face buttons and R1 |
| 2 | Cid | 8 · Tifa | All four face buttons and R2 |

[Race initialization](../src/retail/chocobo/init.c) makes two independent writes. R2 wins if both
shoulders are held. [Model loading](../src/retail/chocobo/models.c) adds six to the stored byte.
The [controller tests](../tools/scripts/test_hidden_inputs.py) check the writes across retail builds.
The model identities come from the [US emulator experiment](engine/hidden-inputs.md#choose-the-rider-during-loading).
A second initialization can change the byte after the model has already been selected.

The same wiki table leaves `0x0DAD` unidentified. It controls player participation. With betting
enabled, zero selects a spectator and a nonzero value selects the player. A nonzero byte at
`0x0DAC` bypasses betting and forces `0x0DAD` to `0xFF`. Run `test_race_participation_flag` to
check both the stored byte and the resulting race state.

### How much damage does Chocobuckle do?

[DamageFormula](https://wiki.ffrtt.ru/index.php/FF7/DamageFormula) gives the escape count for X9.
[Battle/Damage Calculation](https://wiki.ffrtt.ru/index.php?title=FF7%2FBattle%2FDamage_Calculation)
multiplies it by 256. In [the PS1 routine](../src/common/battle/battle_formulas.inc), the factor of
256 applies to the **high byte** when reading the counter. Bytes `02 01` represent 258 escapes.

With a level 5 caster, PREVIEWS and original JP return **1,290**. USA, JP International and all
PAL profiles return **258**. The first wiki formula describes the later builds. See
`test_escape_counter_damage` in the [linked battle tests](../tools/scripts/test_battle_rules.py).

### Does splitting an attack increase damage?

The ordinary split in [DamageFormula](https://wiki.ffrtt.ru/index.php/FF7/DamageFormula) uses
three halves. On PS1, `BattleApplySplitModifier` uses **two thirds** for multiple non-random
targets when the full-damage flag is clear. Starting from 9, `test_damage_rounding` gets 6 for
a split, 9 with the flag set and 4 under Quadra Magic in either case. These are isolated modifier
results before other adjustments. This check covers PS1 only.

## Where the measurements add detail

| Subject | Already documented | What the PS1 comparison adds |
|---|---|---|
| Field maps | [Field ID](https://wiki.ffrtt.ru/index.php/FF7/Field/Field_ID) lists the seven names from `0x030C` through `0x0312`, plus STARTMAP and the BLACKBG rooms. [Gears, p. 86](https://wiki.ffrtt.ru/gears.pdf#page=86) illustrates STARTMAP. | [Directory comparison](regions.html#map-comparison) finds 780 complete DAT/MIM/BSX sets in JP, 787 in USA and JP International, and 788 in PAL including FRCYO2. A file set need not be a playable map. |
| Encounters | [Field encounters](https://www.wiki.ffrtt.ru/index.php/FF7/Field/Encounter) describes the two tables. [World encounters](https://wiki.ffrtt.ru/index.php/FF7/WorldMap_Module/Encounters) explains the Yuffie, Chocobo, special and regular checks. | [FIELD](engine/field.md) separates the random indices for danger and formation selection. [WORLD](engine/world.md) consumes the Yuffie roll even outside a forest and first checks for a fight on eligible movement frame 17 from zero. |
| Script timing | [STTIM](https://wiki.ffrtt.ru/index.php/FF7/Field/Script/Opcodes/38_STTIM) sets the timer. [ASK](https://wiki.ffrtt.ru/index.php/FF7/Field/Script/Opcodes/48_ASK) stores the selected line. | The [demo comparison](index.html#findings) distinguishes three minutes in SAMPLER from ten in PREVIEWS and retail. [ASK](engine/field.md) writes on every pass and restores the previous movement lock. |
| Battle formations | [Battle Scenes](https://wiki.ffrtt.ru/index.php/FF7/Battle/Battle_Scenes) describes 256 scenes, four formations per scene and the Japanese 16-byte name fields. | [The demo inventory](index.html#battles) finds 974 of 1,000 populated PREVIEWS formations without references from the surveyed maps. Other callers can still use them. |
| Weapons and materia | [DamageFormula](https://wiki.ffrtt.ru/index.php/FF7/DamageFormula) already counts weapon and armor materia at 1,111 damage each for Aire Tam Storm. [Attack Special Effects](https://wiki.ffrtt.ru/index.php/FF7/Battle/Attack_Special_Effects) covers AP, kill and HP scaling. | [Battle tests](battle-rules.md) show how Missing Score caps AP per orb before summing and how Morph differs across builds. |
| Earth Harp | [Gears, p. 201](https://wiki.ffrtt.ru/gears.pdf#page=201) identifies item `0x67`. | [ITEMMENU](../src/PREVIEWS/overlays/itemmenu/itemmenu.c) contains a handler for Cait Sith and Vincent in USA and PAL. [The item mask](../tools/scripts/test_retail_findings.py) prevents normal menu use. |
| Super Nova | [Technical/Source](https://wiki.ffrtt.ru/index.php/FF7/Technical/Source) lists a PC path ending in `lasboss3.cpp`. | [PS1 Disc 3](cross-disc.md) has a separate overlay and 16 scene files. The timeline, scratchpad-dependent face order and ARIKO dedication are separate observations. |

## Other findings without a match in this review

- [Chocobo](retail-findings.html) has a 64-byte editor. Class C has 28 possible prize sets in
  the two Japanese releases and 50 in USA and PAL. The draw lists omit 70 track records.
- [Hidden controls](engine/hidden-inputs.md) include a battle error escape, a BROM inventory
  command and single-step controls. The [Disc 4 guide](perfect-guide.md) has a diagnostic
  display and a bestiary ordering error involving IDs 48 and 49.
- [Regional comparisons](regions.html#poses-comparison) identify 92 snowboard poses outside
  the Japanese command list. [Cross-disc checks](cross-disc.md) isolate six zeroed sectors in
  the US TUNNEL_6 background and two changed texture pixels in the Japanese STAGE32 file.

To reproduce the PS1 behavior, follow the [build instructions](build.md#gameplay-tests), then run
`make test-mechanics`, `make test-snova`, `make test-guide` and
`.venv/bin/python tools/scripts/test_retail_findings.py`. The English reports preserve original
in-game text and distinguish forced RAM states from actions available during ordinary play.
