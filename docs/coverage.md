# Coverage

Written by `make coverage` from the results of `make verify-all` and `make verify-retail`. All sizes are in bytes.

The game executable and every unpacked code overlay match byte for byte in both demos and all eight retail
builds. We count each retail release once, using [Disc 1 as the reference](disc-wishlist.md#retail-discs).
The comparison excludes movies, sound, field maps, text and other disc assets.
Two later programs are tracked separately and excluded from these totals.
[Super Nova on Disc 3](cross-disc.md) matches all 43,376 code bytes on each of three releases.
[Perfect Guide on Disc 4](perfect-guide.md) covers the entire 378,880-byte program range.
It contains 347,836 matching C bytes, 30,552 verified assembly bytes, 44 bytes of data and 448 bytes of padding.

## Code

**C target coverage is 100.00%** (27,851,508 of 27,851,508 bytes).
The target excludes 320,688 bytes classified as handwritten or hand-edited assembly
([`hasm`](hasm.md)). The classification applies to whole files, including the field model renderer.

Across all 28,172,196 bytes of game code, **98.86%** comes from C.
Excluding the 161,524 bytes in functions with special assembly or register constraints
leaves **98.29%** in plain C (27,689,984 bytes).
The SDK separately uses 148,692 bytes of code from the discs.

These totals count linked copies. The same [model renderer](../src/common/field/field_model_draw.s)
appears in FIELD, WORLD, CHOCOBO and HIGHWAY in each retail build. A single source change can
therefore affect several rows and several modules per row.

| Version | Game, C | C remaining | C target | Game, hasm | C overall | With exceptions | Plain C overall | Sony, C | Sony, from the disc |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `SAMPLER` | 355,976 | 0 | 100.00% | 15,644 | 95.79% | 0 | 95.79% | 58,632 | 21,448 |
| `PREVIEWS` | 837,776 | 0 | 100.00% | 15,796 | 98.15% | 9,960 | 96.98% | 62,392 | 14,300 |
| `USA` | 3,347,036 | 0 | 100.00% | 36,156 | 98.93% | 18,752 | 98.38% | 62,268 | 14,120 |
| `JP` | 3,249,484 | 0 | 100.00% | 36,156 | 98.90% | 20,300 | 98.28% | 62,268 | 14,104 |
| `JP_INT` | 3,309,216 | 0 | 100.00% | 36,156 | 98.92% | 18,752 | 98.36% | 62,268 | 14,120 |
| `PAL` | 3,348,024 | 0 | 100.00% | 36,156 | 98.93% | 18,752 | 98.38% | 62,268 | 14,120 |
| `PAL_FR` | 3,350,916 | 0 | 100.00% | 36,156 | 98.93% | 18,752 | 98.38% | 62,268 | 14,120 |
| `PAL_DE` | 3,351,064 | 0 | 100.00% | 36,156 | 98.93% | 18,752 | 98.38% | 62,268 | 14,120 |
| `PAL_ES` | 3,351,008 | 0 | 100.00% | 36,156 | 98.93% | 18,752 | 98.38% | 62,268 | 14,120 |
| `PAL_ES_REV1` | 3,351,008 | 0 | 100.00% | 36,156 | 98.93% | 18,752 | 98.38% | 62,268 | 14,120 |

- **Game, C** counts linked functions compiled from C, including the ones with exceptions.
- **C remaining** counts assembly without verified evidence for `hasm`. **C target** divides Game, C
  by the sum of Game, C and C remaining.
- **Game, hasm** counts files whose instructions agree with their evidence comments.
- **C overall** and **Plain C overall** use all game code, including `hasm`, as the denominator.
- **With exceptions** is the subset of Game, C excluded from plain C. It counts whole functions.
  See [submar-exceptions.md](submar-exceptions.md) and [remaining-workarounds.md](remaining-workarounds.md).
- **Sony, C**: functions of the PsyQ library that are compiled from C, see [sdk-sources.md](sdk-sources.md).
- **Sony, from the disc**: the rest of the library. It is not in the repository, the build takes it from the disc. In
  the releases and in `PREVIEWS` that is Sony's assembly; in `SAMPLER` also C of older versions.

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
