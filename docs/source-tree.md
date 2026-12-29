# Reading the source tree

[Project overview](../README.md) · [Engine walkthrough](engine.md) · [Build instructions](build.md)

## Finding a function or a field

Run `make source-index` and open `docs/local/sources.html` in a browser. It works offline and needs no disc.
Search by symbol, filename or module. The browser also finds functions by the path of a declaring header.
Choose a mechanic for a suggested reading order across files. For example, **Joining the party** leads from
`JoinParty` to the growth routines shared with BATRES. **Battle rewards and Limits** lets you compare the
two versions of `SysResultsExpUpdate`. The [worked examples](layouts.md#following-a-level-up) use the
same names as the source index.
Select a function to see its prototypes in direct and indirect includes or list the functions of its source in
line order. Try `BattleUnit.curHP` in SAMPLER and PREVIEWS, or
`ACTION_EFFECT_POWER_FROM_AP` and the files that use it. The terminal version prints paths with line numbers.

```sh
.venv/bin/python tools/scripts/source_index.py BattleUnit.curHP
.venv/bin/python tools/scripts/source_index.py -v JP BattleSetPowerFromWeaponMateriaAp
make check-layouts
```

The **Perfect Guide** reading order follows the Disc 4 app from startup to its monster list.
Filter on `GUIDE` to see only this program. For the Disc 3 camera sequence, choose **Super Nova**
and look for the `snova` module under `USA`, `JP_INT` or `PAL`.

The index follows the demo source directories, retail and extra disc maps, and literal includes. It lists C function definitions,
named records and enums, the checked fields, macros and assembly labels. The profile filter narrows the **files**
to a build. It still shows both sides of conditional code. A use means a file mentions that identifier, even
if the same spelling names a different object in another overlay. The index reads source text directly. It
does not expand macros, resolve indirect calls or enumerate anonymous enums. Use the linker map to check which
definition was built.

## Assembly and include files

In the demo YAML, `hasm` tells splat to assemble a handwritten [source file](../src/PREVIEWS/main/memcopy.s)
from `src/`. Retail maps list these files under `assembly`. Both build paths count the resulting instructions
as [hasm](hasm.md), including the projection routines that HIGHWAY and JET store in a data section.

An `.inc` file takes its meaning from the source that includes it. The [Chocobo table](../src/retail/chocobo/acos.inc)
provides numeric initializers. The [ending script](../src/PREVIEWS/overlays/ending/script_intro.inc) supplies
commands for an interpreter. The [Kawai include](../src/retail/kawai.inc) binds two symbols and includes the
shared MIPS renderer. Only the last of these contributes assembly instructions. Generated asset includes under
`assets/` stay local and count separately from reconstructed game data.

## Layout

- `src/<VERSION>/main/`: the executable. `globals.c` holds the variables that several files share.
- `src/<VERSION>/overlays/<name>/`: sources specific to a demo. Both demos have field, battle, brom and magic
  effects. PREVIEWS builds battle and field from the shared directories and adds menus, batini,
  batres, dschange and ending.
- `src/common/field/`: field code for PREVIEWS and all releases. [Field scripts](../src/common/field/field_opcodes.c)
  use [the same operand decoding](../include/field_script.h) as SAMPLER. [The world map](../src/retail/world/world_dialog.c)
  also uses the field dialog code with a single window.
- `src/common/battle/`: the shared BATTLE sources of PREVIEWS and all eight releases.
  Start in [battle.c](../src/common/battle/battle.c) for the frame loop, [battle_turn.c](../src/common/battle/battle_turn.c)
  for scheduling, [commands](../src/common/battle/battle_commands.inc),
  [damage](../src/common/battle/battle_formulas.inc), [AI](../src/common/battle/battle_ai.inc)
  or [battle_queue.c](../src/common/battle/battle_queue.c) for the actions on screen.
  [Version switches](../src/common/battle/battle_version.h) and [record layouts](layouts.md) explain the differences.
  SAMPLER has its own battle module and shares the animation reader and movement callbacks. The releases
  use [their own assembly file](../src/retail/battle/battle_draw2.s) for effect models at different addresses.
- `src/retail/<module>/`: code that only the releases have, or that differs there too much. The releases also compile
  most files of the demos; `configs/retail/sources.txt` lists what they use.
- `include/<VERSION>/`: headers of the game. `game.h` is the savemap, the kernel data and what every module
  uses; `field/`, `battle/`, `menu/`, `magic/` and `main/` have the rest. A `*_private.h` header is for the
  files of one module.
- `include/<VERSION>/disc_files.h`: sector and size macros (`LBA_*`, `SIZE_*`, `DISC_FILE_SECTORS`) for files on the
  disc, used with `DISC_FILE(name)` from `include/common.h`. `tools/scripts/gen_lba.py` writes it.
- `include/psxsdk/`: headers of the PsyQ library.
- `configs/<VERSION>/`: how the original files of a demo are cut into pieces, and the addresses of everything.
  `configs/retail/` has the lists of sources and the address maps of the releases.
- `tools/`: compiler wrapper, `str.c` and the scripts.
- Generated and local, ignored by git: `disc/`, `original/`, `assets/`, `asm/`, `linkers/`, `build/`,
  `reference/`, downloaded tools.

Textures, models and animations are not in the repository. `configs/<VERSION>/assets.txt` lists them, the build
extracts them to `assets/`, and the C has

```c
u_long g_FireTexture[] = {
#include "magic_fire/g_FireTexture.inc"
};
```

## What is C and what is not

All game code that came from a compiler is C. Assembly in the demos:

- 18 functions of each demo and the LZSS extractor (`main/lzss.s`): the GTE render loops of battle and field,
  the small helpers next to them, a memory copy, the lookup of a sprite frame in `PREVIEWS`, a run of `nop`s that
  empties the instruction cache. They were written in assembly, and each file lists [the evidence](hasm.md): they use
  instructions the compiler never emits or keep variables among the code. The field model functions began
  as compiler output and were then changed by hand: between them they have a stack frame of 60 bytes, loads in the
  delay slots of jumps and a trapping `sub`, which the compiler of the game cannot emit and none of its compiled code
  has. All of these are modules of their own, the `.s` files next to the C.
- Sony's assembly in its library, split from the executable at build time. The C files of the library are the ones of
  the releases, `src/retail/main/psxsdk/`. The library of `SAMPLER` is older: some files have parts for
  `VERSION_SAMPLER`, and the files that differ too much are still split from the executable.

`KawaiSetColorToPartPktsBelowLvl` (`PREVIEWS`) has a variable tied to a register in two of its loops, because no
ordinary form was found that gives the same bytes. `KawaiGradientColor` (`PREVIEWS`) names four registers: they carry
vertices between its inline assembly macros.
A few `do { ... } while (0)` stand for macros that are lost.

The files of the battle module follow the original ones. The two demos link the same groups of functions in a
different order, which shows where one object file ended and the next began; the order of the data, the alignment of
the jump tables and the assembly in between agree with it. Where only one demo has the code, a border can be missing.
The names of the files are ours.

The releases have a few more handwritten modules, all of them in `configs/retail/assembly.txt`.

`nonmatching/` holds C that does the same as most of the assembly. It is not built.

## Names

Most names and many comments come from the decompilation of the retail game,
[Xeeynamo/ff7-decomp](https://github.com/Xeeynamo/ff7-decomp), and so does part of the C, adapted to the
demos. ff7-decomp is under the AGPL-3.0, so [that license](../LICENSE) covers this code too. Names of code that is only in the
demos were made up here. The file names of the disc are Square's own.

A few variables are never read, so their names (`g_MenuGridSize`, `g_FormWork`, `s_MovieWork0`) are only guesses
from the data and the neighbours. Members of the game's own structures called `pad`, `unused` or `reserved`
have no use: some are cleared or copied, but no code does anything with the value. The `pad` of Sony's vectors
(`SVECTOR`, `VECTOR`) is different: many effects and the chocobo race keep a value of their own in it.
