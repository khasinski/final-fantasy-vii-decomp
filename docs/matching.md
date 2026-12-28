# Matching the original binaries

[Build instructions](build.md) · [Extending a map](#extending-a-map) · [Whole modules](#whole-modules) · [Compiler options](#compiler)

## Shared battle effects

The [MAGIC comparison](regions.html#efekty) covers shared code in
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

The [camera comparison](regions.html#kamery) shows how the command set
varies by overlay. LAMU ends at opcode 7. ALEX, DEBUCHO, GOSPEL, ODIN1, ODIN2
and TUPON use opcode 8 to release a camera vector. KNIGHTS inserts two arcs
at 6 and 7, moving attach, detach, projection and release to 8–11. The other
matched scripts use 8 for projection and 9 for release. See the `script_*.c` wrappers for the
per-effect options. IFLEET and SIVA each use the same C logic across regions
with different PSYQ assembler versions. CATASTRO and ODIN1 use a signed pass
count and an independent blend weight in `ease_signed.c`.

The [card timeline](regions.html#karty) follows the controller in
`card_motion.c`. Its three drawing tasks each run on their own frame counter.
For weapons, a single translation unit covers a consecutive group of entry
points. This lets discovery distinguish the wrappers even when they differ
only in resource addresses. GATTAI is a complete 448-byte overlay with two
functions. The JP build resolves its scale callback from the function symbol
inside the linked BATTLE unit. The other builds also have a named relocation.

The sprite verifier checks the animation pointer stored in each matched
impact or drift descriptor against the animation header used for the frame
limit. Those header and descriptor bytes are excluded from code coverage.

## Extending a map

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
   every source, even one shared with PREVIEWS. [release.h](../include/PREVIEWS/release.h) uses it to select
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

### Whole modules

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

### Assembly and data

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

### Extracted content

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

## Remote permuting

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
