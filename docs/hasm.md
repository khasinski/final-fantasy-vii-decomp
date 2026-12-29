# Handwritten assembly (hasm)

The project classifies handwritten and hand-edited assembly as `hasm`. Demo YAML files use
that segment type, and [the retail list](../configs/retail/assembly.txt) identifies the assembly
units in the releases. The [coverage report](coverage.md) includes those bytes in overall game
code and excludes them from the C target.

This classification is an inference about whole files. An instruction pattern alone cannot
establish which language an author used. In particular, the field model renderer shows signs
of both compilation and manual editing.

Each file lists the observed patterns by function, either directly or in the source it includes.
Both `make coverage` and `make lint` assemble the file and compare the resulting evidence
with the comment. Missing, stale or unsupported comments leave the bytes in the C target
as outstanding work and fail lint.

## Signs

| Sign | Why it stands out in these builds |
|---|---|
| trapping `add`, `addi`, `sub` | GCC uses `addu`, `addiu` and `subu` for C, which has no overflow traps |
| load or GTE instruction in a delay slot | the compiled routines leave loads out of delay slots. The compiler also leaves inline GTE commands in place |
| register saved below `$sp` | a compiled function moves `$sp` first |
| constant built in `$at`, return through `$at` | GCC leaves `$at` to the assembler |
| address of a symbol from `lui`/`ori` | the compiler and its assembler use `lui`/`addiu` |
| `$ra` kept outside the stack | compiled functions save it in their stack frame |
| stack frame that is no multiple of 8 bytes | GCC rounds it up |
| jump written as `bgez $zero`, zero loaded with `ori` | GCC writes `j` and `move` |
| redundant `bgez` after negating an angle | the target is the fallthrough address, so the branch cannot change the path |
| nop behind a jump that nothing reaches | GCC fills or pads only the delay slot |
| only `$t` registers, with `$v0` and `$v1` free | GCC hands out the lowest free register first |
| 16 or more `nop` in a row | nothing in C asks for them |
| variable between the functions | GCC puts variables into data sections |

After rebuilding both demos and all eight retail versions, run
`.venv/bin/python tools/scripts/hasm.py --control` to check the same patterns in C output.
The control found **zero occurrences in 16,296 functions** across 2,816 distinct game objects.
It deduplicates identical objects and excludes the Sony SDK. Each of the 23 assembly files
has at least one sign. We excluded GTE commands without the two `nop` instructions of the
SDK macros from the criteria because some C functions also emit them.

A few small functions have no sign of their own. They stand between the others in the same file, and
`HighwayProject3Points` and `JetProject3Points` also lie in a data section, where a compiler puts no code.

## The Perfect Guide

The [Perfect Guide map](../configs/GUIDE/main.json) records the ranges and evidence for Sony procedures
classified as handwritten assembly. It contains no Sony instructions. `make verify-extra PROFILES=GUIDE`
[checks the ranges](../tools/scripts/guide_hasm.py) on Disc 4 and reports their size separately from matching C.
Ranges must be disjoint from one another and from verified C and data. A range must end with a return
or reach the next procedure. The verifier checks the instruction patterns and one source of identification
for each range.

| `identity` | What is compared |
|---|---|
| `demo PREVIEWS`, `demo SAMPLER:Name` | instructions of a named demo procedure, ignoring jump targets and relocated RAM addresses |
| `slot 0x800BA1xx` | the entry in the table of polygon routines. It has eight entries for each kind of polygon, in the order lit, lit with fog, unlit, the same three with division, colored, colored with division |
| `call` | a symbol at the stated address and a direct `jal` to that address from verified C |
| `into Name` | an alternate entry immediately before the named RCpoly routine called by verified C |

