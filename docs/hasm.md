# Handwritten assembly (hasm)

Some routines of the game were written in assembly. They stay in `.s` files, form segments of the type `hasm` in the
demo YAML and are listed in `configs/retail/assembly.txt` for the releases. They were never C, so
[coverage.md](coverage.md) counts them apart from it.

An `.s` file only counts as hasm with evidence. Its comment lists, function by function, what the compiler of the game
never produces. `tools/scripts/hasm.py` assembles the files and compares these comments with the code; it is part of
`make lint`. A file without the comment counts as C that is still missing.

## Signs

| Sign | Why it is not from the compiler |
|---|---|
| trapping `add`, `addi`, `sub` | gcc uses `addu`, `addiu` and `subu` for C, which has no overflow traps |
| load or GTE instruction in a delay slot | gcc never puts a load there; the GTE instructions of C are in asm statements, which it does not move either |
| register saved below `$sp` | a compiled function moves `$sp` first |
| constant built in `$at`, return through `$at` | gcc leaves `$at` to the assembler |
| address of a symbol from `lui`/`ori` | the compiler and its assembler use `lui`/`addiu` |
| `$ra` kept outside the stack | compiled functions save it in their stack frame |
| stack frame that is no multiple of 8 bytes | gcc rounds it up |
| jump written as `bgez $zero`, zero loaded with `ori` | gcc writes `j` and `move` |
| nop behind a jump that nothing reaches | gcc fills or pads only the delay slot |
| only `$t` registers, with `$v0` and `$v1` free | gcc hands out the lowest free register first |
| 16 or more `nop` in a row | nothing in C asks for them |
| variable between the functions | gcc puts variables into data sections |

`tools/scripts/hasm.py --control` looks for the same signs in the C of the game. **None of the 16,296 different compiled
functions in the builds has a single one**, while each of the 23 files has some. GTE commands without the two `nop` of
the SDK macros are no sign, because a few C functions have them, too.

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
