# What changes after Disc 1?

The first disc already includes the maps, battles and menu code needed later in the story. One
exception matters for decompilation. The international version of the final battle loads another
**executable overlay**, `SNOVA/LASBOSS3.BIN`, from Disc 3. It is separate from the two
`MAGIC/LASBOSS*.BIN` files on Disc 1. Matching the shared modules does not cover this overlay.

## Measurements

- **Japan International**, Discs 2 and 3. All 318 shared modules match Disc 1, including the
  executable under its new name. Each comparison found 3,301 identical files outside `MOVIE`.
- **English PAL**, Discs 2 and 3. The same 318 modules match their PAL reference.
  Each comparison found 3,306 identical files outside `MOVIE`.
- **Original Japan**, Discs 2 and 3. All 312 shared modules match. Outside `MOVIE`, 3,274 files
  match on Disc 2 and 3,273 on Disc 3. Neither disc adds the international Super Nova overlay.

The changes common to all these comparisons include the boot configuration
`SYSTEM.CNF`, the movie index `MINT/MOVIE_ID.BIN` and the disc marker. The marker is
`MINT/DISKNUM.CNF` in Japan International and `MINT/DISKINFO.CNF` in the other two releases.
On Japan International Disc 1 the marker also includes a Japanese tip about cleaning the CD lens
if movies skip frames. The text is absent on Discs 2 and 3.

## Two different pixels in Japan

Original Japanese Disc 3 changes one bit in `STAGE1/STAGE32.LZS` at file offset `0x280C6`.
The packed file is 197,801 bytes on all three discs. After decompression, two palette indices
change from 254 to 255 at offsets `0x2C94F` and `0x2C9E0`. The stage's TIM starts at `0x6A08`.
Its 8-bit image is 768 × 256 pixels. The two indices are on row 197 at x = 39 and 184, counting
from zero. The first is a literal. The LZSS back-reference at file offset `0x2815D` copies it
145 bytes further along the same row. The stage geometry is unchanged.

Run `make stage-report` with the three Japanese discs and open `docs/local/stage32.html`.
The [generator](../tools/scripts/stage_report.py) verifies the complete packed and unpacked
differences and the copy source before drawing the crops. Try all eight palettes. Rows 0 and 4
give different shades, rows 1 through 3 change to a transparent texel, and rows 5 through 7
map both indices to `0x8000`. These are texture comparisons. They do not establish which
palette the renderer selects for the affected polygons.

## Following Super Nova into RAM

The [magic table](../src/retail/battle/battle_magic_files.inc) requests 153 sectors at
[the start of the final battle files](../src/retail/battle/battle_files.h). On Japan International
Disc 3 the first sector is 127101. On English PAL it is 127391. Both directories give a length
of 313,116 bytes, rounded up to 153 sectors. The next 16 entries in the
[scene file table](../src/retail/battle/battle_scene_files.inc) point to `SNOVA0.LZS` through
`SNOVA15.LZS`. These 17 files are additions, with no files removed outside `MOVIE`.

The overlay loads at `0x801B0000`. It starts with camera jump tables. Entering at
`0x801B0040` dispatches to `0x801BA85C` on Japan International. The two regional files have
different hashes even though they have the same size.

The [partial build](../tools/scripts/extra_discs.py) checks the dispatch, camera script,
easing, parameter reads, spawning and [primitive buffer swap](../src/retail/magic/snova_flip.c).
The swap uses two pointers prepared by the effect. Each frame toggles the selector, and the task
ends once fewer than two tasks remain. Use `make verify-extra PROFILES="JP_INT PAL"` to check both
layouts. The rest of the attack is still under study.

### When does the camera start?

[MagicStart](../src/retail/magic/snova_start.c) records the targets and caster, saves the special flags
of all ten battle models and locks the battle menu. It registers two tasks. One swaps the
primitive pages at offsets `0x18000` and `0x1C000` from the work buffer. The other
[waits for the stage](../src/retail/magic/snova_wait.c).

While the battle is running, the waiting task compares Z rotations for stage bones 1, 2 and 3.
It uses the shorter arc on a circle of 4,096 units. A difference of exactly 256 still waits.
As soon as any pair exceeds that threshold it starts the camera, registers the timeline
at `0x801B7FF4` and releases its own slot. Pausing suspends the check. The
[R3000 tests](../tools/scripts/test_snova.py) exercise the boundary across zero on both builds.
The triple 4095, 0, 255 waits. Changing 255 to 256 triggers the handoff after unpausing.
The timeline itself has yet to be matched.

### A dedication in the overlay

On both Japan International and English PAL Disc 3, the bytes just past the end of
`MagicStart` contain a message to **ARIKO** signed **HIDEJI**. Look at file offsets
`0xA9B4` and `0xA9D8` of `SNOVA/LASBOSS3.BIN`. Neither string has a literal 32-bit pointer
to its start in either overlay. We have no evidence of an on-screen appearance.

## Reproduce

Place the raw tracks in `disc/` next to the corresponding Disc 1. Run
`.venv/bin/python tools/scripts/disc_compare.py` for every available pair or append
`JP_INT` to check only that release. The reader uses the boot path, marker and, for Spanish
revisions, the kernel digest. It compares SHA-256 digests of the executable and unpacked
overlays, then reports differences in the stored files separately. The output in
`build/disc-comparison.json` includes the sector and size of each added file.
The movie comparison inventories filenames only. A 2,048-byte ISO read would miss part
of the payload in XA Form 2 sectors.
