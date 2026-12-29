# Perfect Guide · Japan International Disc 4

This is a separate PS1 program. The game never needs to swap to it. The data track boots
`SLPS_010.60` (704,512 bytes, SHA-1 `d7db541c09ee8361b513e3bde468bafc31f89c27`).
The cue sheet identifies Track 2 as CD audio. Only the data track is needed to verify code.

The [verification map](../configs/GUIDE/main.json) reuses the game's PsyQ sources
for the CD drive, interrupts, sound, video and graphics. Whole units include the
mapped data sections. When a library has a different layout, the verifier checks
individual functions at their Disc 4 addresses. It checks the compiler's function
boundaries, resolves the relocations, compares jump tables and rejects overlapping
ranges. Only verified bytes replace the original code in the R3000 tests.
`make verify-extra PROFILES=GUIDE` reports these library functions separately from
the Guide application. Both must match the executable after linking at their Disc 4 addresses.
A third line counts [handwritten SDK procedures](hasm.md#the-perfect-guide) from Sony and SN Systems
separately from C.

The application contributes 885 matching C functions (232,872 bytes) and PsyQ contributes
434 (114,964 bytes). With both demos extracted, the verifier identifies 164 assembly
procedures (30,552 bytes). The remaining 492 bytes are embedded data and padding.
Together they cover all 378,880 bytes of the program range. The EXE header, file table
and other resources outside this range are excluded from that total.

The last line accounts for the interval from the [SN runtime stub](hasm.md#sn-startup) (`0x80018B94`)
up to the file table (`0x80075394`, exclusive). It checks the four startup memory sizes,
three eight-byte `Ps` records after
the GTE, CD and interrupt objects, plus the initial [VLC limit](hasm.md#decdctvlcsize).
Zero fill includes short, entirely zero gaps of one to three words. The map gives explicit
boundaries for the longer run after `DecDCTvlc` and other reviewed gaps.
A zero instruction in a return delay slot stays with its function. Neither the records nor
the fill contribute to matching C. The verifier rejects unmapped code and reports any
assembly that still needs a demo comparison as unverified.

## How to follow a page

1. The PS-X EXE loads at `0x80010200`. Enter at `0x80018B9C`, clear the range
   `[0x800BB930, 0x801F68F0)`, set `gp` to `0x800BAB30` and initialize the heap.
   The stack starts at `0x80200000`. The startup passes `0x801F68F4` and `0x1710` to
   `InitHeap`, then calls [GuideMain](../src/GUIDE/main.c) at `0x80019778`.
2. `GuideInit` resets the callbacks and sets up 512 × 240 graphics. It calls
   [CdInit](../src/retail/main/psxsdk/libcd/event.c) before starting the controller
   service. The CD driver tries up to five resets before returning failure. The
   caller ignores this result.
   It copies a second rectangle onto the stack. This 512 × 224 rectangle at y = 8 is never
   read again in this routine. The compiler emits the copy even though it has no effect on the display.
3. [GuideIndexFiles](../src/GUIDE/files.c) walks 39 pointers at `0x80075394`. Each name includes
   the ISO version suffix `;1`. Its destination record holds a CD position, byte count and filename.
   The index covers every ISO file except the boot executable, `SYSTEM.CNF` and `DUMMY3M.DA`.
   [The original list](../src/GUIDE/main.c) starts with `FF_SYS.LPK` and ends with
   `STR/PP07FFE.STR`. The string at the image base is a separate development directory,
   `E:\WORK\FF\FFDATA\`. After indexing the disc, startup passes source 2 and a pointer
   to this directory to `GuideSetSource`. The string alone does not establish a host connection.
4. [GuideConfigure](../src/GUIDE/pages.c) builds a 32-byte configuration. The first page lives
   at `0x8009C3AC`. Its signed halfwords at offsets 92 and 94 provide the frame dimensions.
   The eight-byte slot at `0x800BAB48` contains the resume signature `FFPDIS`.
5. `GuideStart` clears the current page. If the signature starts at the first byte of the
   resume block, it restores the saved first byte before calling the restore routine. A signature
   later in the block does not qualify. `GuideStartWithBlock` can redirect this check to a supplied
   buffer, with values at +16 and page data at +128. Both paths call the configured initializer.
6. `GuideRequestPage` changes the requested pointer and sets a flag. The active page still owns
   the current frame. The transition at `0x8006CD34` saves the current pointer as the previous
   page and promotes the request. `GuideRun` passes separate update and draw callbacks to the loop.

## How a window runs its script

[Startup](../src/GUIDE/main.c) initializes six [windows](../src/GUIDE/window.h). Only
the primary window receives the list callback here. Each window has room for sixteen
saved list records, its own text buffer and the current line and frame counters.
A [nested call](../src/GUIDE/stack.c) saves the next line as the return address.
Returning restores the caller's frame, text position, data pointer and both results.
Neither operation checks the stack bounds.

[Opening a window](../src/GUIDE/view.c) resets the stack. A temporary script
replaces the list's default only during initialization. An update callback can
close the window before the script runs. Drawing starts with the active list
and walks back through saved lists, skipping the active one and any record
without flag 1. List flag 2 fits a border to the grid with four pixels of
padding on each side. Flag 0x40 excludes one row and flag 1 draws the border twice.

[Choice menus](../src/GUIDE/choice.c) read 32-byte records. The opening scan
ignores pending input and wraps when a focus callback rejects the initial item.
Subsequent moves skip rejected entries but stop at the edge. A focus callback
receives −1 when its item loses focus. Confirm wins if both buttons arrive in
one frame. An accept callback can veto the action or replace the active list.
The original redraw flag in register s6 has no initial assignment. Before the
first selected or previously selected row, the caller's register value can
therefore affect which labels print on later frames.

The [script interpreter](../src/GUIDE/script.c) reads a 12-byte record per line.
It calls a function pointer with the window, the line's arguments and the elapsed
frame count for that line. A return value of zero advances immediately, so one
frame can run several commands. Returning 1 repeats the line on the next frame.
Returning −1 restarts the frame counter after a jump. The loop handlers search
past nested blocks in either direction. A missing loop start produces a runtime
error containing the line number and returns −2 to halt the window.

The wait command accepts a timeout, a press mask and a held mask. Zero disables
the timeout. Held buttons take priority and leave the pending press intact.
A matching press or an expired timeout consumes the press before advancing.

### Text timing and embedded objects

[GuidePrintText](../src/GUIDE/text.c) advances one character on multiples of the
configured interval. Holding a button in the fast mask advances on intermediate frames
as well. A press in the skip mask prints until the string ends or the window must wrap.
The caller can also request immediate output with a negative frame number.

An inline `~o` takes a one-based object number. A window with a list callback inserts
that object, prints a space with style bit 16 set and restores the old style. Other
windows print a question mark. A double-byte character clears two list cells.
The text offset advances by two for a Shift-JIS lead byte or underscore and by three
for an at sign.

### Transition buffers

The diagnostic strings at `0x80018A48` identify the last buffer initialization in
[GuideInit](../src/GUIDE/main.c). [GuideInitWipeBuffers](../src/GUIDE/wipe.c) assigns
the same storage to the 2D and 3D wipe effects. The quad helper writes four corners
at Z = 0 and leaves the padding untouched. Resetting the view clears all three angles
and places the quad at Z = 512 with a projection distance of 512.

## How scrolling lists reuse their slots

[GuideListCommand](../src/GUIDE/list.c) keeps the 48-byte entry descriptions separate from
the 284-byte items on screen. Each item starts with the same 272-byte
[animation](../src/GUIDE/anim.h) used by page entries. The last 12 bytes hold the entry
pointer, row and column. The callbacks at offsets 260 and 264 select a palette and texture
page for every sprite in every picture. A value of −1 leaves the file's setting in place.

Clearing a list marks each slot with row −1. Inserting an
entry reuses the first free slot or one outside the visible rows. With every slot visible,
the request is dropped. An update applies the scroll offset to the vertical position
and releases items that have moved out of view. Entries can override the default update
and draw callbacks independently.

Removal uses a cell index relative to the first visible row. For example, in a three-column
list starting at row 7, index 5 removes the item at absolute row 8, column 2. The
[linked test](../tools/scripts/test_guide.py) checks this with two slots and verifies
that an expired item receives no draw call.

## How the Guide remembers a page

[GuideSavePage](../src/GUIDE/pages.c) follows a table of pointers. Each pointer selects one
32-bit value to copy into consecutive slots starting at byte 16 of the resume block. There
is room for 28 words before the page record. [GuideSetResumeFields](../src/GUIDE/page_resume.c)
caps the count at 16 and leaves negative counts untouched. Startup passes zero, so the
font table pointer supplied with it is never dereferenced by the save loop.
The save routine clears byte zero and writes the signature only when the block is marked external.

At byte 128 the Guide copies 20 bytes of page state, then a counter, a timer and the active
page pointer. On startup, `GuideRestorePage` writes the words back through the pointer table,
restores the state and counters, and **requests** the saved page. The current page stays null
until the transition runs. The test saves two words in reverse address order and clears the
live state before restarting, so a contiguous copy or immediate page switch would fail.

## From input to the GPU

The linked range from `0x80058BFC` through `0x80059E77` covers lighting, the frame loop and its
input, timer and buffer helpers. Follow one frame in this order.

1. [GuideInitRenderer](../src/GUIDE/renderer.c) clears 640 × 480 pixels in VRAM. It splits
   the work area at `0x800BE218` into two ordering tables of 4,096 four-byte tags followed
   by two packet buffers of `0x21000` bytes each. The 12 passed by `GuideInit` is the
   exponent for the table size. The last entry is index 4,095.
   [GuideInitLights](../src/GUIDE/lights.c) sets three white directional lights at intensity
   150. The alternate mode lights the scene in red, blue and green from three directions.
   Both modes set ambient light to 1,024 per channel. Startup then raises it to 2,048.
   A lighting preset holds three 16-byte lights followed by three signed ambient values.
2. [GuideFrameLoop](../src/GUIDE/frames.c) pairs each draw rectangle with the opposite
   display rectangle. One starts at y = 0 and the other at y = 240. The loop applies pair
   zero, flips to pair one and calls [GuideBeginFrame](../src/GUIDE/input.c) to reset the
   packet cursor and clear that pair's ordering table.
3. `GuidePollInput` reads two 32-byte port reports. It accepts a digital pad (type 4) or a
   mouse (type 1). The pad buttons are active low. Newly pressed bits are computed before
   optional repeats. At the first repeat, the held counter advances to `0x10000`, putting
   subsequent repeats on their own interval. Mouse reports pack the two buttons and both
   movement bytes into one word. The same edge calculation applies to the whole word.
4. The update callback runs before the draw callback. Only then does the loop advance two
   counters and decrease two others. It divides the **previous** frame's timer sample by
   260, discards the remainder and caps the result at four. The first step is zero.
   In the test, samples of 259, 520 and 1,300 give steps of 0, 2 and 4 on the next three frames.
5. The loop reads root counter 1 before and after `DrawSync`, then again after `VSync`.
   [GuideSwapBuffers](../src/GUIDE/buffers.c) flips the active buffer and increments a
   separate frame number that skips zero on wraparound. The loop submits the ordering table
   from its last tag and applies the new display and draw environments.

### Dormant controls on controller 2

The startup call at `0x800195E8` passes zero as the fourth argument of `GuideInitRenderer`.
The normal boot therefore leaves the debug font and controls off. The interpreter test
explicitly passes one. No retail button sequence to enable this flag has been established.

- Hold Select to wait in the pad polling loop. A new Start press advances one iteration
  with Select still down. Releasing Select also leaves the wait.
- With all four face buttons released, the D-pad moves the display by four pixels per
  frame. X wraps at 1,024 and Y at 512. While either offset is nonzero, both buffers
  use the **first** saved rectangle. R1 resets the offsets and restores the two origins.
- A new Square press by itself toggles the stats display. The loop prints timings, current
  and peak packet usage and a countdown. The first timing print has no prior CPU or GPU
  sample, so the test checks the second print.

## Disc layout

The 39 indexed paths include 13 NPK files, 12 LPK files, five FFD files, one APK, three S1G files
and five STR streams. Start with `NPK_MAIN.NPK`, `FF_SYS.LPK` and `FFANM.APK`. They begin with
little-endian offset and length pairs. The first offset is also the table size. For example,
`FF_SYS.LPK` begins with 80, so the first ten pairs occupy bytes 0 through 79. Do not apply that
rule indiscriminately to everything with the same extension. `TEXT/MLIST.LPK` has a different layout.

### Two LZSS readers

[GuideUnpack](../src/GUIDE/unpack.c) expands a single member. A call at `0x8006ADB4` passes the
member's length, the archive base plus its offset and the output pointer. The ten members of
`FF_SYS.LPK` all expand to TIM images. A flag byte describes up to eight tokens, low bit first.
A set bit copies a literal. Otherwise, a 12-bit window position and a four-bit length encode a
copy of 3 to 18 bytes. The 4 KiB history starts at slot 4078. A forward byte copy lets a token
repeat data that it has just written.

[GuideUnpackChunk](../src/GUIDE/chunks.c) reads a stream in 1,024-byte blocks. At offset 0 a
32-bit countdown includes the current block. The halfword at 4 gives the end position within
this block, including its eight-byte header. The halfword at 6 contributes to the total output
length. It can differ from the actual output of an individual block. In `TEXT/MLIST.LPK` the
first block says 5,071 bytes but produces 4,988. The sums agree at 214,304 bytes after 42 blocks.
Reset the flags for each block and keep the output history. The next stream starts on a 2 KiB
sector boundary.

The [independent decoder](../tools/scripts/guide_assets.py) checks this format. The R3000 tests
compare every decoded byte of the first monster stream and all ten system textures to its output.

## Why the bestiary loses a monster

[GuideListMonsters](../src/GUIDE/monsters.c) at `0x80029674` has six modes. The area filter scans
296 records of 724 bytes each, testing the count at +660 and area IDs at +664. Name order walks
the record IDs directly, forward or backward. The other four modes read lists that someone
prepared before the disc was pressed. They never compare the monsters' statistics at runtime.

The first stream in `TEXT/MLIST.LPK` contains 296 entries with 288 distinct names. Some enemies
have several records with the same name and different stats. The problem below is a repeated
**ID**, independent of those shared names.

- Record 48, キュルビヌュ, is level 30 with 3,200 HP. It belongs to area 71, 竜巻の迷宮.
- Record 49, ギロフェルゴ, is level 26 with 1,600 HP. It belongs to area 54, 神羅屋敷.

All six stored lists have 296 entries but just 295 distinct IDs. Each repeats 48 and omits 49.
The level view shows 48 at positions 135 and 158, counting from one. The EXP, HP and MP views
also repeat it, at different positions. Reversing any of these lists preserves the error. Both
monsters appear in name order and can be found by area. The tests execute all six modes of the
linked C function and preserve the original behavior.

The loader at `0x800289A8` reads the six streams starting at file offsets `0xB800` through
`0xE000`, spaced 2,048 bytes apart. Each expands to 296 four-byte entries. Their order on disc
is AP, EXP, Gil, HP, level and MP. The AP and Gil lists are loaded but have no case in this
particular routine. Area names occupy 75 records of 32 bytes in the stream at `0xB000`.

### See the difference

Run `make guide-report` and open `docs/local/perfect-guide.html`. Switch from Level to Name
and reverse the order. The local page displays the two original 512 × 240 images and lists
each position. The [reader](../tools/scripts/guide_assets.py) follows the lookup at `0x8002A81C`.
It combines a group offset from `0x8009F6FC` (ten monsters per group) with a relative offset from
`0x8009E19C` indexed by monster ID. Both images are still present in `NPK_MON.NPK`, at
`0x156800` and `0x15F000`. The generator validates all 296 images and embeds only the two
shown in the comparison. The generated page stays out of Git.

## Verification boundary

Run `make verify-extra PROFILES=GUIDE` and `make test-guide` after [setup](build.md#setup).
The [map](../configs/GUIDE/main.json) pins the addresses and lengths before linking.
The [tests](../tools/scripts/test_guide.py) run the linked routines on an R3000 interpreter
with original data, simulating external calls including CD searches, BIOS string operations,
audio, GPU operations and the hardware timer. The startup test stops at the frame loop and
checks all 39 filenames against the actual directory. Separate runs execute the linked loop
with a stop callback and controlled timer samples. They check ordering-table addresses,
controller input and debug display arguments without rendering pixels.

## Graphics and sound bank transfers

[GuideLoadTim](../src/GUIDE/media.c) uploads the palette first and the pixels second.
Each upload uses the TIM rectangle when its own x argument is -1. Otherwise it replaces
both coordinates and keeps the original width and height.

[GuideReadBank](../src/GUIDE/audio.c) opens the unpacked header and seeks to the body.
It either reads immediately or saves the descriptor for the callback installed by
[GuideMain](../src/GUIDE/main.c). The callback at `GuideReadPendingBank` initiates
the deferred read. The number of bytes read from disc and the number sent to the SPU
come from separate fields. A return value of -2 from `SsVabTransBodyPartly` triggers
a second read and transfer before the sequence is loaded.

[Page loading and palette fades](../src/GUIDE/page_load.c), [voice playback](../src/GUIDE/page_voice.c)
and [caption rendering](../src/GUIDE/page_caption.c) lead into the [update](../src/GUIDE/page_update.c),
[transition](../src/GUIDE/page_transition.c) and [draw](../src/GUIDE/page_draw.c) routines.

The [world map](../src/GUIDE/map.c) opens `NPK_WM.NPK`. Its [background setup](../src/GUIDE/map_background.c)
reads four dimensions from member 4 and points the grid at the tile indices that follow them.
Member 3 supplies the cells. The disc gives eight columns and four rows of 64 × 64 cells,
which the Guide displays through a 512 × 240 viewport. The pointer check in the reconstruction
preserves the compiler's two address additions. It compiles away, so the original condition is unknown.
