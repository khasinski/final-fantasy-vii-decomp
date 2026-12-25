# Remaining Decompilation Workarounds

Every workaround in `src/` and `include/` is tracked by `tools/scripts/check_debt.py` (run as part of
`tools/scripts/test_retail.py`). Each occurrence must either carry an explanatory comment next to the code or match an
exact per-file count in `configs/debt_allowlist.json`; any new unexplained workaround fails the test suite.

Rewrites are kept only when the resulting C is **cleaner and more readable** (and compiles byte-for-byte identically
across targets), never merely to shrink a counter.

| Kind | Before | After | Tried | Why |
|---|---:|---:|---:|---|
| Placeholder names (`unk_*`, `var_*`, `temp_*`, `argN`, `D_8*`, `func_8*`) | 5 | 0 | 5 | Renamed all 5 `SaveWork` padding fields (`unk_b5c`..`unk_10f0`) in `include/PREVIEWS/game.h` to `pad_*`. |
| Constant conditions (`if (0)` / `if (1)`) | 0 | 0 | 0 | None present. |
| Dead divisions | 0 | 0 | 0 | None present. |
| Empty `if` / `for` statements | 9 | 6 | 9 | Eliminated 3 in `antlion_start.c` (`if (frame < X) {} else { ... }` -> `if (frame >= X) { ... }`, reducing nesting by 3 levels with no `-=` in condition). Kept 6: 3 in `SAMPLER/brom.c` and 1 in `libgpu/sys.c` (inverting matched bytes but increased nesting in flat dispatch/threshold chains), 1 original empty loop in `condor/choose_unit.c`, and 1 fake check in `libspu/s_m_int.c` (removing or rewriting to a `for` condition both differed on `USA`). |
| Empty phases of timelines (`if (...frame...) { // wait }`) | 89 | 89 | — | Not debt: flat MAGIC/demo effect timelines (`if (frame < A) {} else if ((frame -= A) < B) ...`) represent intentional wait phases. Kept flat with inline wait/phase comments (86 in unlocked files + 3 in `vahamut2_start.c`); `check_debt.py` excludes commented `frame` wait phases. |
| Byte-pointer arithmetic casts (`(u8*)ptr +/- ...`) | 64 | 48 | 64 | Eliminated 16 (10 in initial pass + 6 via tighter types: `FieldModelBsxTdbModify(u8* data)` ×4, `GET_ENTITY_NAME` via `FieldEntityName` ×2). All 48 remaining were audited individually (see breakdown below): 46 are genuine variable-length binary format/archive offsets and 2 are verified-needed compiler/variant quirks. |
| `do { ... } while (0)` outside macros | 10 | 10 | 10 | All 10 sites (including `c_004.c`) were tested across 2–3 attempts each (strip wrapper, bare `{}` block, statement/loop reordering); every attempt differed on at least one build target (`battle_anim_read.c` matched `PREVIEWS`/`USA`/`JP`/`PAL` but differed on `SAMPLER` `cc1 2.6.3`, `submar/main.c` matched `USA` but differed on `JP`, others differed on `USA` or `SAMPLER`). |
| `goto` | 26 | 26 | 11 | Tested all 11 untried/uncommented unlocked sites (`eqipmenu.c:1649` with duplicated calls, `if/else`, and flag; `libc2/sprintf.c` `literal`/`hex`/`done`/`decimal` with inline tail, ternary, early return, and unified case) — all differed in branch layout or jump table. The other 13 unlocked + 2 locked sites already have documented negative attempts (multi-level loop exits, shared switch tails, `snobo/draw.c` loop-depth register weighting, `snobo/script.c`). |
| Inline `__asm__` outside GTE/SDK headers | 53 | 9 | 37 | `field_kawai_char_model.c` went from 37 to 7. Its four spellings of `gte_LoadPackedColor` became the one of `gte.h`: the registers differed because the loops over the corners need a counter `j` of their own, and the G3 loop of `KawaiGradientColor` names `red`, `green` and `blue`. The GTE commands are SDK macros (`gte_gpl0_b`, `gte_intpl`, `gte_ldtr`, `gte_ldsvrtrow0`, added next to their siblings in `inline_c.h`), and the vertices of the gradient are loaded in C. The 7 left: `gte_FetchVertex` and `gte_LoadFetchedVertex` (values stay in $12 and $14 between two statements), `FETCH_COLOR`, `gte_stRGB2` (needs $7 in its clobber list), `gte_LoadTwoVertices` (a mask that `cc1` drops), a load whose result is not used, `gte_ldIR3x` (three `gte_mtc2` match in all loops but G3). `submar/floor.c` went from 12 to 2: ten macros of its own were loads and stores of a GTE register at an offset, which are now `gte_lwc2` and `gte_swc2` of `gte_ext.h`. The 2 left: `gte_ctc2_r` (with `gte_ctc2`, which takes a constant 0 from `$zero`, 4 lines differ) and the move of the result (`docs/submar-exceptions.md`). |
| Register pins (`register ... __asm__("$n")`) | 17 | 17 | 17 | 6 in `field_kawai_char_model.c` (4 hold the registers that `gte_LoadTwoVertices` names; for the 2 of `output` about 400 spellings of the two loops were tried, the nearest differs in 136 lines) and 11 in `submar/{aim.h,player.c,sea_split.c}` (each variable passes over registers that its function never uses, so none can go, see `docs/submar-exceptions.md`); required for `cc1` register allocation. |
| `(volatile T*)&` casts | 24 | 21 | 5 | 19 in Sony `libgpu/sys.c` (`info` struct loads; clean-room rewrite dropped 2), 1 in `libcd/c_007.c` (`StFreeRing`; `c_011.c` eliminated by typing `reg` as `volatile u_long*`), and 1 in `kernel.c` (interrupt-updated pad wait loop). |
| Unused struct fields (`unused_field`) | 66 | 64 | — | Fixed binary-layout struct/union fields (`55` in `.h` headers, `9` in `.c` files: `materia.c`, `battle_turn.c`, `field_kawai_char_model.c`, `beata_sparks.c`, `firaga2.c`, `libcd/c_011.c`, `libetc/intr_dma.c`, `world_messages.c`, `world_tables.c`); not stack-frame locals. The 2 of `garyu_tornado.c` are now padding (`pad08`) of the types that it shares with `tupon_tube.c` (`whirlwind.h`). |
| Unused local variables (`unused_local`) | 219 | 214 | 219 | Tested all `.c`/`.inc` locals across `USA`/`JP`/`PAL`/`PREVIEWS`/`SAMPLER`: removed 5 unneeded locals in `SAMPLER` (`debug.c` ×2, `field_bg.c`, `field_debug.c`, `field_model.c`). Remaining 214 are verified-needed stack-frame reservations (see grouped breakdown below). |

