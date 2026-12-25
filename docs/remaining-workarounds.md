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
| Byte-pointer arithmetic casts (`(u8*)ptr +/- ...`) | 64 | 54 | 64 | Eliminated 10 (`akao.c` high byte of `pitchMulSound` through `>> 8`, `akao.c` `oldChannel`/`newChannel` typed `AkaoChannel*`, `akao_init.c` typed pointer offsets, `prop_crystal.c` scratchpad address, `battle_turn.c` address arithmetic, `element_page.inc` `g_StatElementNames[0] + index`, SAMPLER `battle_scene.c` `BattleStageFile`). All 54 remaining were audited individually (see breakdown below): 52 are genuine variable-length binary format/archive offsets and 2 are verified-needed compiler/variant quirks. |
| `do { ... } while (0)` outside macros | 10 | 10 | 10 | All 10 sites (including `c_004.c`) were tested across 2–3 attempts each (strip wrapper, bare `{}` block, statement/loop reordering); every attempt differed on at least one build target (`battle_anim_read.c` matched `PREVIEWS`/`USA`/`JP`/`PAL` but differed on `SAMPLER` `cc1 2.6.3`, `submar/main.c` matched `USA` but differed on `JP`, others differed on `USA` or `SAMPLER`). |
| `goto` | 26 | 26 | 11 | Tested all 11 untried/uncommented unlocked sites (`eqipmenu.c:1649` with duplicated calls, `if/else`, and flag; `libc2/sprintf.c` `literal`/`hex`/`done`/`decimal` with inline tail, ternary, early return, and unified case) — all differed in branch layout or jump table. The other 13 unlocked + 2 locked sites already have documented negative attempts (multi-level loop exits, shared switch tails, `snobo/draw.c` loop-depth register weighting, `snobo/script.c`). |
| Inline `__asm__` outside GTE/SDK headers | 53 | 51 | 13 | Replaced 2 with existing macros (`field_kawai_char_model.c` `gte_stIR3x` -> `gte_mfc2` from `gte_ext.h`, `submar/floor.c` `gte_ldir_m` -> `gte_ldir`). Tested 11 other GTE macro candidates (`gte_gpl0`, `gte_ctc2`, `gte_mtc2`, `gte_stotz`, `gte_stopz`), all differed due to instruction bundling/operand forms; remaining 51 are custom multi-instruction GTE scheduling/memory-operand macros or `submar/floor.c:613` (`docs/submar-exceptions.md`). |
| Register pins (`register ... __asm__("$n")`) | 17 | 17 | 17 | 6 in `field_kawai_char_model.c` (documented in `field_kawai_char_model.c`) and 11 in `submar/{aim.h,player.c,sea_split.c}` (`docs/submar-exceptions.md`); required for `cc1` register allocation. |
| `(volatile T*)&` casts | 24 | 22 | 2 | 19 in Sony `libgpu/sys.c` (`info` struct loads; clean-room rewrite dropped 2), 2 in `libcd` (ring/DMA registers), and 1 in `kernel.c` (interrupt-updated pad wait loop). |
| Unused local variables (`unused*`) | 284 | 279 | 284 | Tested all 228 `.c` + 1 `.inc` locals across `USA`/`JP`/`PAL`/`PREVIEWS`/`SAMPLER`: removed 5 unneeded locals in `SAMPLER` (`debug.c` ×2, `field_bg.c`, `field_debug.c`, `field_model.c`). Remaining 279: 215 verified-needed stack-frame locals (including `chocobo/load.c:86` for `-O0` builds and `eqipmenu.c:1572` for localized builds), 9 struct fields in `.c` files (`materia.c`, `battle_turn.c`, `field_kawai_char_model.c`, `beata_sparks.c`, `firaga2.c`, `libcd/c_011.c`, `libetc/intr_dma.c`, `world_messages.c`, `world_tables.c`), and 55 binary-layout struct fields in `.h` headers. Recurring MAGIC groups (`SVECTOR`/`VECTOR`/`MATRIX` next to same type) are copy-paste draw-function template leftovers, not missing struct/array types. |

## Remaining Byte-Pointer Casts (54)

Every remaining `(u8*)ptr +/- ...` cast falls into one of two groups:

- **Variable-length binary formats / raw scratch buffers (52):**
  - `src/PREVIEWS/main/akao.c:509,1084` (2): AKAO sequence binary (`u16` offset table + variable-length bytecode tracks); its copy lies `AKAO_MUSIC_SIZE` bytes on, no multiple of `AkaoDrumKey`.
  - `src/{PREVIEWS,SAMPLER}/overlays/battle/battle_anim.c` (6 + 4): Battle model `.LZS` container (bone table byte offsets to variable-length mesh/animation chunks).
  - `src/PREVIEWS/overlays/battle/battle_scene.c` (7): Battle model/player container (offset table to weapon meshes and TIM textures/CLUTs).
  - `src/PREVIEWS/overlays/battle/battle_turn.c:1682` (1): Battle AI script table (`u16` offset table + variable-length AI bytecode).
  - `src/{PREVIEWS,SAMPLER}/overlays/field/{field_dialog,field_opcodes}.c`, `include/{PREVIEWS,SAMPLER}/field/field_private.h` (9): Field `.DAT` script section (`FieldScriptHeader` + entity names, dialog strings, script bytecode, and embedded AKAO extra blocks at variable byte offsets).
  - `src/PREVIEWS/overlays/field/{field_kawai_char_model,field_model}.c` (6): Field face-texture `.TDB` archive (`texturesOffset` / `palettesOffset` into one variable-length buffer).
  - `src/PREVIEWS/overlays/field/field_model.c` (10): Field `.BSX` model archive (file/section/texture/model/transfer byte offsets to raw VRAM/RAM payloads).
  - `src/SAMPLER/overlays/field/field_bg.c` (3): Field background tilemap binary (`u32` offset table to layer 1, texture pages, and animated layer 2).
  - `src/retail/chocobo/chocobo_retail.h:502` (1): Chocobo overlay reuses `g_MenuPolyBuffers` as raw RAM for loaded AKAO music at fixed byte offsets.
  - `src/retail/magic/knights_model.c:108` (1): Knights of the Round model container (`init` header + byte offsets to per-bone mesh chunks).
  - `src/retail/world/world_main.c:164` (1): World map `MES` message archive (`u16` offset table + variable-length strings).
  - `src/retail/world/world_model_packets.c:30` (1): World map model/texture archive (`textures[i].offset` byte offset to TIM pixel data).
- **Verified-needed compiler / version quirks (2):**
  - `src/retail/snobo/tmd.c:103` (1): Shifted `SnowTmdHeader*`; `&ctx->tmdData->objs[ctx->objIdx]` differs on `USA`.
  - `src/retail/statmenu/element_page.inc:85` (1): `g_StatStatusNames` is a 2D array in most versions but a struct (`g_StatSpanishLabels`) in `PAL_ES`.
