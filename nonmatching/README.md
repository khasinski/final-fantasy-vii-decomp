# C equivalents and drafts not built into the binaries

C corresponding to handwritten `.s` files in `src/`, split PsyQ SDK objects of `SAMPLER`, and exception-free drafts
of `retail/submar/`. **Nothing here is built, and nothing here counts as matched.** Files are generally
`<VERSION>/<module>/<function>.c` (or `<file>.c` for multi-function SDK units and `retail/submar/`).

- `battle/` and `PREVIEWS/main/SysMemCopy.c`: the originals are assembly (integer `add`/`addi`/`sub`, which
  gcc cannot emit; returns through `jr $at`). Original and C gave equal results on 3000 random inputs per
  function, in an R3000/GTE interpreter written for this job. That interpreter was not checked against
  hardware. Difference: the original traps when an `add` overflows, the C wraps. The clip helpers are inline
  functions of their callers (each `BattleIsTriangleVisible*.c` and `BattleIsQuadVisible*.c` is a copy of its
  caller `BattleModelAddPrims*.c`). The C `BattleModelFlipR12R22R32` overwrites a0/a1, which the assembly callers
  still need, so use it only with the C callers. `src/retail/battle/battle_draw2.s` is the same code as
  `PREVIEWS/battle/battle_draw2.s` and is covered by `PREVIEWS/battle/`.
- `BattleModelFlipR11R21R31.c`, `BattleModelAddTexturePage.c`, `PREVIEWS/main/SysGetSpriteFrame.c`: give the original
  bytes, but the first and the last only with variables tied to registers. The originals sit in the middle of
  assembly, or keep their variables among the code, and do not fill the slot after the return.
- `BattleFlushInstructionCache.c`: **untested**. The originals are 1024 `nop`s and a return, the size of the
  instruction cache, called before a loaded effect is entered. The C calls `FlushCache()` instead.
- `SAMPLER/main/34CB8.c`, `sprintf.c`, `memmove.c`: PsyQ library code split from the `SAMPLER` executable
  (`libsio`/`libc2`), built by an old MIPS cc, in K&R C. With IDO 4.1 plus a rewriter that imitates the older code
  generator, 14 of the 16 functions give the original words. `func_80035D44` (2 words) and `sprintf` (5 words) differ
  in the order of instructions in the prologue. The rewriter was tuned on these three files.
- `field/`: also assembly (`src/retail/{chocobo,highway}/kawai.s` and `src/retail/world/world_model_draw.s` include
  the `PREVIEWS` version and are covered here). `FieldModelPrepareRender` has a stack frame of 0x3C bytes in both
  demos, and gcc rounds frames up to a multiple of 8; no other function of either disc has such a frame. It looks
  like compiler output tuned by hand, and so do its neighbours: constants are split into `ori`, `sll`, `ori` over
  the wait slots of the GTE. The C of `FieldModelPrepareRender` differs in those 2 words, that of
  `FieldModelAddToRender` in 28 of 594 for PREVIEWS, and has 695 instructions against 719 for SAMPLER. 1000 random
  runs each gave equal results; there the GTE was modelled as a hash of its registers, not as real arithmetic.
  `FieldModelAnimCalcMtrxs` (PREVIEWS) gives the original bytes, but only with every variable tied to a register, so
  it is not what anybody wrote. In SAMPLER the same function is ordinary C (`src/SAMPLER/overlays/field/field_model.c`).
- `retail/submar/`: exception-free C drafts for four functions (`SubDrawColumns` in `floor.c`, `SubDrawMines` in
  `mines_draw.c`, `SubDrawSeaFloor` in `sea_draw.c`, and `SubSeaSplit` in `sea_split.c`). All four are now matched
  in `src/retail/submar/` using temporary exceptions documented in `docs/submar-exceptions.md` (alongside
  `SubAimEnemies`, `SubAimTorpedoes` and `SubRotPlayer`, which have register pins in `src/` and no separate drafts
  here). None of the drafts include `loads.h` anymore; `loads.h` is kept only as reference for the `gte_lh`/`gte_lhu`
  notes.
- `PREVIEWS/main/lzss.c` (covers `src/PREVIEWS/main/lzss.s`, and `src/SAMPLER/main/lzss.s` with `-DVERSION_SAMPLER`):
  handwritten assembly (9 state `.word`s interleaved at the start of `.text`, coroutine suspension/resumption via
  `jr $v0` and 8 live state registers across `SysCdromContinueLzsExtract`/`SysCdromSuspendLzsExtract`, manual `$at`
  addressing, empty delay slots, `lbu` in the delay slot of `j .LshiftFlags`). Tested equivalent on 3000 random
  streams per demo (including multi-chunk suspend/resume) with `tools/scripts/verify_nonmatching_equiv.py`.
- `retail/highway/project.c` (8 functions) and `retail/jet/project.c` (6 functions): handwritten assembly (placed in
  the `.data` section on disc, trapping `add`/`addi`/`sub` without `u`, manual `$at` masks in `LinkGpuPacket`, GTE
  commands without SDK leading `nop`s, GTE/load instructions in branch delay slots; `HighwayProject3Points` and
  `JetProject3Points` have no per-instruction sign of their own but sit inside the same `.data`-section assembly
  blocks). Tested equivalent on 3000 random inputs per function with `tools/scripts/verify_nonmatching_equiv.py`
  (R3000 + GTE per psx-spx; drawn packets, OT links, screen positions, and return values match bit for bit).
- `retail/world/world_terrain_draw.c` (4 functions): handwritten assembly (no stack frame or `$s*` registers, manual
  `$at` stores, non-relocatable `lui`/`ori` for `PALETTES`, bare `bgez $zero` unconditional jumps, explicit `nop`s
  between ALU ops, empty `jr $ra; nop` delay slots, interleaved `lwc2`/`mfc2` across `rtps`/`rtpt`/`nclip`/`nct`/`op`).
  Tested equivalent on 3000 random inputs per function with `tools/scripts/verify_nonmatching_equiv.py`.
