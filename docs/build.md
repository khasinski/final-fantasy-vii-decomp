# Building and testing

[Project overview](../README.md) · [Retail images](#disc-1-of-the-releases) · [Gameplay tests](#gameplay-tests) · [Matching reference](matching.md)

Run commands from the repository root. Start with one demo if you only have its disc.
The retail builds also need PREVIEWS. The complete gameplay suite needs both demos, all eight
retail Disc 1 images and Clang on your `PATH`.

## Setup

Needs Python 3, a C compiler, a GNU `cpp` and `mipsel-linux-gnu` binutils (Homebrew, or Debian
`binutils-mipsel-linux-gnu`). `tools/scripts/setup_linker.sh` builds bare-metal GNU `ld` instead (while `as`,
`objcopy`, `objdump` and `nm` still come from cross binutils).

```sh
make setup   # .venv with splat, gcc 2.7.2 and 2.6.3, maspsx, tools/str
```

Put each demo BIN/CUE under `disc/`. Use the disc name below for both the directory and the BIN filename. For example, the SAMPLER image goes at
`disc/Final Fantasy VII (USA) (Interactive Sampler CD)/Final Fantasy VII (USA) (Interactive Sampler CD).bin`.

| `VERSION` | Disc | Executable | SHA-1 |
|---|---|---|---|
| `SAMPLER` | Final Fantasy VII (USA) (Interactive Sampler CD) | `FF7/PSX.EXE` | `56563720fae41d9c87ffa35e13a0ab7820f558c3` |
| `PREVIEWS` | Final Fantasy VII (USA) (Square Soft on PlayStation Previews) | `FF7.EXE` | `a56584cc5580d18c2f4d4a45852b50406ef64c51` |

```sh
make VERSION=PREVIEWS extract                      # disc -> disc/extracted/, assets/PREVIEWS/main.exe
make VERSION=PREVIEWS overlay-configs              # unpack the overlays into original/
make VERSION=SAMPLER extract overlay-configs       # same for the Sampler disc (needed for verify-all)
make VERSION=PREVIEWS check                        # build the executable and compare it
make VERSION=PREVIEWS OVERLAY=battle overlay-check # one overlay
make VERSION=PREVIEWS verify                       # the executable and every overlay
make verify-all                                    # both demos, including overlays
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
together and compares their SHA-1, [see below](matching.md#whole-modules). The only code that the build takes from the disc is
Sony's assembly in the PsyQ library; [sdk-sources.md](sdk-sources.md) says where its C is from. The Spanish
releases have the same code and differ in `INIT/KERNEL.BIN`. The [disc checklist](disc-wishlist.md) lists all
known discs, and the [regional report](regions.html#code) shows the differences between the releases.

Some functions of the submarine game match only with inline assembly or fixed registers: `SubDrawColumns` and
`SubDrawSeaFloor` load some values through the macros of `loads.h`, `SubDrawMines` keeps a register free in
`gte_ldlight`, and `SubSeaSplit`, `SubRotPlayer` and `SubLengthXZ` tie variables to registers. The reasons are in the
sources and in [docs/submar-exceptions.md](submar-exceptions.md).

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
make VERSION=USA discover                         # search for the addresses again, see matching.md
make -j4 verify-retail                            # verify all eight releases and write the HTML report
.venv/bin/python tools/scripts/hasm.py --control   # no compiled function has the signs of handwritten assembly, see hasm.md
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
comparison](regions.html#poses-comparison). `tools/scripts/snow_poses.py` checks the
dispatch tables and direct calls against the linked symbols, counts every static
SetPose operand and compares the 116-byte records. The counts do not establish
runtime reachability. Later SNOBO2 modules use a separate script layout.

## Additional discs

Put the raw data tracks in separate directories under `disc/`. The tools read the boot filename
and the on-disc markers. They ignore the directory names. The audio track of Perfect Guide
is unnecessary for these tests.

```sh
make compare-discs                   # compare available Disc 2 and 3 images against their Disc 1
make stage-report                    # compare STAGE32 on all three original Japanese discs
make verify-extra PROFILES=GUIDE      # Japan International Disc 4 only
make test-guide                      # run the guide routines with original data
make guide-report                    # generate docs/local/perfect-guide.html
make verify-extra PROFILES="USA JP_INT PAL"  # all three supported Disc 3 overlays
make test-snova                      # run camera and buffer tests on all three releases
```

With all four extra builds available, `make verify-extra` checks them together. The Disc 3 builds
require continuous coverage of the entire Super Nova code range. The Guide build rejects
gaps between startup and the file table. Extract both demos to verify all SDK assembly
identities. Without them, the report lists the bytes pending comparison. See [the cross-disc measurements](cross-disc.md)
and [Perfect Guide](perfect-guide.md) for what each check covers.

## Gameplay tests

After setup, put the demo and retail images in place as described above. Run the following from the
repository root to build the images and test all ten profiles. The loop stops at the first failed link.

```sh
(
    set -e
    make verify-all
    for version in USA JP JP_INT PAL PAL_FR PAL_DE PAL_ES PAL_ES_REV1; do
        make VERSION="$version" link
    done
    make test-mechanics
)
```

`make verify-retail` checks the object code at the addresses in the maps and writes the regional report.
The gameplay tests also need the linked modules. If you already ran `make verify-retail`, you can use
`.venv/bin/python tools/scripts/retail_link.py USA` for each release in the loop, replacing `USA` with its profile.
After editing C, rebuild the affected profiles before running the tests again.

The [test harness](../tools/scripts/ps1_test.py) loads PS1 instructions and symbols into fresh RAM for each test.
Clang supplies the target record layouts. Tests provide synthetic inputs and replace selected BIOS, drive,
rendering or sound calls. A forced edge case shows how the code handles that state, even if ordinary play
cannot reach it.

For a smaller run, call one script with `.venv/bin/python tools/scripts/test_systems.py -v`, substituting
a filename from the table. Individual suites skip profiles with missing main images.

| Suite | What it exercises |
|---|---|
| [test_mechanics.py](../tools/scripts/test_mechanics.py) | Camera tracks, Knights of the Round, party growth, rewards, dialogue, encounters and the snowboard ghost |
| [test_battle_rules.py](../tools/scripts/test_battle_rules.py) | Damage, counters, AI and WORLD transitions |
| [test_equipment.py](../tools/scripts/test_equipment.py) | Equipment stats, linked materia and inventory reservations |
| [test_turns.py](../tools/scripts/test_turns.py) | Spell charges, queued commands and pre-action AI |
| [test_systems.py](../tools/scripts/test_systems.py) | Shops, full card saves and previews, CD seeks and FIELD and WORLD encounters |
| [test_minigames.py](../tools/scripts/test_minigames.py) | Chocobo racing, Highway, Fort Condor and snowboard scoring |
| [test_sampler_damage.py](../tools/scripts/test_sampler_damage.py) | SAMPLER hit rolls, critical hits and damage |

For a disc-free check of the interpreter itself, run `.venv/bin/python tools/scripts/test_ps1.py`.
