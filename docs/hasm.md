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

## Special cases

- [The field model renderer](../src/common/field/field_model_draw.s) began as compiler output and was then changed by
  hand. The head of the file has the details.
- Assembly inside C functions is not hasm. It is written as macros with `__asm__ volatile`, like those of the SDK, and
  counts with the function. Nine functions need more than the SDK has, see
  [submar-exceptions.md](submar-exceptions.md) and [remaining-workarounds.md](remaining-workarounds.md).

After a change of an `.s` file, `tools/scripts/hasm.py --write` updates its comment. In a new file, start a comment with
`# hasm: ` and run the same command. It refuses files without any sign.