`signs` counts the instructions of the table above, by their names in [hasm.py](../tools/scripts/hasm.py). Four more
are only valid together with an identity, because C can have them from inline assembly: `gte` (GTE instructions),
`syscall`, `bios` with the vector and number of the BIOS function, and `host` with the number of an
[SN debugger call](#sn-debugger-calls).

If a required demo is absent from `assets/`, the verifier reports the pending comparisons and excludes
those entries from the verified assembly total. The C count is independent of demo availability.
Procedures without both kinds of evidence stay unclassified. `ScaleMatrix`, `TransposeMatrix` and
`TransMatrix` agree with the demos. Their use of temporary registers alone is inconclusive because
they also use `$v0` for the return value.
The pad jumps at `0x80053700` and `0x80053714` have verified callers but no distinguishing instructions.
Their 40 bytes remain unclassified.

### Rotation matrices

The Guide's `RotMatrix` at `0x8004D6D0` and `RotMatrixYXZ` at `0x80060528` match their named
SAMPLER counterparts after relocation. Each has three instances of `angle_fallthrough`, one per axis.
After negating an angle, the code tests its sign with `bgez` and masks the same register to 12 bits
in the delay slot. Taken or untaken, the branch executes the mask and continues at PC + 8.
The first such branch in each routine is at `0x8004D6E4` and `0x8006053C`, respectively.

The Guide verifier requires this sequence to repeat and requires a demo comparison. It checks the
exact count in the map. Both 652-byte procedures count only towards assembly. The four bytes after
each return and delay slot are outside these ranges.

An independent check against both demos compared the three internal jump targets relative to
each function's start. All six table references per function resolve to the same 4,096 words
at `0x800A3A74` in GUIDE, `0x80039968` in SAMPLER and `0x8004BB04` in PREVIEWS.
The [PREVIEWS battle symbols](../configs/PREVIEWS/overlays/names.battle.txt) identify
`RotMatrixYXZ` at `0x8003BFCC`. The automated comparison uses the SAMPLER main symbols for both routines.

### SN debugger calls

Five procedures pass file requests to the PC of the developer. Each has one `break` with a number that SN's debugger
handles. The numbers and names below come from the description of the interface in
[nugget](https://github.com/pcsx-redux/nugget) (MIT, section 8 of the protocol of its monitor), not from the code of the Guide.

| Procedure | Address | Bytes | `break` | SN function | Called by matched C |
|---|---|---:|---|---|---|
| `GuideHostRead` | `0x800575C0` | 24 | `0x105` | the request inside `PCread` | [file_block.c](../src/GUIDE/file_block.c) |
| `GuideHostOpen` | `0x80057F80` | 32 | `0x103` | `PCopen` | [file_source.c](../src/GUIDE/file_source.c), `file_wait.c`, `file_whole.c` |
| `GuideHostClose` | `0x80057FA0` | 16 | `0x104` | `PCclose` | the same three |
| `GuideHostSeek` | `0x80057FB0` | 36 | `0x107` | `PClseek` | the same three |
| `GuideInitHost` | `0x80057FD4` | 12 | `0x101` | `PCinit` | `file_source.c` |

A `break` alone proves nothing: the compiler writes two behind divisions, numbered `0x1C00` and `0x1800` in the same
field. No other number occurs in 3,204 distinct compiled objects of both demos, the releases and the Guide. The verifier accepts only these numbers,
each for its own procedure, once per procedure, and in the field where SN's assembler puts them. In front of it there may
only be the moves of the arguments to the registers of the interface. A direct call from matched C is also required.

### SetIR0 and SetData32

These two 12-byte procedures write one GTE register each. Many could have the same instructions, so their names come
from their place. The PsyQ 4.0 symbol map in `psyz` (MIT) lists ten procedures from `SetIR123` to `SetDQB` without a gap.
The other eight are at the same distances in the Guide (map address minus `0x39B90`) and in PREVIEWS (minus `0x4BDA4`).
Both free places fit `SetIR0` and `SetData32` in address and size:

| Procedure | PsyQ 4.0 | Guide | PREVIEWS | GTE data register |
|---|---|---|---|---:|
| `SetIR0` | `0x80087108` | `0x8004D578` | `0x8003B364` | 8 |
| `SetData32` | `0x8008717C` | `0x8004D5EC` | `0x8003B3D8` | 30 |

### DecDCTvlcSize

The PsyQ 4.0 symbol map in `psyz` places `DecDCTvlcSize` 48 bytes before `DecDCTvlc`. Xeeynamo's USA map
identifies the same pair at `0x800425FC` and `0x8004262C`. The 12 instructions match after relocation in USA,
SAMPLER (`0x8002E4DC`), PREVIEWS (`0x800423AC`) and GUIDE (`0x80055094`). In each case the setter and decoder
reference the same limit immediately before the setter. The initial value `0x00FFFFFF` is data and is excluded
from the procedure.

## Special cases

- [The field model renderer](../src/common/field/field_model_draw.s) began as compiler output and was then changed by
  hand. The head of the file has the details.
- Assembly inside C functions is not hasm. It is written as macros with `__asm__ volatile`, like those of the SDK, and
  counts with the function. Nine functions need more than the SDK has, see
  [submar-exceptions.md](submar-exceptions.md) and [remaining-workarounds.md](remaining-workarounds.md).

After a change of an `.s` file, `tools/scripts/hasm.py --write` updates its comment. In a new file, start a comment with
`# hasm: ` and run the same command. It refuses files without any sign.
