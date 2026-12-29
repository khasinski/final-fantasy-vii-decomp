# Coverage

Written by `make coverage` from the results of `make verify-all` and `make verify-retail`. All sizes are in bytes.

The game executable and every unpacked code overlay match byte for byte in both demos and all eight retail
builds. We count each retail release once, using [Disc 1 as the reference](disc-wishlist.md#retail-discs).
The comparison excludes movies, sound, field maps, text and other disc assets.
Two later programs are tracked separately and excluded from these totals.
[Super Nova on Disc 3](cross-disc.md) matches all 43,376 code bytes on each of three releases.
[Perfect Guide on Disc 4](perfect-guide.md) is a partial build.

## Code

Across these builds, C accounts for **27,851,508 of 28,172,196 game code bytes (98.86%)**.
Assembly accounts for 320,688 bytes. Excluding the entire C functions with exceptions
leaves 98.29% in plain C, a gap of 482,212 bytes. The SDK separately uses
148,692 bytes of code from the discs.

These totals count linked copies. The same [model renderer](../src/common/field/field_model_draw.s)
appears in FIELD, WORLD, CHOCOBO and HIGHWAY in each retail build. A single source change can
therefore affect several rows and several modules per row.

| Version | Game, C | with exceptions | Game, assembly | C | C without exceptions | Sony, C | Sony, from the disc |
|---|---:|---:|---:|---:|---:|---:|---:|
| `SAMPLER` | 355,976 | 0 | 15,644 | 95.79% | 95.79% | 58,632 | 21,448 |
| `PREVIEWS` | 837,776 | 9,960 | 15,796 | 98.15% | 96.98% | 62,392 | 14,300 |
| `USA` | 3,347,036 | 18,752 | 36,156 | 98.93% | 98.38% | 62,268 | 14,120 |
| `JP` | 3,249,484 | 20,300 | 36,156 | 98.90% | 98.28% | 62,268 | 14,104 |
| `JP_INT` | 3,309,216 | 18,752 | 36,156 | 98.92% | 98.36% | 62,268 | 14,120 |
| `PAL` | 3,348,024 | 18,752 | 36,156 | 98.93% | 98.38% | 62,268 | 14,120 |
| `PAL_FR` | 3,350,916 | 18,752 | 36,156 | 98.93% | 98.38% | 62,268 | 14,120 |
| `PAL_DE` | 3,351,064 | 18,752 | 36,156 | 98.93% | 98.38% | 62,268 | 14,120 |
| `PAL_ES` | 3,351,008 | 18,752 | 36,156 | 98.93% | 98.38% | 62,268 | 14,120 |
| `PAL_ES_REV1` | 3,351,008 | 18,752 | 36,156 | 98.93% | 98.38% | 62,268 | 14,120 |

- **Game, C**: functions of Square's code that are compiled from C.
- **with exceptions**: how much of it is in functions that name registers or have assembly of their own. There are
  9, two in the field module and seven in the submarine battle, see
  [submar-exceptions.md](submar-exceptions.md) and [remaining-workarounds.md](remaining-workarounds.md). The whole
  function counts, also when it is about one instruction.
- **Game, assembly**: the `.s` files of `src/`. Most were certainly written in assembly, the field model functions are
  compiler output that was changed by hand.
- **C** and **C without exceptions**: the share in the code of the game, C and assembly together. Sony's library is in
  neither part of these fractions.
- **Sony, C**: functions of the PsyQ library that are compiled from C, see [sdk-sources.md](sdk-sources.md).
- **Sony, from the disc**: the rest of the library. It is not in the repository, the build takes it from the disc. In
  the releases and in `PREVIEWS` that is Sony's assembly; in `SAMPLER` also C of older versions.

So the code of the game is complete, in the sense that all of it has a source here, but not all of it is C.

## Files of the releases

| Version | All files | Code | Game data | Sony data | Disc contents | Buffers | Zeros | Alignment | Other |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `USA` | 48,661,927 | 3,459,580 | 523,216 | 102,998 | 24,403,753 | 234,932 | 19,934,605 | 162 | 2,681 |
| `JP` | 47,247,071 | 3,362,012 | 475,341 | 102,998 | 23,721,829 | 103,860 | 19,478,340 | 145 | 2,546 |
| `JP_INT` | 48,599,523 | 3,421,760 | 514,596 | 102,998 | 24,403,753 | 234,932 | 19,918,662 | 150 | 2,672 |
| `PAL` | 48,663,423 | 3,460,568 | 523,424 | 102,998 | 24,403,753 | 234,932 | 19,934,920 | 154 | 2,674 |
| `PAL_FR` | 48,716,015 | 3,463,460 | 529,834 | 102,998 | 24,403,753 | 234,932 | 19,978,206 | 156 | 2,676 |
| `PAL_DE` | 48,712,023 | 3,463,608 | 525,634 | 102,998 | 24,403,753 | 234,932 | 19,978,270 | 152 | 2,676 |
| `PAL_ES` | 48,730,483 | 3,463,552 | 527,752 | 102,998 | 24,403,753 | 234,932 | 19,994,666 | 154 | 2,676 |
| `PAL_ES_REV1` | 48,730,483 | 3,463,552 | 527,752 | 102,998 | 24,403,753 | 234,932 | 19,994,666 | 154 | 2,676 |

- **Code** is the sum of the code above. Each other byte is in exactly one of the columns behind it.
- **Game data**, **Sony data**: tables and variables with a value, written in C.
- **Disc contents**: textures, models, animations and the like. They are not in the repository: the C has the type and
  the place, the build extracts the contents. They match by definition and prove nothing.
- **Buffers**: zeros behind a picture in a larger array.
- **Zeros**: variables without a value.
- **Alignment**: padding, some of it with garbage of Sony's assembler.
- **Other**: the header of the executable (2,048 bytes), strings of Sony's library, the jump tables of the shared battle
  effects, which are compiled and compared but not counted, and a few bytes of garbage at the end of files.
