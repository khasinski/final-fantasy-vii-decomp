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
- **Original Japan**, Disc 2. All 312 shared modules match. 3,274 files outside `MOVIE` match.

In those comparisons the only changed files outside `MOVIE` were the boot configuration
`SYSTEM.CNF`, the movie index `MINT/MOVIE_ID.BIN` and the disc marker. The marker is
`MINT/DISKNUM.CNF` in Japan International and `MINT/DISKINFO.CNF` in the other two releases.
On Japan International Disc 1 the marker also includes a Japanese tip about cleaning the CD lens
if movies skip frames. The text is absent on Discs 2 and 3.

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

## Reproduce

Place the raw tracks in `disc/` next to the corresponding Disc 1. Run
`.venv/bin/python tools/scripts/disc_compare.py` for every available pair or append
`JP_INT` to check only that release. The reader uses the boot path, marker and, for Spanish
revisions, the kernel digest. It compares SHA-256 digests of the executable and unpacked
overlays, then reports differences in the stored files separately. The output in
`build/disc-comparison.json` includes the sector and size of each added file.
The movie comparison inventories filenames only. A 2,048-byte ISO read would miss part
of the payload in XA Form 2 sectors.
