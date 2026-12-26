# C equivalents and drafts not built into the binaries

C corresponding to handwritten `.s` files in `src/`, split PsyQ SDK objects of `SAMPLER`, and exception-free drafts
of `retail/submar/`. **Nothing here is built, and nothing here counts as matched.** Files are generally
`<VERSION>/<module>/<function>.c` (or `<file>.c` for multi-function SDK units and `retail/submar/`).

- `battle/` and `PREVIEWS/main/SysMemCopy.c`: the originals are assembly (integer `add`/`addi`/`sub`, which
  gcc cannot emit; returns through `jr $at`). Original and C gave equal results on 3000 random inputs per
  function in `tools/scripts/verify_nonmatching_equiv.py` (R3000 + PS1 GTE per psx-spx; branch coverage:
  `SysMemCopy` 8/8 100%, `FlipR11..R33` 10/10 100% in both demos, `BattleEffectSpriteAdd` 6/6 100% in both,
  `BattleSpriteAnimAdd` 18/18 100% PREVIEWS / 14/14 100% SAMPLER, `BattleModelAddPrims` 134/138 97.1% PREVIEWS,
  `BattleSceneModelAddPrims` 147/148 99.3% SAMPLER, `battle_draw2` 105/108 97.2% PREVIEWS / 158/160 98.8% SAMPLER).
  Difference: the original traps when an `add` overflows, the C wraps. The clip helpers are inline functions of their
  callers (each `Battle*IsTriangleVisible.c` and `Battle*IsQuadVisible.c` is a copy of its caller:
  `BattleModelAddPrims.c`, `BattleModelAddPrimsMoved.c` or `BattleSceneModelAddPrims.c`). The C
  `BattleModelFlipR12R22R32` overwrites a0/a1, which the assembly callers still need, so use it only with the C
  callers. `src/retail/battle/battle_draw2.s` is the same code as `src/PREVIEWS/overlays/battle/battle_draw2.s` and is
  covered by `PREVIEWS/battle/`.
- `BattleModelFlipR11R21R31.c`, `BattleModelAddTexturePage.c`, `PREVIEWS/main/SysGetSpriteFrame.c`: give the original
  bytes, but the first and the last only with variables tied to registers (`SysGetSpriteFrame` also verified on 3000
  random inputs, no conditional branches). The originals sit in the middle of assembly, or keep their variables
  among the code, and do not fill the slot after the return.
- `BattleFlushInstructionCache.c`: **untested**. The originals are 1024 `nop`s and a return, the size of the
  instruction cache, called before a loaded effect is entered. The C calls `FlushCache()` instead.
- `SAMPLER/main/34CB8.c`, `sprintf.c`, `memmove.c`: PsyQ library code split from the `SAMPLER` executable
  (`libsio`/`libc2`), built by an old MIPS cc, in K&R C. With IDO 4.1 plus a rewriter that imitates the older code
  generator, 14 of the 16 functions give the original words. `func_80035D44` (2 words) and `sprintf` (5 words) differ
  in the order of instructions in the prologue. The rewriter was tuned on these three files. (`34CB8.c` / `libsio`
  polls PS1 SIO MMIO hardware registers, so it is skipped by `verify_nonmatching_equiv.py`.)
- `field/`: also assembly (`src/retail/{chocobo,highway}/kawai.s` and `src/retail/world/world_model_draw.s` include
  the `PREVIEWS` version and are covered here). `KawaiDrawModel` has a stack frame of 0x3C bytes in both
  demos, and gcc rounds frames up to a multiple of 8; no other function of either disc has such a frame. The file was
  assembly: compiler output tuned by hand. The C of `KawaiDrawModel` differs in those 2 words. That of
  `KawaiDrawPart` differs in 28 of 594 for PREVIEWS: 20 of them surround eight loads in delay slots, which gcc never
  fills with a load, and 8 are in the prologue. For SAMPLER it has 695 instructions against 719; the original has
  eight `nop`s there that nothing reaches. So neither can match as C. Verified on
  3000 random inputs per function with real PS1 GTE (`RTPS`/`RTPT`/`NCLIP`/`AVSZ3`/`MVMVA`/`GPF`/`GPL`) in
  `tools/scripts/verify_nonmatching_equiv.py` (branch coverage: PREVIEWS 117/122 95.9%, SAMPLER 69/74 93.2%).
  `KawaiBuildBoneMatrices` (PREVIEWS) gives the original bytes, but only with every variable tied to a register, so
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
  streams per demo (including multi-chunk suspend/resume; branch coverage 22/22 100% in both) with
  `tools/scripts/verify_nonmatching_equiv.py`.
- `retail/highway/project.c` (8 functions) and `retail/jet/project.c` (6 functions): handwritten assembly (placed in
  the `.data` section on disc, trapping `add`/`addi`/`sub` without `u`, manual `$at` masks in `LinkGpuPacket`, GTE
  commands without SDK leading `nop`s, GTE/load instructions in branch delay slots; `HighwayProject3Points` and
  `JetProject3Points` have no per-instruction sign of their own but sit inside the same `.data`-section assembly
  blocks). Tested equivalent on 3000 random inputs per function with `tools/scripts/verify_nonmatching_equiv.py`
  (branch coverage: `highway` 32/32 100%, `jet` 25/26 96.2% — the single missed edge is `JetDrawModelTrisUI`'s
  unreachable `otz > 4096` after `u16 >> 4`).
- `retail/world/world_terrain_draw.c` (4 functions): handwritten assembly (no stack frame or `$s*` registers, manual
  `$at` stores, non-relocatable `lui`/`ori` for `PALETTES`, bare `bgez $zero` unconditional jumps, explicit `nop`s
  between ALU ops, empty `jr $ra; nop` delay slots, interleaved `lwc2`/`mfc2` across `rtps`/`rtpt`/`nclip`/`nct`/`op`).
  Tested equivalent on 3000 random inputs per function with `tools/scripts/verify_nonmatching_equiv.py` (branch
  coverage 48/48 100%).
