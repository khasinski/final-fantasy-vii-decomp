# Perfect Guide · Japan International Disc 4

This is a separate PS1 program. The game never needs to swap to it. The data track boots
`SLPS_010.60` (704,512 bytes, SHA-1 `d7db541c09ee8361b513e3bde468bafc31f89c27`).
The cue sheet identifies Track 2 as CD audio. Only the data track is needed to verify code.

## How to follow a page

1. The PS-X EXE loads at `0x80010200`. Enter at `0x80018B9C`, clear the range
   `[0x800BB930, 0x801F68F0)`, set `gp` to `0x800BAB30` and initialize the heap.
   The startup calls [GuideMain](../src/GUIDE/main.c) at `0x80019778`.
2. `GuideInit` sets up 512 × 240 graphics and initializes the controller and CD services.
   It copies a second rectangle onto the stack. This 512 × 224 rectangle at y = 8 is never
   read again in this routine. The compiler emits the copy even though it has no effect on the display.
3. [GuideIndexFiles](../src/GUIDE/files.c) walks 39 pointers at `0x80075394`. Each name includes
   the ISO version suffix `;1`. Its destination record holds a CD position, byte count and filename.
   The index covers every ISO file except the boot executable, `SYSTEM.CNF` and `DUMMY3M.DA`.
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

## Verification boundary

Run `make verify-extra PROFILES=GUIDE` and `make test-guide` after [setup](build.md#setup).
The [map](../configs/GUIDE/main.json) pins the addresses and lengths before linking.
The [tests](../tools/scripts/test_guide.py) run the linked routines on an R3000 interpreter
with original data, simulating external calls including CD searches, BIOS string search,
audio, graphics and the frame loop. They check all 39 filenames against the actual directory.

This is a partial build. Unverified functions, including the frame loop itself, are outside the
reported C byte count. Neither the EXE header nor data and jump tables count as C code.
