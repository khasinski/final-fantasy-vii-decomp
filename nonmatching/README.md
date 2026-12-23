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
- `retail/magic/`: functions of the battle effects that are written but do not give the original bytes yet, or whose
  symbols no verified unit confirms. None of them is in `effects.txt`. The comment at the head of a file says what
  still differs: `alex_beam_color`, `alex_damped_smoke`, `alex_morph`, `alex_rising_smoke`, `alex_smoke_spin`,
  `antlion_pit_mesh`, `antlion_pit_update`, `antlion_sand`, `antlion_start`, `antlion_vortex`, `catastro_bg_tick`,
  `catastro_wave_init`, `deadsef_prims`, `dive_attack`, `escape_init`, `hmoon_lines`, `ito_lines`, `knights_start`,
  `kyogiri_cut`, `laser2_trails`, `matra_missile`, `model_prims_mirror`, `nanntoka_wave`, `odin1_morph`,
  `odin1_projection`, `odin1_zoom`, `odin2_halves_update`, `phoenix_sequence`, `phoenix_wave_tick`, `reazer_bolt`,
  `reazer_setup`, `s_beam_flash`, `s_beam_spawners`, `satan_deform_models`, `satan_init`, `satan_queue_push`,
  `satan_queues`, `satan_ribbon_step`, `satan_seek`, `sldfang_claw`, `sldfang_draw_poly`, `tifa_charge_line`,
  `tifa_dolphin_blow`, `timedmg_ripple`, `tupon_debris`, `tupon_spawn_rocks`, `tupon_sub_smoke`, `tupon_twin_flare`,
  `utagoe_note`, `vahamut_blasts`, `wpsi_ribbon`.
