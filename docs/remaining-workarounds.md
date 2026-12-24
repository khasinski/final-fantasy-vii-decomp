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
| Byte-pointer arithmetic casts (`(u8*)ptr +/- ...`) | 64 | 57 | 11 | Eliminated 7 (`akao.c` `oldChannel`/`newChannel` typed `AkaoChannel*`, `akao_init.c` typed pointer offsets, `prop_crystal.c` scratchpad address, `battle_turn.c` address arithmetic, `element_page.inc` `g_StatElementNames[0] + index`). The 4 other tried struct/array sites (`akao.c` `pitchMulSound >> 8` emits `lw+srl` instead of `lbu`, `snobo/tmd.c` `objs[objIdx]`, `element_page.inc` `PAL_ES` struct `g_StatSpanishLabels`) differed; the remaining 53 are genuine variable-length binary format offsets (BSX, battle models/bones, field scripts, AKAO sequences, world tables). |
| `do { ... } while (0)` outside macros | 10 | 10 | 10 | All 10 sites (including `c_004.c`) were tested across 2–3 attempts each (strip wrapper, bare `{}` block, statement/loop reordering); every attempt differed on at least one build target (`battle_anim_read.c` matched `PREVIEWS`/`USA`/`JP`/`PAL` but differed on `SAMPLER` `cc1 2.6.3`, `submar/main.c` matched `USA` but differed on `JP`, others differed on `USA` or `SAMPLER`). |
| `goto` | 26 | 26 | 11 | Tested all 11 untried/uncommented unlocked sites (`eqipmenu.c:1629` with duplicated calls, `if/else`, and flag; `libc2/sprintf.c` `literal`/`hex`/`done`/`decimal` with inline tail, ternary, early return, and unified case) — all differed in branch layout or jump table. The other 13 unlocked + 2 locked sites already have documented negative attempts (multi-level loop exits, shared switch tails, `snobo/draw.c` loop-depth register weighting, `snobo/script.c`). |
| Inline `__asm__` outside GTE/SDK headers | 53 | 51 | 13 | Replaced 2 with existing macros (`field_kawai_char_model.c` `gte_stIR3x` -> `gte_mfc2` from `gte_ext.h`, `submar/floor.c` `gte_ldir_m` -> `gte_ldir`). Tested 11 other GTE macro candidates (`gte_gpl0`, `gte_ctc2`, `gte_mtc2`, `gte_stotz`, `gte_stopz`), all differed due to instruction bundling/operand forms; remaining 51 are custom multi-instruction GTE scheduling/memory-operand macros or `submar/floor.c:616` (`docs/submar-exceptions.md`). |
| Register pins (`register ... __asm__("$n")`) | 17 | 17 | 17 | 6 in `field_kawai_char_model.c` (previously audited in `kawai-piny.md`) and 11 in `submar/{aim.h,player.c,sea_split.c}` (`docs/submar-exceptions.md`); required for `cc1` register allocation. |
| `(volatile T*)&` casts | 24 | 24 | 0 | 21 in Sony `libgpu/sys.c` (`info` struct loads), 2 in `libcd` (ring/DMA registers), and 1 in `kernel.c` (interrupt-updated pad wait loop). |
| Unused local variables (`unused*`) | 284 | 284 | 43 | Required to preserve original stack frame sizes and local slot offsets (42/43 verified needed in `PREVIEWS` overlays; 220 commented inline, rest allowlisted per file). |
