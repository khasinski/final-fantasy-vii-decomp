# What changes after Disc 1?

The first disc already includes the maps, battles and menu code needed later in the story. One
exception matters for decompilation. The international version of the final battle loads another
**executable overlay**, `SNOVA/LASBOSS3.BIN`, from Disc 3. It is separate from the two
`MAGIC/LASBOSS*.BIN` files on Disc 1. Matching the shared modules does not cover this overlay.

## Measurements

- **USA**, Discs 2 and 3. All 318 shared modules match Disc 1, including the executable renamed
  to `SCUS_941.64` and `SCUS_941.65`. Each disc has 3,301 identical files outside `MOVIE`.
- **Japan International**, Discs 2 and 3. All 318 shared modules match Disc 1, including the
  executable under its new name. Each comparison found 3,301 identical files outside `MOVIE`.
- **English PAL**, Discs 2 and 3. The same 318 modules match their PAL reference.
  Each comparison found 3,306 identical files outside `MOVIE`.
- **Original Japan**, Discs 2 and 3. All 312 shared modules match. Outside `MOVIE`, 3,274 files
  match on Disc 2 and 3,273 on Disc 3. Neither disc adds the international Super Nova overlay.

The changes common to all these comparisons include the boot configuration
`SYSTEM.CNF`, the movie index `MINT/MOVIE_ID.BIN` and the disc marker. The marker is
`MINT/DISKNUM.CNF` in Japan International and `MINT/DISKINFO.CNF` in the other three releases.
On Japan International Disc 1 the marker also includes a Japanese tip about cleaning the CD lens
if movies skip frames. The text is absent on Discs 2 and 3.

## Six empty sectors in the US tunnel background

On all three US discs, `FIELD/TUNNEL_6.MIM` starts at sector 126028 and occupies 86,147 bytes.
On Disc 1 (raw CRC32 `1459CBEF`), its payload at offsets `0x10000` through `0x12FFF` is all
zeros. That is six complete data sectors, 126060 through 126065. The files on Discs 2 and 3
are identical to each other. They differ from Disc 1 at 12,062 bytes, all within that span.
The same packed file as on Discs 2 and 3 appears on Disc 1 of every other retail profile here.

The [LZSS decoder](../tools/scripts/ff7_lzss.py) produces 211,351 bytes from Disc 1 and 234,012
from either later disc. The palette and texture headers agree. The texture block declares an end
at byte 234,008, beyond the Disc 1 output. The first decoded difference is at `0x25615`.
This establishes a difference in the stored field graphics. We have not established whether the
game reads the affected pixels during play.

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
[the start of the final battle files](../src/retail/battle/battle_files.h). On US and Japan International
Disc 3 the first sector is 127101. On English PAL it is 127391. All three directories give a length
of 313,116 bytes, rounded up to 153 sectors. The next 16 entries in the
[scene file table](../src/retail/battle/battle_scene_files.inc) point to `SNOVA0.LZS` through
`SNOVA15.LZS`. These 17 files are additions, with no files removed outside `MOVIE`.

The overlay loads at `0x801B0000`. It starts with camera jump tables. Entering at
`0x801B0040` dispatches to `0x801BA85C` in all three builds. The executable has a different hash
in each release. All 16 compressed scene files match across the three discs.

The [partial build](../tools/scripts/extra_discs.py) checks the dispatch, camera script,
easing, parameter reads, spawning and [primitive buffer swap](../src/retail/magic/snova_flip.c).
The swap uses two pointers prepared by the effect. Each frame toggles the selector, and the task
ends once fewer than two tasks remain. Run `make verify-extra PROFILES="USA JP_INT PAL"`.
Each build matches 68 functions covering 33,468 bytes. Between the dispatch at file offset
`0x40` and the end of `MagicStart` at `0xA9B0` (exclusive), the only remaining gap is
`MagicRunSuperNova` at `[0x7FF4, 0xA6A8)`, 9,908 bytes.
The full 313,116-byte file also contains data.

