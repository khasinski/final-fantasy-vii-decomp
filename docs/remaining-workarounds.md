# Remaining Decompilation Workarounds

Every workaround in `src/` and `include/` is tracked by `tools/scripts/check_debt.py` (run as part of
`tools/scripts/test_retail.py`). Each occurrence must either carry an explanatory comment next to the code or match an
exact per-file count in `configs/debt_allowlist.json`; any new unexplained workaround fails the test suite.

| Kind | Before | After | Why |
|---|---:|---:|---|
| Placeholder names (`unk_*`, `var_*`, `temp_*`, `argN`, `D_8*`, `func_8*`) | 5 | 0 | Renamed the 5 unused `SaveWork` padding fields (`unk_b5c`..`unk_10f0`) in `include/PREVIEWS/game.h` to `pad_*`. |
| Constant conditions (`if (0)` / `if (1)`) | 0 | 0 | None present. |
| Dead divisions | 0 | 0 | None present. |
| Register pins (`register ... __asm__("$n")`) | 17 | 17 | 6 in `field_kawai_char_model.c` (`KawaiSetColorToPartPktsBelowLvl`, `KawaiGradientColor`) and 11 in `submar/{aim.h,player.c,sea_split.c}` (see `docs/submar-exceptions.md`); required for cc1 register allocation. |
| Inline `__asm__` outside GTE/SDK headers | 53 | 53 | Concentrated in `field_kawai_char_model.c` (GTE vertex/color scheduling) and `submar/floor.c` (`SubDrawColumns`/`SubDrawSeaFloor`, see `docs/submar-exceptions.md`). |
| `do { ... } while (0)` outside macros | 10 | 10 | Single-pass scheduler/register barriers matching original codegen (e.g. `hmoon.c`, `submar/sea_draw.c`, `libcd/c_004.c`, `battle_anim_read.c`, `akao_cmd.c`). |
| `goto` | 26 | 26 | Early-exit from nested loops, shared switch/branch tails, `libc2/sprintf.c` format loop, and `snobo/script.c` interpreter loop where structured C changes instructions. |
| `(volatile T*)&` casts | 24 | 24 | 21 in Sony `libgpu/sys.c` (`info` struct loads), 2 in `libcd` (ring/DMA registers), and 1 in `kernel.c` (interrupt-updated pad wait loop). |
| Byte-pointer arithmetic casts (`(u8*)ptr +/- ...`) | 64 | 64 | Packed binary buffers (field scripts, AKAO sequences, battle model/bone tables, menu/world tables). |
| Empty `if` / `for` statements | 98 | 98 | Empty phase/debug branches preserved from original control flow (`if (frame < N) {} else if ...`). |
| Unused local variables (`unused*`) | 284 | 284 | Required to preserve original stack frame sizes and local slot offsets (42/43 verified needed in `PREVIEWS` overlays; 220 already commented inline, rest allowlisted per file). |