## Remaining Unused Local Variables (214)

Grouped by size, stack neighborhood, and module (hypotheses about original source origin are marked as such):

- **A. MAGIC draw/update boilerplate (~129; `SVECTOR`/`VECTOR`/`MATRIX` and `SVECTOR[2..7]`/`MATRIX[2]`):** adjacent to live transform locals in `MagicDraw*`/`MagicUpdate*`. Several sites directly show leftover declarations from copy-paste or in-place refactors (e.g. `atomic.c:52` extra `VECTOR`/`MATRIX`, `gospel_shafts.c:24` zero-initialized `SVECTOR unused = {0,0,0,0}`, `geometry.c:12` extra `VECTOR`).
- **B. Menu overlay locals (~30; `s32[2]`/`RECT` 8 B, `s32[4]` 16 B, `struct DIRENTRY`):** recurring 8 B reservations in `*_Init`/`*_Update` and 16 B in `*_Main`/`Draw*Row` (likely unused `RECT`/`MenuRect` template declarations; `eqipmenu.c:1572` only under `MENU_LOCALIZED`); `savemenu.c:758,808` reserve `struct DIRENTRY` before `char path[32]` (likely copied from `ScanMemCard`).
- **C. 256-byte buffers (`u8[0x100]`, 6):** in `field_loop.c:38` (absent in post-`PREVIEWS` releases), `batini.c:1083`, `ending.c:263,368`, `magic_choco0`, and `magic/script.c:125` — likely leftover debug `sprintf`/log buffers stripped by `#ifdef`.
- **D. Cross-version / cross-module pairs (6):** `SAMPLER/battle_view.c:152` (`BattleSetViewMatrix`, `s32[4]`) and `ending/objects.inc:22` (`EndingSetViewMatrix`, `VECTOR`) share the same 16 B reservation absent in `PREVIEWS/battle_view.c:21`; `SAMPLER/battle_model.c:28` (`BattleStoreUnitClut`, `s32[2]` next to `TIM_IMAGE`) is absent in `PREVIEWS/battle_model.c:36`; `FieldLoadMimToVram` reserves `u8[40]` after `RECT rect` in both `PREVIEWS/field_loop.c:219` and `SAMPLER/field_camera.c:127`.
- **E. Minigames (~22; `highway`, `condor`, `jet`, `chocobo`, `snobo`/`snobo2`):** `highway` 6 × `VECTOR` + `s32[10]`/`s32[32]` + written `unusedRot` (`highway_track.c:476`); `condor/stage_load.c:81-85` `CondorSetNavBounds` (same setup shape as `CondorDrawUnits`); `jet_object.c:335` (`unusedArg = 0` passed to drawing helpers); `chocobo/load.c:86` (`s32 unused` visible under `-O0`).
- **F. Other `battle`/`field`/`main`/`brom`/`ending` (~21):** isolated stack reservations (`kernel.c:571`, `battle_flash.c:268`, `battle_turn.c:2857,5306`, `field_debug.c`, `field_kawai_char_model.c:1149,2718`, `ending.c:684`, `SAMPLER` helpers) whose neighboring structs/SDK types already have complete standard layouts.

