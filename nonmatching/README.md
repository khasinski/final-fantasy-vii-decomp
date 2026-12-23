# C for the assembly functions

C that does the same as the `.s` files in `src/`. **Nothing here is built, and nothing here counts as
matched.** Files are `<VERSION>/<module>/<function>.c`.

- `battle/` and `PREVIEWS/main/SysMemCopy.c`: the originals are assembly (integer `add`/`addi`/`sub`, which
  gcc cannot emit; returns through `jr $at`). Original and C gave equal results on 3000 random inputs per
  function, in an R3000/GTE interpreter written for this job. That interpreter was not checked against
  hardware. Difference: the original traps when an `add` overflows, the C wraps. The clip helpers are inline
  functions of their callers. The C `BattleModelFlipR12R22R32` overwrites a0/a1, which the assembly callers
  still need, so use it only with the C callers.
- `BattleModelFlipR11R21R31.c`, `BattleModelUpdateBoneHeight.c`, `PREVIEWS/main/SysGetSpriteFrame.c`: give the original
  bytes, but the first and the last only with variables tied to registers. The originals sit in the middle of
  assembly, or keep their variables among the code, and do not fill the slot after the return.
- `BattleFlushInstructionCache.c`: **untested**. The originals are 1024 `nop`s and a return, the size of the
  instruction cache, called before a loaded effect is entered. The C calls `FlushCache()` instead.
- `SAMPLER/main/34CB8.c`, `sprintf.c`, `memmove.c`: library code built by an old MIPS cc, in K&R C. With IDO
  4.1 plus a rewriter that imitates the older code generator, 14 of the 16 functions give the original words.
  `func_80035D44` (2 words) and the sprintf (5 words) differ in the order of instructions in the prologue.
  The rewriter was tuned on these three files.
- `field/`: also assembly. `FieldModelPrepareRender` has a stack frame of 0x3C bytes in both demos, and gcc rounds
  frames up to a multiple of 8; no other function of either disc has such a frame. It looks like compiler output
  tuned by hand, and so do its neighbours: constants are split into `ori`, `sll`, `ori` over the wait slots of the GTE.
  The C of `FieldModelPrepareRender` differs in those 2 words, that of `FieldModelAddToRender` in 28 of 594 for
  PREVIEWS, and has 695 instructions against 719 for SAMPLER. 1000 random runs each gave equal results; there the
  GTE was modelled as a hash of its registers, not as real arithmetic. `FieldModelAnimCalcMtrxs` (PREVIEWS) gives
  the original bytes, but only with every variable tied to a register, so it is not what anybody wrote. In SAMPLER the
  same function is ordinary C.
- `retail/magic/`: `model_prims_mirror.c` (sting 0xb40) keeps the wrong one of two values on the stack: the shift of
  the depth and its complement get their registers by priorities that differ by less than a thousandth.
  These do not match yet either:
  `breath_cloud_dark.c`, `wrap_cylinder.c` and `confu_stars.c` (night, conf; registers only),
  `night_soul.c` (night), `matra_missile.c` (matra), `lamu_discharge.c` (lamu), `spark_thread.c` (spark; the order of a
  few stores) and `club2_club.c` (club2; one load comes too late).
- `retail/magic/knights_start.c` (knights 0x5c5c) gives the original bytes, but `g_BattleCameraUp` (0x800E7D10 in USA) is
  named by no verified unit, so it cannot be listed yet.
- `retail/magic/`, functions that are written but do not give the original bytes yet. None of them is in `effects.txt`.
  Most differ in the registers or the order of a few instructions:
  `aeroga_wind`, `atomic_light`, `awa_stream`, `bioga1_dome`, `brizag2_flare`,
  `brizag2_spike_fade`, `daisenp_wind`, `debucho_ring`, `dive_attack`, `gaisei_find_vertices`,
  `gaishu_glow`, `graviga1_streak`, `h_blow_smoke`, `hakou_hit`, `hiwind_raid`, `hmoon_lines`, `hyper_shell`,
  `ito_lines`, `kona_ring`, `kyogiri_cut`, `mizufuki_drop`, `mod_puffs`,
  `nadare_sort`, `nadare_wave`, `nanntoka_band`, `odin1_rain_drop`, `odin1_ray`, `queig_draw`, `rakuseki_piece`,
  `siva_release`, `slipl_spawn`, `utagoe_note` and `wpsi_ribbon`. For the newest ones the cause is known:
  `catastro_ground` is 4 bytes short, because two uses of one address share a register. In `catastro_wave` and
  `sldfang_claw` two variables have each other's register (the second function of `sldfang_claw` matches).
  `satan_grid` and `titan_aim_stones` have the operands of an addition the other way round; in `satan_grid` the last
  function matches. `satan_seek` has 3 different instructions. `phoenix_sequence` keeps an address in a register that the
  original loads again. `deadsef_prims` moves a constant out of a loop. `titan_lift` is further away. `vahamut_blasts` tests its budget once more in the original.
- `configs/retail/externals.json` names SDK functions that only MAGIC calls, with proofs in
  `tools/scripts/test_retail_externals.py`.
