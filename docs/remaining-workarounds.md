# Remaining Decompilation Workarounds

Every workaround in `src/` and `include/` is tracked by `tools/scripts/check_debt.py` (run as part of
`tools/scripts/test_retail.py`). Each occurrence must either carry an explanatory comment next to the code or match an
exact per-file count in `configs/debt_allowlist.json`; any new unexplained workaround fails the test suite. With
`--report` it prints the totals below.

Rewrites are kept only when the resulting C is **cleaner and more readable** (and compiles byte-for-byte identically
across targets), never merely to shrink a counter.

| Kind | Before | After | Tried | Why |
|---|---:|---:|---:|---|
| Placeholder names, `placeholder_name` (`unk_*`, `var_*`, `temp_*`, `argN`, `D_8*`, `func_8*`) | 5 | 0 | 5 | Renamed all 5 `SaveWork` padding fields (`unk_b5c`..`unk_10f0`) in `include/PREVIEWS/game.h` to `pad_*`. |
| Constant conditions, `const_if` (`if (0)` / `if (1)`) | 0 | 0 | 0 | None present. |
| Dead divisions, `dead_div` | 0 | 0 | 0 | None present. |
| Empty `if` / `for` statements, `empty_stmt` | 9 | 6 | 9 | Eliminated 3 in `antlion_start.c` (`if (frame < X) {} else { ... }` -> `if (frame >= X) { ... }`, reducing nesting by 3 levels with no `-=` in condition). Kept 6: 3 in `SAMPLER/brom.c` and 1 in `libgpu/sys.c` (inverting matched bytes but increased nesting in flat dispatch/threshold chains), 1 original empty loop in `condor/choose_unit.c`, and 1 fake check in `libspu/s_m_int.c` (removing or rewriting to a `for` condition both differed on `USA`). |
| Empty phases of timelines (`if (...frame...) { // wait }`) | 89 | 89 | — | Not debt: flat MAGIC/demo effect timelines (`if (frame < A) {} else if ((frame -= A) < B) ...`) represent intentional wait phases. Kept flat with inline wait/phase comments (86 in unlocked files + 3 in `vahamut2_start.c`); `check_debt.py` excludes commented `frame` wait phases. |
| Byte-pointer arithmetic casts, `byte_cast` (`(u8*)ptr +/- ...`) | 64 | 13 | 64 | Tighter types and one named view per file in place of a cast at every use: `u8*` parameters (`FieldModelBsxTdbModify`, `BattleGetModelBoneNumAndInitBones` and its twin for weapons), unions (`BattleUnpackedFile`, `KnightSkeletonInit`, `WorldTextures`, `FieldFaceTextureHeader`), `FIELD_SCRIPT_BYTES`, `FieldEntityName`, and word arithmetic in `SysLoadUncompressImg`. The order of the additions counts: `data + (offset - 4)` and `(base + offset) + index * size` give the original code, the other groupings do not. All 13 left are listed below. |
| `do { ... } while (0)` outside macros, `do_while_0` | 10 | 10 | 10 | All 10 sites (including `c_004.c`) were tested across 2–3 attempts each (strip wrapper, bare `{}` block, statement/loop reordering); every attempt differed on at least one build target (`battle_anim_read.c` matched `PREVIEWS`/`USA`/`JP`/`PAL` but differed on `SAMPLER` `cc1 2.6.3`, `submar/main.c` matched `USA` but differed on `JP`, others differed on `USA` or `SAMPLER`). |
| Jumps, `goto` | 26 | 24 | 11 | Tested all 11 untried/uncommented unlocked sites (`eqipmenu.c` with duplicated calls, `if/else`, and flag; `libc2/sprintf.c` `literal`/`hex`/`done`/`decimal` with inline tail, ternary, early return, and unified case) — all differed in branch layout or jump table. The other 13 unlocked + 2 locked sites already have documented negative attempts (multi-level loop exits, shared switch tails, `snobo/draw.c` loop-depth register weighting, `snobo/script.c`). Also without success: an inline search function in `PartyCompare` and three more loops for `nextMateria` in `menu.c`. The two of `battle_damage.c` in `SAMPLER` went: each of the two formulas for magic has its own copy of the end, which the compiler joins. |
| Inline `__asm__` outside GTE/SDK headers, `asm` | 53 | 8 | 37 | `field_kawai_char_model.c` went from 37 to 7. Its four spellings of `gte_LoadPackedColor` became the one of `gte.h`: the registers differed because the loops over the corners need a counter `j` of their own, and the G3 loop of `KawaiGradientColor` names `red`, `green` and `blue`. The GTE commands are SDK macros (`gte_gpl0_b`, `gte_intpl`, `gte_ldtr`, `gte_ldsvrtrow0`, added next to their siblings in `inline_c.h`), and the vertices of the gradient are loaded in C. The 7 left: `gte_FetchVertex` and `gte_LoadFetchedVertex` (values stay in $12 and $14 between two statements), `FETCH_COLOR`, `gte_stRGB2` (needs $7 in its clobber list), `gte_LoadTwoVertices` (a mask that `cc1` drops), `gte_ldsvrtrow2` (the twin of `gte_ldsvrtrow0` of the SDK, with a load that nothing uses), `gte_ldIR3x` (three `gte_mtc2` match in all loops but G3). Of 12 sites in `submar/floor.c`, ten use shared GTE macros and the [wall loop](submar-exceptions.md#how-subdrawcolumns-returns-the-next-polygon) now returns the next polygon in C. Only `gte_ctc2_r` remains. The shared `gte_ctc2` uses `$zero` for constant zero and changes four lines. |
| Register pins, `pin` (`register ... __asm__("$n")`) | 17 | 17 | 17 | 6 in `field_kawai_char_model.c` (4 hold the registers that `gte_LoadTwoVertices` names, and they are variables: macros that load the first two vertices themselves were tried in 60 forms, and only loads of the compiler fall into the right place before the loop; for the 2 of `output` about 400 spellings of the two loops were tried, the nearest differs in 136 lines) and 11 in `submar/{aim.h,player.c,sea_split.c}` (each variable passes over registers that its function never uses, so none can go, see `docs/submar-exceptions.md`); required for `cc1` register allocation. |
| `(volatile T*)&` casts, `volatile_cast` | 24 | 21 | 5 | 19 in Sony `libgpu/sys.c` (`info` struct loads; clean-room rewrite dropped 2), 1 in `libspu/s_m_m.c` (`SpuMalloc`, linked by the Guide, reads the address again), (`StFreeRing` in `libcd/c_007.c` writes through `RingId`, which is volatile only for the library of the game; `c_011.c` eliminated by typing `reg` as `volatile u_long*`), and 1 in `kernel.c` (interrupt-updated pad wait loop). |
| Unused struct fields (`unused_field`) | 66 | 58 | — | Fixed binary-layout struct/union fields (`50` in `.h` headers, `8` in `.c` files: `pad_driver.c` of the Guide, `battle_turn.c`, `field_kawai_char_model.c`, `beata_sparks.c`, `firaga2.c`, `world_tables.c`, 2 in `libspu/spu.c`); not stack-frame locals. The 2 of `garyu_tornado.c` are now padding (`pad08`) of the types that it shares with `tupon_tube.c` (`whirlwind.h`). The hole of a local structure in `materia.c` was the space between two arrays, and `g_BattleMenuTables` of both demos is an array of 32 lists. |
| Unused local variables (`unused_local`) | 224 | 223 | 224 | Checked stack reservations against the compiled code, including the five new ones in the Perfect Guide data and item menus. The groups below cover the remaining locals. |

## Remaining Unused Local Variables (223)

Taking out any one of them changes the code in at least one version, or no longer compiles (`unusedArg` in `jet_object.c`).
What the empty space was is known in seven functions. 75 effects keep a rotation, a matrix and a scale on the stack, in
this order; the five drawing functions of effects with 56 empty bytes all call `BattleSetBillboardMatrix`, which has
taken over that work. `quasar.c` and `kakusan.c` have an empty place where `atomic.c` keeps the scale that is a global
in them. `matra_missile.c` and `reazer_bolt.c` have one behind each of their three vectors; arrays of two give the same
code there, but nothing else speaks for them. The 48 empty bytes of seven updating functions fit what
most of the 41 others with 48 bytes in use keep there: a vector, a rotation and a matrix. Nothing else shows it, so they
stay as they are. For the others only the size is certain, the types are a guess.

Not all empty stack is a variable. `cc1` 2.6.3 and 2.7.2 leave 8 bytes behind the declared variables for every loop
`for (i = 0; i < n; i++)` whose end is not a constant, also in the forms `while (i < n)`, `i < a * b` and `i < n && ...`.
A loop with a constant end, with `!=` or `<=`, and a bare `do { } while (i < n)` leave nothing. So an unused variable at
the end of the frame next to a loop written out by hand points to a wrong loop: `RawImageConvert` of `SAMPLER` needed
`unused[2]`, a copy of the size and a `do` loop until it became `for (i = 0; i < w * h; i++)`.

`cc1` 2.6.3 and 2.7.2 also leave 8 bytes that no variable explains, always behind the declared arrays and structures:
454 of 3748 functions have them without any `unused`. One source is a pointer that the function sets more than once,
each time to read or write a single field; the compiler folds it into the access and keeps its place on the stack.
Others are an `s16` that is set twice and `x += (k - x) >> n`. This explained eight variables of MAGIC:
`MagicBeginAnimation` of six files, `MagicBeginDoll` (`confu_start.c`) and `MagicUpdatePair` (`ball_hit.c`). In
`graviga1.c` only the same pointer set again to the same value fits, and in `dive.c` several such pointers, so both keep
their variable.

A product in a variable of its own before a division by a constant power of two leaves room too: `time = frame *
0x1000;` and then `time / FLASH_FRAMES`. We had `>> 1` there. This explained `MagicDrawFlash` (`deadsef_lights.c`),
`MagicDrawDisc` (`gospel_discs.c`) and `MagicUpdateFlame` (`kujata_spawn_flames.c`).

A number of two bytes of which only the low one counts leaves 16 bytes: the compiler drops the load of the high byte
again. `SysMenuShow` needed `unused[4]` until it read the visible menus as the main menu does,
`i = ...LO; i |= ...HI << 8;`, although it only tests a bit of the low byte.

An empty place in front of an array or a structure in use cannot come from the compiler, it is a declared variable.
That holds for `HighwayCameraUpdate`, `JetObjectsUpdate`, `CondorSpawnInitialAllies` and, among the menus,
`FORMMENU_Update`, `STATMENU_Main`, `DrawElementPage`, `SysMenuDrawNewLimit` and `EQIPMENU_Update`.
`CondorSetNavBounds` has 80 empty bytes before and 40 behind the two vectors that it clears: the size of the two
matrices and the vector in front, and behind them that of `center` and a matrix, as around the same two vectors in
`CondorDrawRing`. So it probably kept the declarations of a drawing function.

Grouped by size, stack neighborhood, and module (hypotheses about original source origin are marked as such):

- **A. MAGIC draw/update boilerplate (132; `SVECTOR`/`VECTOR`/`MATRIX` and `SVECTOR[2..7]`/`MATRIX[2]`):** adjacent to live transform locals in `MagicDraw*`/`MagicUpdate*`. Several sites directly show leftover declarations from copy-paste or in-place refactors (e.g. `atomic.c` extra `VECTOR`/`MATRIX`, `gospel_shafts.c` zero-initialized `SVECTOR unused = {0, 0, 0, 0}`, `geometry.c` extra `VECTOR`).
- **B. Menu locals (27; `s32[2]`/`RECT` 8 B, `s32[4]` 16 B, `struct DIRENTRY`):** recurring 8 B reservations in `*_Init`/`*_Update` and 16 B in `*_Main`/`Draw*Row` (likely unused `RECT`/`MenuRect` template declarations; one of `eqipmenu.c` only under `MENU_LOCALIZED`); `LoadSaveHeader` and `LoadSaveFile` in `savemenu.c` reserve `struct DIRENTRY` before `char path[32]` (likely copied from `GetSaveFileMask`).
- **C. 256-byte buffers (`u8[0x100]`, 6):** in `PREVIEWS` `field_loop.c` (absent in the releases after the first), `batini.c`, `ending.c` (2), `magic_choco0`, and `magic/script.c` — likely leftover debug `sprintf`/log buffers stripped by `#ifdef`.
- **D. Cross-version / cross-module pairs (6):** `BattleSetViewMatrix` of `SAMPLER` (`battle_view.c`, `s32[4]`) and `EndingSetViewMatrix` (`ending/objects.inc`, `VECTOR`) share the same 16 B reservation, absent in `BattleSetViewMatrix` of `PREVIEWS`; `BattleStoreUnitClut` (`battle_model.c`, `s32[2]` next to `TIM_IMAGE`) has one in `SAMPLER`, not in `PREVIEWS`; `FieldLoadMimToVram` reserves `u8[40]` after `RECT rect` in both `PREVIEWS` (`field_loop.c`) and `SAMPLER` (`field_camera.c`, with another `u8[8]`).
- **E. Minigames (22; `highway`, `condor`, `jet`, `chocobo`, `snobo`/`snobo2`):** `highway` 6 × `VECTOR` + `s32[10]`/`s32[32]` + written `unusedRot` (`highway_track.c`); `CondorSetNavBounds` in `condor/stage_load.c` (same setup shape as `CondorDrawRing`); `jet_object.c` (`unusedArg = 0` passed to drawing helpers); `chocobo/load.c` (`s32 unused` visible under `-O0`).
- **F. Other `battle`/`field`/`main`/`ending` (11):** isolated stack reservations (`kernel.c`, `battle_flash.c`, `battle_commands.inc`, `battle_formulas.inc`, `field_debug.c`, `field_kawai_char_model.c` (2), `ending.c`, `SAMPLER` helpers) whose neighboring structs/SDK types already have complete standard layouts.
- **G. Perfect Guide (19):** removing the two 152-byte reservations in the preview loaders
  moves the saved registers. The order menu frame drops from 176 to 40 bytes, the sort, hero and
  sublist menus from 48 to 32 bytes. The area hit test loses its 8-byte frame. The types of the
  original locals are unknown. Removing the unused matrix in `GuideSetView` reduces its frame from 192 to 160 bytes.
  The hero and summon detail formatters reserve another 184 bytes each.
  Removing the eight-byte slot in `GuideClearCaption` shrinks its stack frame from 88 bytes to 80.
  Three functions of the picture gallery (`gallery.c`) have 64 empty bytes: their frames are 168, 104 and 88 bytes.
  Removing the sprite slot in `GuideUpdateDataList` reduces its frame from 168 to 32 bytes.
  Removing the 16-byte slots in `GuideUpdateMateria`, `GuideUpdateItems` and `GuideUpdateWeapons` reduces each
  frame from 64 to 48 bytes. In `GuideUpdateWeaponHero` the frame drops from 48 to 32 bytes.

## Guide Voice Volume

In `libsnd/vm_vol.c`, both arms of the voice index test assign the same low byte of the channel pan.
PsyQ 4.0 removes the test. Replacing it with a single assignment changes register allocation in 36
instructions of `_SsVmSetVol` without changing the function size. The condition is a compiler workaround,
not evidence of special handling for voice zero.

## Guide Tuning by RPN

In `libsnd/cc_6.c`, RPN 1 and 2 write back the original `shift` and `center` bytes. The executable
computes `value * 6400` and spills it to the stack. The source expressions that contributed to this
code are unknown. The reconstruction uses multiples of 256 to reproduce the register allocation
without changing either byte. Several different multipliers produce exactly the same code.
RPN 0 does change both pitch bend limits to the low seven bits of the value.

## Unused Fields Checked Against the Discs

The 57 fields left were compared with the data of all ten discs. Those of tables hold the same value in every record, or
values that nothing explains: the numbers at the prizes of the chocobo races look like chances, but don't add up and the
code draws with equal ones. The rest exist only in memory. `middleSegment` (JET, HIGHWAY) and `attackEffectID` of the
items of `SAMPLER` got their names this way, although no code reads them.

## Remaining Byte-Pointer Casts (13)

- **Offsets in binary files, as data that no C type can describe (10):**
  - `PREVIEWS/main/akao.c` (2): a track of a sequence, and the drum keys of its copy, `AKAO_MUSIC_SIZE` bytes on.
  - `common/battle/battle_turn.c` (1): the script behind a table of offsets.
  - `common/field/field_model.c` (6): the parts of a `.BSX` file.
  - `retail/chocobo/chocobo_retail.h` (1): `g_MenuPolyBuffers` as room for music.
- **Needed for the original code (3):**
  - `retail/magic/snova_timeline.c` (1): a part of the stage file. A `u8*` local for the file differs on all three discs.
  - `retail/snobo/tmd.c` (1): `&ctx->tmdData->objs[ctx->objIdx]` differs on `USA`.
  - `retail/statmenu/element_page.inc` (1): `g_StatStatusNames` is an array in most versions, a struct in `PAL_ES`.