## Remaining Byte-Pointer Casts (48)

Every remaining `(u8*)ptr +/- ...` cast falls into one of two groups:

- **Variable-length binary formats / raw scratch buffers (46):**
  - `src/PREVIEWS/main/akao.c:509,1084` (2): AKAO sequence binary (`u16` offset table + variable-length bytecode tracks); its copy lies `AKAO_MUSIC_SIZE` bytes on, no multiple of `AkaoDrumKey`.
  - `src/{PREVIEWS,SAMPLER}/overlays/battle/battle_anim.c` (6 + 4): Battle model `.LZS` container (bone table byte offsets to variable-length mesh/animation chunks).
  - `src/PREVIEWS/overlays/battle/battle_scene.c` (7): Battle model/player container (offset table to weapon meshes and TIM textures/CLUTs).
  - `src/PREVIEWS/overlays/battle/battle_turn.c:1682` (1): Battle AI script table (`u16` offset table + variable-length AI bytecode).
  - `src/{PREVIEWS,SAMPLER}/overlays/field/{field_dialog,field_opcodes}.c` (7): Field `.DAT` script section (`FieldScriptHeader` + dialog strings, script bytecode, and embedded AKAO extra blocks at variable byte offsets).
  - `src/PREVIEWS/overlays/field/{field_kawai_char_model,field_model}.c` (6): Field face-texture `.TDB` archive (`texturesOffset` / `palettesOffset` into one variable-length buffer).
  - `src/PREVIEWS/overlays/field/field_model.c` (6): Field `.BSX` model archive (file/section/texture/model byte offsets to raw VRAM/RAM payloads).
  - `src/SAMPLER/overlays/field/field_bg.c` (3): Field background tilemap binary (`u32` offset table to layer 1, texture pages, and animated layer 2).
  - `src/retail/chocobo/chocobo_retail.h:502` (1): Chocobo overlay reuses `g_MenuPolyBuffers` as raw RAM for loaded AKAO music at fixed byte offsets.
  - `src/retail/magic/knights_model.c:108` (1): Knights of the Round model container (`init` header + byte offsets to per-bone mesh chunks).
  - `src/retail/world/world_main.c:164` (1): World map `MES` message archive (`u16` offset table + variable-length strings).
  - `src/retail/world/world_model_packets.c:30` (1): World map model/texture archive (`textures[i].offset` byte offset to TIM pixel data).
- **Verified-needed compiler / version quirks (2):**
  - `src/retail/snobo/tmd.c:103` (1): Shifted `SnowTmdHeader*`; `&ctx->tmdData->objs[ctx->objIdx]` differs on `USA`.
  - `src/retail/statmenu/element_page.inc:85` (1): `g_StatStatusNames` is a 2D array in most versions but a struct (`g_StatSpanishLabels`) in `PAL_ES`.