### When does the camera start?

[MagicStart](../src/retail/magic/snova_start.c) records the targets and caster, saves the special flags
of all ten battle models and locks the battle menu. It registers two tasks. One swaps the
primitive pages at offsets `0x18000` and `0x1C000` from the work buffer. The other
[waits for the stage](../src/retail/magic/snova_wait.c).

While the battle is running, the waiting task compares Z rotations for stage bones 1, 2 and 3.
It uses the shorter arc on a circle of 4,096 units. A difference of exactly 256 still waits.
As soon as any pair exceeds that threshold it starts the camera, registers the timeline
at `0x801B7FF4` and releases its own slot. Pausing suspends the check. The
[R3000 tests](../tools/scripts/test_snova.py) exercise the boundary across zero on all three builds.
The triple 4095, 0, 255 waits. Changing 255 to 256 triggers the handoff after unpausing.
The timeline itself has yet to be matched.

### The attack clock

Run `make test-snova` to trace the original timeline from the three overlays. The test loads all
16 actual scene archives into the two 128 KiB banks when the code calls the CD wait routine.
It records the child callbacks without running them and intercepts the external services. It
checks texture headers at the upload addresses. It cannot measure disc seek time or wall time.

- Step 1 requests `SNOVA0.LZS`. Step 11 waits for that file and requests `SNOVA1.LZS`.
- Step 21 seeds [200 stars](../src/retail/magic/snova_sky.c). The [sky renderer](../src/retail/magic/snova_sky_draw.c)
  reuses their positions at four quarter turns. Each style selects one of five textures and three palettes.
- Step 1648 starts the final star field and requests a one-step stage fade. On step 1678 the attack queues
  the target impacts. In the test, a mask of 5 queues actors 0 and 2.
- Step 1708 requests `SNOVA15.LZS`. Step 1717 waits for it, queues the 33rd texture upload, unlocks
  the menu and ends the task. This makes 1,718 unpaused updates counting from zero.

### How the rings break up

The [sorter](../src/retail/magic/snova_faces.c) clears the motion arrays on its first call,
then selects up to 64 faces per call by increasing squared distance from the origin. There is
a catch in the center calculation. Only the first vertex comes from the triangle. The other
two vectors come from scratchpad addresses `0x1F800008` and `0x1F800010`, without a write
by this routine. In a two-face fixture, changing just the first of those scratchpad X values
from 0 to −300 reverses the order. The effect on an actual playthrough depends on prior writes.

The [three rings](../src/retail/magic/snova_rings.c) turn by 8, 6 and 4 angle units per call,
even on pause. For 40 unpaused steps, two more faces begin moving each step, starting at
−30 depth units per step for the first pair and ending at −1,200 for the last. They continue
moving for 20 more steps. The test checks the bone rotations and face motion with the
low-level polygon renderer stubbed out.

A separate test runs both [face renderers](../src/retail/magic/snova_render.c) and checks the
packets in the ordering table. Both start drawing back faces once a triangle has positive age.
Ring faces shrink by 200 units per step from a scale of 4,096 to 296 at age 19 and disappear at
20. Other fragments keep drawing at full size. The depth cue flag selects the grey value
stored with each face instead of the model's color.

### How the fragments slow down

[Fragment motion](../src/retail/magic/snova_motion.c) uses just the first vertex of each triangle.
All three calls divide its coordinates by two. An active fragment moves by its velocity, then loses
one tenth of that velocity on each axis. Integer division rounds toward zero, so a component of
−21 becomes −19 while a component of 9 stays at 9. Inactive fragments keep their current speed.

Two [particle effects](../src/retail/magic/snova_particles.c) spawn four sprites each. The glows
appear five frames apart at heights −300, −160, −20 and 260. The last one skips a row. The streaks
appear ten frames apart. Each moves for eight updates, but they start their animation clocks at
0, 10, 20 and 30 and all finish at 50. A separate age counter controls movement.

