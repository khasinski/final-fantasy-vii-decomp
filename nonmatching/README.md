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
- `retail/magic/`: `light.c` (hikari, hikari2, hikari3), `hado_update.c` (hadoho) and `hado_update_short.c` (shaku)
  give the original bytes when relocations are left out, but call `RotTransSV`. No unit outside
  MAGIC calls it, so nothing independent confirms its address and discovery rejects them. They can move to
  `src/retail/magic/` and `effects.txt` unchanged once a verified unit names that address.
  The same holds for `riva_sphere.c` (riva), which needs `BattleModelAddPrimsMoved`, `fist_update.c` (punch,
  shield), which needs `BattleSpawnFloatingIconAt`, and `lv4jibak_spikes.c`
  (lv4jibak), which needs `RotTransPers3`. `bolt.c` (thundg1) gives the original bytes too, but the sprite frames
  in its initialised descriptor have no reference from code to confirm them. `spark_thread.c` (spark) needs
  `RotAverage3`, which has the same problem, and still differs in the order of a few stores.
  These do not match yet: `energy_muzzle.c` (energy, hadoho; one register), `breath_cloud_dark.c`, `tornado.c`,
  `trail.c` (night, tifa, wep3, lgirl), `wrap_cylinder.c` and `confu_stars.c` (night, conf; registers only),
  `night_soul.c` (night), `matra_missile.c` (matra), `lamu_discharge.c` (lamu) and
  `club2_club.c` (club2; one load comes too late).
- `retail/magic/`, functions that are written but do not give the original bytes yet. None of them is in `effects.txt`.
  Most differ in the registers or the order of a few instructions:
  `aeroga_wind`, `atomic_light`, `awa_stream`, `berserk_sprites`, `bioga1_dome`,
  `daisenp_wind`, `debucho_ring`, `dive_attack`, `gaisei_find_vertices`,
  `gaishu_glow`, `graviga1_streak`, `h_blow_smoke`, `hakou_hit`, `hiwind_raid`, `hmoon_lines`, `hyper_shell`,
  `ito_lines`, `kona_ring`, `kyogiri_cut`, `mizufuki_drop`, `mod_puffs`, `model_prims_mirror`,
  `nadare_sort`, `nadare_wave`, `nanntoka_band`, `odin1_rain_drop`, `odin1_ray`, `queig_draw`, `rakuseki_piece`,
  `slipl_spawn`, `utagoe_note` and `wpsi_ribbon`. For the newest ones the cause is known:
  `catastro_ground` is 4 bytes short, because two uses of one address share a register. In `catastro_wave` and
  `sldfang_claw` two variables have each other's register (the second function of `sldfang_claw` matches).
  `titan_aim_stones` has the operands of an addition the other way round. `satan_seek` stores the distance two
  instructions too late: the original starts a new basic block right after that store. A loop there that never runs
  gives the exact bytes, but what really stood there is not known. `phoenix_sequence` keeps an address in a register that the
  original loads again. `deadsef_prims` moves a constant out of a loop. `titan_lift` is further away. `tifa_dolphin_blow`
  has the right instructions, but keeps the constant 20 in a register that the original loads three times, which
  moves the other registers. `vahamut_blasts` tests its budget once more in the original.
- Symbols of MAGIC that no unit outside of it names, so functions that use them cannot be listed: 0x8003BADC
  (`RotTransSV`), 0x8003BD1C (`RotAverage3`), 0x8003A28C (`gteMIMefunc`), 0x8003A3AC, 0x8003AD14, 0x8003B64C,
  0x8003B710, 0x8003B91C, 0x80044978, 0x800449FC, 0x800467D0, 0x8004680C, 0x80046A80, 0x800B8E48
  (`BattleModelDeactivate`), 0x800C610C, 0x800D3544, 0x800D4D6C and 0x800D7D3C (addresses of USA). `RotTransPers3` is
  named everywhere except in JP.
