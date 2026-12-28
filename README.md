# ff7-demos-decomp

The C code of Final Fantasy VII for the PlayStation: the two American demos and disc 1 of all eight releases. It builds
the original executables and overlays, byte for byte. [docs/coverage.md](docs/coverage.md) has the figures: how much of
the code is C, what is still assembly, and what comes from the disc.

This repository is source-only. It contains no disc images, extracted game files, SDK libraries or compiler
binaries.

The demos:

| `VERSION` | Disc | Executable | SHA-1 |
|---|---|---|---|
| `SAMPLER` | Final Fantasy VII (USA) (Interactive Sampler CD) | `FF7/PSX.EXE` | `56563720fae41d9c87ffa35e13a0ab7820f558c3` |
| `PREVIEWS` | Final Fantasy VII (USA) (Square Soft on PlayStation Previews) | `FF7.EXE` | `a56584cc5580d18c2f4d4a45852b50406ef64c51` |

The boot executables of the discs (`SCUS_949.61`, `STARTUP/SCUS_941.79`) are the menus of the demo discs, not
FF7 itself, and are not covered.

The releases are `USA`, `JP`, `JP_INT` (International), `PAL` (English), `PAL_FR`, `PAL_DE`, `PAL_ES` and `PAL_ES_REV1`,
see [Disc 1 of the releases](#disc-1-of-the-releases). Discs 2 and 3 are not covered.

See [battle rules and original bugs](docs/battle-rules.md) for tested differences between versions.

## What is C and what is not

Nearly all of the game is C. Still assembly in the demos:

- 18 functions of each demo and the LZSS extractor (`main/lzss.s`): the GTE render loops of battle and field,
  the small helpers next to them, a memory copy, the lookup of a sprite frame in `PREVIEWS`, a run of `nop`s that
  empties the instruction cache. Most were certainly written in assembly: they use instructions the compiler never
  emits, keep variables among the code, or leave wait slots empty that it would fill. The field model functions began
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

## Finding a function or a field

Run `make source-index` and open `docs/local/sources.html` in a browser. It works offline and needs no disc.
Search by symbol, filename or module. The browser also finds functions by the path of a declaring header.
Choose a mechanic for a suggested reading order across files. For example, **Joining the party** leads from
`JoinParty` to the growth routines shared with BATRES. **Battle rewards and Limits** lets you compare the
two versions of `SysResultsExpUpdate`. The [worked examples](docs/layouts.md#following-a-level-up) use the
same names as the source index.
Select a function to see its prototypes in direct and indirect includes or list the functions of its source in
line order. Try `BattleUnit.curHP` in SAMPLER and PREVIEWS, or
`ACTION_EFFECT_POWER_FROM_AP` and the files that use it. The terminal version prints paths with line numbers.

```sh
.venv/bin/python tools/scripts/source_index.py BattleUnit.curHP
.venv/bin/python tools/scripts/source_index.py -v JP BattleSetPowerFromWeaponMateriaAp
make check-layouts
```

The index follows the demo source directories, retail maps and literal includes. It lists C function definitions,
named records and enums, the checked fields, macros and assembly labels. The profile filter narrows the **files**
to a build. It still shows both sides of conditional code. A use means a file mentions that identifier, even
if the same spelling names a different object in another overlay. The index reads source text directly. It
does not expand macros, resolve indirect calls or enumerate anonymous enums. Use the linker map to check which
definition was built.

## Layout

- `src/<VERSION>/main/`: the executable. `globals.c` holds the variables that several files share.
- `src/<VERSION>/overlays/<name>/`: sources specific to a demo. Both demos have field, battle, brom and magic
  effects. PREVIEWS builds battle and field from the shared directories and adds menus, batini,
  batres, dschange and ending.
- `src/common/field/`: field code for PREVIEWS and all releases. [Field scripts](src/common/field/field_opcodes.c)
  use [the same operand decoding](include/field_script.h) as SAMPLER. [The world map](src/retail/world/world_dialog.c)
  also uses the field dialog code with a single window.
- `src/common/battle/`: the shared BATTLE sources of PREVIEWS and all eight releases.
  Start in [battle.c](src/common/battle/battle.c) for the frame loop, [battle_turn.c](src/common/battle/battle_turn.c)
  for actions, damage and AI, or [battle_queue.c](src/common/battle/battle_queue.c) for the actions on screen.
  [Version switches](src/common/battle/battle_version.h) and [record layouts](docs/layouts.md) explain the differences.
  SAMPLER has its own battle module and shares the animation reader and movement callbacks. The releases
  use [their own assembly file](src/retail/battle/battle_draw2.s) for effect models at different addresses.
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

## Setup

Needs Python 3, a C compiler, a GNU `cpp` and `mipsel-linux-gnu` binutils (Homebrew, or Debian
`binutils-mipsel-linux-gnu`). `tools/scripts/setup_linker.sh` builds bare-metal GNU `ld` instead (while `as`,
`objcopy`, `objdump` and `nm` still come from cross binutils).

```sh
make setup   # .venv with splat, gcc 2.7.2 and 2.6.3, maspsx, tools/str
```

Put the disc images (bin/cue) under `disc/`, named as in the table, e.g.
`disc/Final Fantasy VII (USA) (Interactive Sampler CD)/Final Fantasy VII (USA) (Interactive Sampler CD).bin`.

```sh
make VERSION=PREVIEWS extract                      # disc -> disc/extracted/, assets/PREVIEWS/main.exe
make VERSION=PREVIEWS overlay-configs              # unpack the overlays into original/
make VERSION=SAMPLER extract overlay-configs       # same for the Sampler disc (needed for verify-all)
make VERSION=PREVIEWS check                        # build the executable and compare it
make VERSION=PREVIEWS OVERLAY=battle overlay-check # one overlay
make VERSION=PREVIEWS verify                       # the executable and every overlay
make verify-all                                    # both versions
.venv/bin/python tools/scripts/test_mechanics.py    # run examples on the linked PS1 code with Clang on PATH
.venv/bin/python tools/scripts/test_battle_rules.py # check battle and WORLD behavior across versions
.venv/bin/python tools/scripts/test_equipment.py    # check character stats, linked materia and battle inventory
.venv/bin/python tools/scripts/test_turns.py        # trace spell charges, queued commands and pre-action AI
make VERSION=PREVIEWS diff FUNC=SysKernTextInit    # one function of the executable, instruction by instruction
make check-file FILE=src/PREVIEWS/main/akao.c      # every function of a file, the static ones too; D=-d shows them
make lint                                          # rules for names, types and headers, unexplained workarounds, outdated texts
make format FILE=src/...                           # clang-format; without FILE all sources, format-check only lists them
```

The files of a demo are split, and their textures and models extracted to `assets/`, before the first build and after a
change to `configs/<VERSION>/`. If the compiler still misses an `.inc` file, `make VERSION=PREVIEWS OVERLAY=battle
overlay-split` does it for one overlay, and `make VERSION=PREVIEWS split` for the executable.

`make format` leaves the layout of tables alone. Compare the bytes again after it.

## Disc 1 of the releases

All eight releases build completely: the executable and every overlay, 312 files in the first Japanese release and 318
in each of the others. `verify` compiles every source file and compares it at its address, `link` puts whole modules
together and compares their SHA-1, [see below](#whole-modules). The only code that the build takes from the disc is
Sony's assembly in the PsyQ library; [sdk-sources.md](docs/sdk-sources.md) says where its C is from. The Spanish
releases have the same code and differ in `INIT/KERNEL.BIN`. The [disc checklist](docs/disc-wishlist.md) lists all
known discs, and the [regional report](docs/regions.html#kod) (in Polish) shows the differences between the releases.

Some functions of the submarine game match only with inline assembly or fixed registers: `SubDrawColumns` and
`SubDrawSeaFloor` load some values through the macros of `loads.h`, `SubDrawMines` keeps a register free in
`gte_ldlight`, and `SubSeaSplit`, `SubRotPlayer` and `SubLengthXZ` tie variables to registers. The reasons are in the
sources and in [docs/submar-exceptions.md](docs/submar-exceptions.md).

The inputs are the local Disc 1 BINs, the Previews demo and the toolchain. Some shared sources include textures and
models of the Previews battle and menu modules. The build needs nothing else. Only `check_retail_names.py` and
`test_retail_externals.py` read the symbol list of
[Xeeynamo/ff7-decomp](https://github.com/Xeeynamo/ff7-decomp/tree/33ce78c94021b2e1705785347da58a2ca30ba705);
for them, put a checkout of commit `33ce78c94021b2e1705785347da58a2ca30ba705` (AGPL-3.0) at `reference/ff7-decomp`.

Do the [setup](#setup) first. Put the raw Disc 1 image (`.bin`, MODE2/2352) of each release anywhere under `disc/`.
Its file name does not matter, the release is recognised by the content.

```sh
make VERSION=PREVIEWS verify                      # some shared sources take textures from this demo
.venv/bin/python tools/scripts/retail.py status   # which releases were found under disc/
make VERSION=USA extract                          # disc -> assets/USA, original/USA, build/USA/disc.json
make VERSION=USA verify                           # build and compare at the addresses of configs/retail/USA.json
make VERSION=USA link                             # verify, then link whole modules and compare them
make VERSION=USA split                            # raw disassembly of every module in asm/USA, to read
make VERSION=USA discover                         # search for the addresses again, see "Extending a map"
make -j4 verify-retail                            # verify all eight releases and write the HTML report
make coverage                                     # write docs/coverage.md, after verify-all and verify-retail
.venv/bin/python tools/scripts/test_retail.py     # tests of these tools, no disc needed; also test_format.py, test_docs.py
.venv/bin/python tools/scripts/region_visuals.py
.venv/bin/python tools/scripts/spain_revision.py
```

`verify` and `discover` extract the disc themselves. For one profile you can pass `DISC_BIN=/path/to/disc.bin` to
make. The multi-profile target looks under `disc/`. The gallery generator reads all eight first discs and
writes local PNGs under `docs/local/`. The USA tunnel preview uses zeroes for missing
texture bytes in the decoded stream.

With all eight verified profiles, the report also checks the [snowboard pose
comparison](docs/regions.html#pozy). `tools/scripts/snow_poses.py` checks the
dispatch tables and direct calls against the linked symbols, counts every static
SetPose operand and compares the 116-byte records. The counts do not establish
runtime reachability. Later SNOBO2 modules use a separate script layout.

### Shared battle effects

The [MAGIC comparison](docs/regions.html#efekty) covers shared code in
`src/retail/magic/`. Each line in `configs/retail/effects.txt` names a disc file
without its extension and the source stems to test in that overlay. Discovery
accepts complete object sections only. Each profile compiles a source once and
links a separate ELF per overlay under `build/<VERSION>/effects/`. The map stores
private buffer addresses, callbacks and section locations in `effects`.
Engine and SDK addresses come from unambiguous symbols in verified units or from
`configs/retail/externals.json`. Conflicting addresses are excluded. After
`make verify-retail`, run `.venv/bin/python tools/scripts/test_retail_externals.py`
to check the separate address list against all eight local discs. The test starts
from the US symbols in the reference checkout, checks SDK operations, locates each
body uniquely and checks the relocated calls to the draw command helpers. It
also relinks the hand-written BATTLE effect renderer and checks the linked
BATTLE symbols used by MAGIC. Neither SDK bodies nor assembly add to the C total.

The camera script check also links and compares the two jump tables.
Their data bytes are excluded from the code total.

With all profiles available, the report compares complete function bodies as byte
strings, both before and after relocation. Different addresses can yield distinct
linked bodies from the same C function. The net linked metric also excludes bodies
present elsewhere in the verified retail code.

The [camera comparison](docs/regions.html#kamery) shows how the command set
varies by overlay. LAMU ends at opcode 7. ALEX, DEBUCHO, GOSPEL, ODIN1, ODIN2
and TUPON use opcode 8 to release a camera vector. KNIGHTS inserts two arcs
at 6 and 7, moving attach, detach, projection and release to 8–11. The other
matched scripts use 8 for projection and 9 for release. See the `script_*.c` wrappers for the
per-effect options. IFLEET and SIVA each use the same C logic across regions
with different PSYQ assembler versions. CATASTRO and ODIN1 use a signed pass
count and an independent blend weight in `ease_signed.c`.

The [card timeline](docs/regions.html#karty) follows the controller in
`card_motion.c`. Its three drawing tasks each run on their own frame counter.
For weapons, a single translation unit covers a consecutive group of entry
points. This lets discovery distinguish the wrappers even when they differ
only in resource addresses. GATTAI is a complete 448-byte overlay with two
functions. The JP build resolves its scale callback from the function symbol
inside the linked BATTLE unit. The other builds also have a named relocation.

The sprite verifier checks the animation pointer stored in each matched
impact or drift descriptor against the animation header used for the frame
limit. Those header and descriptor bytes are excluded from code coverage.

### Extending a map

1. Add the file to its list in `configs/retail/`:

   | What | Where the file goes | List |
   |---|---|---|
   | C shared by the demo and releases | `src/common/<module>/<name>.c` | `sources.txt` and the demo overlay config |
   | C of a module | `src/retail/<module>/<name>.c` | `sources.txt`: the path |
   | C of a battle effect | `src/retail/magic/<name>.c` | `effects.txt`: `<name>` in the row of every overlay that has it |
   | Initialized data | the C file that defines it | `data.txt`: the path, also if it is in `sources.txt` already |
   | Handwritten assembly | `src/retail/<module>/<name>.s` | `assembly.txt`: the path |
   | Textures, models and the like | an `#include` in the C file that defines the variable | `assets.txt`: a row with its place, see [below](#extracted-content) |

   `<module>` is the name of the overlay in small letters, `main` for the executable. The first line of a C file has
   the `//!` options of its [compiler](#compiler). The retail build defines `RETAIL_<VERSION>` for
   every source, even one shared with PREVIEWS. [release.h](include/PREVIEWS/release.h) uses it to select
   the sizes of records and buffers. A demo selects the shared directory with `src_path` in its overlay YAML.
2. Run `make VERSION=USA discover`. It writes `build/USA/candidate.json`, the new map, and `build/USA/discovery.json`,
   what matched where. Check that the new file is there, the placement of each new range, the inferred symbols and
   the existing coverage. A file that is missing did not match. Discovery prefers complete object sections. Where a
   section differs, it looks for unique aligned ELF functions of at least 32 bytes. Both need at least 24 fixed bytes
   before relocation. An effect only matches as a complete file.
   Many files of Sony's library are too short or too similar for that search. `sources.txt` has them in the order of
   the executable, and a complete file that was not found is tried directly behind the file in front of it, or in
   front of the next one.
3. Read the lines `Contradiction in the names`: the bytes are equal, but the code uses a name for another address than
   that of its function. `.venv/bin/python tools/scripts/check_retail_names.py` compares the names with the symbols of
   the reference checkout. `.venv/bin/python tools/scripts/check_data_names.py` looks at the names in tables of
   pointers, whose bytes are equal whatever the targets are called.
   `.venv/bin/python tools/scripts/check_declarations.py -v USA` compares external function signatures, variable types and
   array lengths across each module or battle effect. Add `--strict-functions` to see the reviewed differences too.
   `make lint` runs the default check for both demos and USA.
4. After review, copy the candidate to `configs/retail/USA.json`. The two Spanish profiles use `PAL_ES.json`. Run
   `make VERSION=USA verify` for a fresh build with the saved addresses. Repeat for each affected release. Use
   `report` to update the site from verified outputs.

`verify` only checks what the map has. It lists the files that are in no map yet. After a listed file was removed, or
its functions or variables changed their sizes, it stops with the name of the file and asks for `discover`.
If a git merge stops at the maps, `python3 tools/scripts/merge_retail_maps.py` merges them key by key.

Verification checks module hashes and links with GNU ld. For partial objects it
retains the original instructions, symbols and addends, filtering out only the
relocation records for functions outside the selected group. It verifies function
boundaries, checks the linked bytes against the original and rejects overlapping
ranges. The jump tables of the matched functions have to lead to the same places,
because the instructions of a `switch` do not show a wrong case. Symbols indexed inside a complete section are searchable and their bytes
are counted once. Retail assembly uses weak function symbols to preserve named
MIPS call relocations within an object. Whole sections keep the original relative
layout. Partial groups can move callees independently, with aligned in-module
addresses that must agree across groups and with any selected definition in that
object. Other symbols may still require different placements across groups.

#### Whole modules

`make VERSION=USA link` runs `tools/scripts/retail_link.py` after `verify`. The linker gets the files of a module in
their order and works out the addresses of all code and data itself, then the SHA-1 of the result is compared. A file of
a wrong size, a function in the wrong file or a variable defined twice shows here, not in the comparison file by file.
What it still takes from elsewhere:

- bytes without a source from the disc: in the executable 103,996 for `USA`, which are Sony's assembly and tables and the
  header. The tool prints the number for each module.
- the addresses of variables without contents and of names in other modules, from the map.
- garbage that Sony's assembler left in the alignment behind short tables, see below, and in the padding between files.

Some files, like `BATTLE.X`, end before their last zeros. The zeros of the linked module behind the end of the file are
cut off.

All modules link in all eight releases. `tools/scripts/retail_link.py USA battle` links one of them and lists what is
wrong when it does not.

Two exceptions to the 32 bytes: a shorter function counts if both of its neighbours in the object are matched
with the same placement, and the empty delay slot of the last function of `BATRES.X`, which the file on the disc
does not have, is compared as zero and not counted.

#### Assembly and data

`tools/scripts/retail_data.py` relinks two more things. They are printed and stored on their own (`assembly` and
`data` in the maps and in `matched.json`) and are never part of the bytes of C code.

- `configs/retail/assembly.txt` lists handwritten `.s` modules. The assembler gets `RETAIL_<VERSION>` as a symbol.
- `configs/retail/data.txt` lists C files whose `.data`, `.rodata` and `.sdata` are compared, in order of
  preference. A variable is looked for where the matched code uses it, or next to its neighbours in the file. Names of
  other listed files help too. A table that differs in retail stays in its place in the file, in a condition or as an
  `.inc` file, because the whole module only links in the order of the disc. Pointers must agree with the
  addresses of the code, and lead to matched variables if they stay in the file. A pointer to a name that no
  matched code uses takes its address from the disc, which proves nothing about the name. Zeros only count where the
  code uses them or next to other matched contents. If no name leads to a section, its address can follow the file
  name. `JP=0x801C5724` behind it is the address in the first Japanese release, where the code in front of the data has
  another size. Several releases are separated by commas, `JP,PAL_ES=0x...`.
- Files compiled with `-G` keep small variables in `.sdata`. The code reaches them through `$gp`, whose value comes
  from the start code of the executable. A variable with several possible places is left out, and the address after a
  file name does not apply to `.sdata`.

`extract` writes `assets/<VERSION>/retail_files.h` with the sector and size of every file on that disc, for the file
tables. Sony's assembler left garbage in the padding after short tables. It is different in every release and
is not counted as data. `alignment` in `matched.json` lists it, with the zero words between files, and the build
prints how many bytes of a module are neither matched nor alignment. It also prints where the garbage is: a variable
that is too short in the source, or ends with a zero that is wrong, looks the same. Variables without a value (`.sbss`
and `.bss`) are not compared: the executable has only zeros for them, which fit any source. The build prints on its own
how many of the unmatched bytes are zeros at the end of a file.

#### Extracted content

Textures, models, poses and courses of the retail games are extracted like those of the demos, just before a module is
compiled. `configs/retail/assets.txt` lists them for all releases. Instead of one address per release, most rows name
the variable or pointer of the matched code that leads to the content; `extract_assets.py` describes the columns. The C
owns the variable with its real type and includes `<module>/<name>.inc`, in the variable of that name and only there.
Such bytes come from the disc, so they always match and prove nothing about the source. They are therefore counted on their own, as `assets` in `matched.json` and in
the output, also for the files shared with the demos, and are in no figure of code or data. Small tables that code
reads as structs, like the links between the bones in `snobo/skeletons.c`, are written in C and count as data.

The rows of the battle effects, below the last heading of the list, and `src/retail/magic_<effect>/<effect>_assets.c`
(with `_assets2.c` and so on where the data of another file lie between them) are generated: `tools/scripts/magic_assets.py build/maps --write` reads one map per release (`build/maps/USA.json` and so
on, copies of the `candidate.json` that `discover` writes). It recognizes the content by its own header where no matched
code or data lies, and names it after the variable of the code. Run it again after such a variable got another name.
Some pictures lie at the start of a larger buffer that the code fills later. There the C gives the size, and the zeros
behind the picture are counted on their own, as `buffers`.

### Remote permuting

For a prepared single-function workspace containing self-contained `base.c`,
`settings.toml` and a relocatable MIPS `target.o`, run the following command.
The second argument supplies the original file's compiler options.

```sh
PERMUTE_HOST=<ssh-host> JOBS=4 SECONDS_LIMIT=180 tools/scripts/permute_remote.sh my-function src/retail/snobo/motion.c
```

The helper uses `env.sh`, compiler and permuter under `~/$PERMUTE_DIR` (default `ff7perm`)
on the SSH host named in `PERMUTE_HOST`. Each run has a private temporary directory and low CPU priority. Review
`remote.c` and `remote.log` in the workspace before integrating a candidate.

## Text

The game has its own character set. `_S("ポーション")` is a string in it, with the `0xFF` at the end; `_SL(n,
"…")` fills up to `n` bytes with zeros and `_SF(n, "…")` with `0xFF`. `tools/str.c` replaces them before the compiler
sees the file, and has the character table: `g_ShiftJisTable` in the `savemenu` overlay lists the characters of
the font in order. Other Japanese strings are plain Shift-JIS for the compiler; the sources are UTF-8.

## Compiler

`tools/scripts/cc.sh` runs GNU cpp, `tools/str`, `iconv`, the original gcc from
[decompals/old-gcc](https://github.com/decompals/old-gcc),
[maspsx](https://github.com/mkst/maspsx) in place of Sony's assembler, and GNU as. The first line of a file has
its options:

```c
//! PSYQ=3.3 CC1=2.7.2 G=8 COMM=true
```

`PSYQ` picks gcc and the assembler version (3.3: 2.6.3/2.21, 3.5: 2.6.3/2.34, 3.6: 2.7.2/2.34, 4.0:
2.7.2/2.56), `CC1` another gcc, `G` is `-G`, and `COMM` puts variables without a value into `.comm`. The demos
were built with PsyQ 3.3; Sampler with gcc 2.6.3, Previews with 2.6.3 for some
files and 2.7.2 for others.

On arm64 Macs both old compilers crash while they print a warning or an error, so a broken file can show up as a
crash of `cc1`. Look above the crash for the line number.

Some releases, and `SAMPLER` for the files that it shares, were built with other settings. A second line with their
names, separated by commas, replaces all options for them:

```c
//! PSYQ=4.0 CC1=2.7.2 UNROLL=true
//! JP: PSYQ=3.3 CC1=2.7.2 UNROLL=true
```

Things to know when changing code that must stay identical:

- A jump table is aligned to 8 bytes from the start of its file. That is how the files of `battle` were found:
  where the alignment changes, a new file starts. Which function comes first in the new file is a guess from
  the order of the data.
- With `COMM=true`, a variable without a value gets the address that `configs/` has for its name.
- A call without a prototype passes `short` arguments differently. Where a declaration is missing, or has an
  empty `()`, the original did the same.
- Bytes between two arrays are sometimes not zero in the original. `configs/<VERSION>/overlays/padding.*.txt`
  has them.

## Names

Most names and many comments come from the decompilation of the retail game,
[Xeeynamo/ff7-decomp](https://github.com/Xeeynamo/ff7-decomp), and so does part of the C, adapted to the
demos. ff7-decomp is under the AGPL-3.0, so [that license](LICENSE) covers this code too. Names of code that is only in the
demos were made up here. The file names of the disc are Square's own.

A few variables are never read, so their names (`g_MenuGridSize`, `g_FormWork`, `s_MovieWork0`) are only guesses
from the data and the neighbours. Members of the game's own structures called `pad`, `unused` or `reserved`
have no use: some are cleared or copied, but no code does anything with the value. The `pad` of Sony's vectors
(`SVECTOR`, `VECTOR`) is different: many effects and the chocobo race keep a value of their own in it.