The [counter-rotating pair](../src/retail/magic/snova_spin.c) draws twice with the same descriptor.
The first sprite uses the previous brightness. The second gets the new value. The linked test starts
at brightness 99, supplies a cosine sample of 2048 and observes 99 followed by 64 at the draw calls.

### Two ways to split a mesh

The [inner and outer layers](../src/retail/magic/snova_shatter.c) break into 320 fragments.
Frames 30 through 45 release twenty faces each, in the order chosen by the sorter. The
[shell](../src/retail/magic/snova_shell.c) releases all 320 faces on frame 50. Both paths draw
the intact mesh one last time, assign velocities and advance the new fragments in that order.
The first visible split comes one frame later. A paused frame still draws the current mesh.

The [debris emitter](../src/retail/magic/snova_debris.c) creates one piece every other
frame for 220 frames. At frame 140 it changes the spawn volume and sets the velocity multiplier
to 15/16. Each piece lives for twenty frames and becomes translucent for its final eight.
The [six-frame impact](../src/retail/magic/snova_impact.c) substitutes a white screen flash
for the second mesh. The fifth uses the full depth cue value of 4,096.

### Why the last shape never appears

The [keyframe task](../src/retail/magic/snova_keyframes.c) interpolates 624 vertices over
three frames per interval. It marks itself done at frame 20. The direct copy of the last
keyframe at frame 21 is still in the executable, but normal playback ends before it runs.

A separate [morph](../src/retail/magic/snova_morph.c) updates 1,080 vertices. From frame 70
onward it halves the remaining distance to a weight of 256. At 255 the integer step becomes
zero, so the mesh retains a small contribution from the original shape.

The [fragment task](../src/retail/magic/snova_fragments.c) gets its position and lifetime from
the current slot. For rotation it reads from the address in register `a0` plus 12, even though
the scheduler calls the task without passing an argument.

### Drawing while paused

The [white flashes](../src/retail/magic/snova_flash.c) sample a sine curve before updating its
phase. One starts near full white and fades during its last 20 frames. The other ramps up for 20
frames, holds, then ramps down. Both still draw on pause. Their phase and frame counters stop.

The [star field](../src/retail/magic/snova_stars.c) saves the projection center, sets it to
(160, 90), draws visible points, then restores the previous center. Only then does it spawn
eight stars and advance the pool. Each spawn discards one random number and uses the next two
for X and Y. A new star moves from depth 12,000 to 11,400 before its first draw. Stars expire
at age 20. The field fades over the final ten frames of its 70-frame lifetime.

The [target helpers](../src/retail/magic/snova_targets.c) share the Disc 1 source with different
compiler settings. The [view transforms](../src/retail/magic/snova_view.c) move the origin along
the view ray before applying either uniform or per-axis scaling.

### A dedication in the overlay

On US, Japan International and English PAL Disc 3, the bytes just past the end of
`MagicStart` contain a message to **ARIKO** signed **HIDEJI**. Look at file offsets
`0xA9B4` and `0xA9D8` of `SNOVA/LASBOSS3.BIN`. Neither string has a literal 32-bit pointer
to its start in any of the three overlays. We have no evidence of an on-screen appearance.

## Reproduce

Place the raw tracks in `disc/` next to the corresponding Disc 1. Run
`.venv/bin/python tools/scripts/disc_compare.py` for every available pair or append
`JP_INT` to check only that release. The reader uses the boot path, marker and, for Spanish
revisions, the kernel digest. It compares SHA-256 digests of the executable and unpacked
overlays, then reports differences in the stored files separately. The output in
`build/disc-comparison.json` includes the sector and size of each added file.
The movie comparison inventories filenames only. A 2,048-byte ISO read would miss part
of the payload in XA Form 2 sectors.
