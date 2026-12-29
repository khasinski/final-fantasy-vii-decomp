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
| three or more of `$t0`–`$t7` in a leaf that uses `$v0` only to return an argument | the [matrix routines](#scalematrix-transposematrix-and-transmatrix) skip `$v1`, `$a2` and `$a3` |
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

The [Perfect Guide map](../configs/GUIDE/main.json) records the ranges and evidence for SDK procedures
classified as handwritten assembly. It contains no Sony instructions. `make verify-extra PROFILES=GUIDE`
[checks the ranges](../tools/scripts/guide_hasm.py) on Disc 4 and reports their size separately from matching C.
Ranges must be disjoint from one another and from verified C and data. A range must end with a return,
reach the next procedure or stop at the SN entry point's final break. The verifier checks the instruction patterns and one source of identification
for each range.

| `identity` | What is compared |
|---|---|
| `demo PREVIEWS`, `demo SAMPLER:Name` | instructions of a named demo procedure, ignoring jump targets and relocated RAM addresses |
| `slot 0x800BA1xx` | the entry in the table of polygon routines. It has eight entries for each kind of polygon, in the order lit, lit with fog, unlit, the same three with division, colored, colored with division |
| `call` | a symbol at the stated address and a direct `jal` to that address from verified C |
| `into Name` | an alternate entry immediately before the named RCpoly routine called by verified C |

`signs` counts the instructions of the table above, by their names in [hasm.py](../tools/scripts/hasm.py). Five more
are only valid together with an identity, because C can have them from inline assembly: `gte` (GTE instructions),
`syscall`, `bios` with the vector and number of the BIOS function, `host` with the number of an
[SN debugger call](#sn-debugger-calls) and `pad_slot` with a [pad jump address](#pad-driver-jumps).

If a required demo is absent from `assets/`, the verifier reports the pending comparisons and excludes
those entries from the verified assembly total. The C count is independent of demo availability.
Procedures without both kinds of evidence stay unclassified.

### SN startup

The [SAMPLER](../configs/SAMPLER/main.yaml) and [PREVIEWS](../configs/PREVIEWS/main.yaml)
maps group the runtime stub, entry point and memory size table in the same 196-byte SN object.
All three parts match the Guide after relocation. The verifier uses SAMPLER's named symbols.

* The eight-byte `GuideRuntimeInit` at `0x80018B94` corresponds to the demo's *\_\_main*.
  The `sn_stub` sign requires a direct call from matched C and a return with an empty delay
  slot immediately before the entry point.
* The 172 bytes starting at the executable's entry point `0x80018B9C` correspond to
  *\_\_SN\_ENTRY\_POINT*. The code saves `$ra` outside the stack, uses a trapping add and
  ends with `break 1`. The verifier checks the relocated addresses and both call targets.
* Four words at `0x80018C48` each hold `0x00200000`. They count as embedded data.

The R3000 test starts at the address in the disc header and stops at `GuideMain`.
It checks the cleared memory and both boundaries, saved return address, stack and global
pointers, and the heap arguments.

### Pad driver jumps

The PsyQ 4.0 map in `psyz/decomp/symbols.400.txt` places the SDK symbols *EnablePAD*, *DisablePAD*
and *_patch_pad* at `0x800010B0`, `0x800010C4` and `0x800010D8`. The corresponding
`psyz/decomp/splat400.yaml` groups them in `libapi/patch` through offset `0x1140` exclusive.
The Guide has the same layout. `GuideEnablePadIrq` and `GuideDisablePadIrq` each occupy 20 bytes
at `0x80053700` and `0x80053714` respectively. `GuidePatchPadDriver` occupies 104 bytes at `0x80053728`.

The two jumps depend on the assembly evidence for the entire object. The last routine saves
`$ra` outside the stack and uses trapping adds to compute the two BIOS targets at offsets
`0x884` and `0x894`. It stores them at `0x800BBA28` and `0x800BBA2C`. The verifier checks the
stores against the slots loaded by the jumps, the relative positions and sizes of all three
routines, and direct calls from [the pad driver](../src/GUIDE/pad_driver.c). The R3000 test
runs the patch with a simulated BIOS table and follows both jumps to distinct targets.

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

### ScaleMatrix, TransposeMatrix and TransMatrix

The Guide procedures at `0x8004D320` (292 bytes), `0x8004D680` (80) and `0x8005EDD0` (36)
match the named procedures in both SAMPLER and PREVIEWS byte for byte. All three are leaf
functions. They use three to six temporary registers while leaving `$v1`, `$a2` and `$a3`
unused. Their only use of `$v0` is to copy the output pointer from `$a0` or `$a1`.

The verifier calls this pattern `no_v1`. A Guide entry with this sign needs a named demo
counterpart. When it is the only sign, the verifier compares every word with SAMPLER
without masking addresses. The two rotation routines also show the redundant branches above.

An independent scan of the demos, retail releases, SDK, Guide and Super Nova found 10,886
distinct instruction sequences in 18,061 compiled C functions. Of these sequences, 2,226
use at least one of `$t0`–`$t7`. None uses three while leaving `$v1` free. This observation
applies only to the compiler output in these builds.

### SN debugger calls

Five procedures send file requests to the development PC. Each uses one `break` instruction.
[Section 8 of the nugget monitor protocol](https://github.com/pcsx-redux/nugget/blob/main/monitor/PROTOCOL.md#8-pcdrv-and-exit)
lists the PCDRV request numbers, arguments and results. The Guide's C function `GuideReadBlock` splits
reads into chunks of up to 32 KiB. Only the single-request wrapper counts as handwritten assembly.

| Procedure | Address | Bytes | `break` | SN function | Called by matched C |
|---|---|---:|---|---|---|
| `GuideHostRead` | `0x800575C0` | 24 | `0x105` | the request inside `PCread` | [file_block.c](../src/GUIDE/file_block.c) |
| `GuideHostOpen` | `0x80057F80` | 32 | `0x103` | `PCopen` | [file_source.c](../src/GUIDE/file_source.c), `file_wait.c`, `file_whole.c` |
| `GuideHostClose` | `0x80057FA0` | 16 | `0x104` | `PCclose` | the same three |
| `GuideHostSeek` | `0x80057FB0` | 36 | `0x107` | `PClseek` | the same three |
| `GuideInitHost` | `0x80057FD4` | 12 | `0x101` | `PCinit` | `file_source.c` |

The compiler also emits `break` instructions for division checks. A scan of the text sections of
3,232 distinct C objects across the demos, retail releases, Guide and Super Nova found only the
division codes `0x1C00` and `0x1800`.
The verifier requires a direct call from matched C, the argument moves in order and the request
number for that specific wrapper. Open, read and seek return `v1` on success and −1 on error.
Init and close return directly. The verifier checks both paths through the final delay slot.

### SetIR0 and SetData32

The PsyQ 4.0 symbol map (`psyz/decomp/symbols.400.txt`, MIT) lists ten consecutive procedures
from `SetIR123` through `SetDQB`. The next symbol at `0x800871A0` marks the end of the 172-byte block.
All ten addresses line up in the Guide (subtract `0x39B90`) and PREVIEWS (subtract `0x4BDA4`).
The entire block is byte-identical across the two executables. Each of the two 12-byte routines
below transfers its argument to a GTE data register. The SDK calls the register 30 setter `SetData32`.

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
