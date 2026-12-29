# Sony PSX SDK (PsyQ) Source Provenance

This document records the origin and license status of C source files under
`src/retail/main/psxsdk/` and the demo-specific SDK directories.

## Reference Projects

| Project | Path / Upstream | License status |
|---|---|---|
| `psyz` | `psyz/decomp/src/` (PsyQ 4.0 decompilation) | **MIT License** (`psyz/decomp/LICENSE`; full text in `docs/licenses/psyz-decomp.txt`). |

No code is copied from `reference/ff7-decomp` (AGPL) or from external repositories without an open-source license.
`libc2/memmove.c`, `libgte/fog_02.c`, `libgte/cor_05.c`, and the non-`psyz` functions of `libgpu/sys.c` (`ResetGraph`,
`PutDispEnv`, `SetDrawEnv`, `get_cs`, `get_ce`, `_clr`, `_addque2`, `_exeque`, `_reset`; `get_alarm` was already
written here from disassembly) were rewritten clean-room from the USA MIPS disassembly and public PsyQ headers
(`include/psxsdk/`) in an isolated workspace without reading the previous versions or unlicensed repositories. Short
functions (such as `memmove` and `SetFogNearFar`) naturally have a similar structure to any other decompilation because
PSX `cc1` code generation tightly constrains the C form. Sony assembly modules (`2mbyte.obj`, BIOS stubs, GTE assembly
objects) remain assembly and are not rewritten as C.

## Files (`libc2`, `libgte`, `libpress`, `libgpu`)

| File | Library / Object | Provenance |
|---|---|---|
| `src/retail/main/psxsdk/libc2/sprintf.c` | `libc2` / `SPRINTF.OBJ` | The file of the PREVIEWS demo in this repository, now shared |
| `src/retail/main/psxsdk/libc2/memmove.c` | `libc2` / `MEMMOVE.OBJ` | Written here clean-room from the disassembly |
| `src/retail/main/psxsdk/libc2/strtok.c` | `libc2` / `STRTOK.OBJ`, only in the Perfect Guide | Written here from the disassembly |
| `src/retail/main/psxsdk/libgte/dvf3_00.c` through `dvgt4_03.c`, `tmd_divide.h` | `libgte` / 32 `GsTMDdiv` routines | Written here using object, function and structure names and sizes from `psyz` |
| `src/retail/main/psxsdk/libgte/geo_00.c` | `libgte` / `GEO_00.OBJ` | `psyz` (`decomp/src/libgte/geo_00.c`) |
| `src/retail/main/psxsdk/libgte/geo_01.c` | `libgte` / `GEO_01.OBJ` | `psyz` (`decomp/src/libgte/geo_01.c`) |
| `src/retail/main/psxsdk/libgte/ratan.c` | `libgte` / `RATAN.OBJ` | `psyz` (`decomp/src/libgte/ratan.c`) |
| `src/retail/main/psxsdk/libgte/fog_02.c` | `libgte` / `FOG_02.OBJ` | Written here clean-room from the disassembly |
| `src/retail/main/psxsdk/libgte/cor_05.c` | `libgte` / `COR_05.OBJ` (100%) | Written here clean-room from the disassembly |
| `src/retail/main/psxsdk/libpress/libpress.c` | `libpress` / `LIBPRESS.OBJ` (100%) | Adapted from `psyz` (`decomp/src/libpress/libpress.c`) |
| `src/retail/main/psxsdk/libgpu/break.c` | `libgpu` / `BREAK.OBJ` (100%) | Written for this repository from the disassembly |
| `src/retail/main/psxsdk/libgpu/ext.c` | `libgpu` / `EXT.OBJ` | Adapted from `psyz` (`decomp/src/libgpu/ext.c`) |
| `src/retail/main/psxsdk/libgpu/font.c` | `libgpu` / `FONT.OBJ`, only in the Perfect Guide | Written here from the disassembly and the declarations of `libgpu.h`. The picture of the font is not included |
| `src/retail/main/psxsdk/libgpu/prim.c` | `libgpu` / `PRIM.OBJ` | Adapted from `psyz` (`decomp/src/libgpu/prim.c`) |
| `src/retail/main/psxsdk/libgpu/sys.c` | `libgpu` / `SYS.OBJ` (100%) | Adapted from `psyz` (`decomp/src/libgpu/sys.c`); 10 non-`psyz` functions written here clean-room from the disassembly |
| `src/retail/main/psxsdk/libgpu/tmd.c` | `libgpu` / `TMD.OBJ` (100%) | `psyz` (`decomp/src/libgpu/tmd.c`) + `ReadTMD` & `unpack_packet` decompiled for FF7 |

## Files (`libspu`, `libcd`, `libetc`, `libapi`, `libcard`, `libsnd`)

`psyz/decomp`, where most of these files come from, has a licence of its own: `decomp/LICENSE` is the MIT licence
(Copyright (c) 2024 github.com/psyqz members, (c) 2025 github.com/xeeynamo/sotn-decomp contributors); its text is in
[licenses/psyz-decomp.txt](licenses/psyz-decomp.txt).

"Adapted" files were changed where the library of FF7 (3.6) differs from the one in `psyz` (4.0), and names were
made readable. "Written here" files were made from the disassembly. For some of them the reconstruction of another
project was read to understand the code; nothing was copied from a project without a licence.

| File | Library / Object | Provenance |
|---|---|---|
| `libspu/spu.c` | `SPU.OBJ` | Adapted from `psyz`, with the function names of 3.6 |
| `libspu/s_svva.c` | `S_SVVA.OBJ` | Written here |
| `libspu/*.c` (all others), `libspu_private.h` | object of the same name; `s_m.c` and `s_rmp.c` are data | Adapted from `psyz` |
| `libcd/bios.c` | `BIOS.OBJ` | `CD_vol`, `CD_flush`, `CD_initvol`, `CD_init`, `CD_initintr` and the tables adapted from `psyz`, the rest written here (read: `parasite-eve-decomp`) |
| `libcd/c_015.c` | `C_015.OBJ` | Written here |
| `libcd/*.c` (all others), `libcd_private.h`, `cd_registers.h` | object of the same name | Adapted from `psyz` |
| `libetc/pad.c`, `libetc/vsync.c` | `PAD.OBJ`, `VSYNC.OBJ` | Adapted from `psyz` |
| `libetc/intr.c` | `INTR.OBJ` | Adapted from `psyz`; `trapIntr` and `setIntr` written here (read: `parasite-eve-decomp`) |
| `libetc/intr_vb.c`, `libetc/intr_dma.c`, `libetc/vmode.c` | `INTR_VB.OBJ`, `INTR_DMA.OBJ`, `VMODE.OBJ` | Written here (read: `parasite-eve-decomp`) |
| `libapi/counter.c` | `COUNTER.OBJ` | Adapted from `psyz` |
| `libcard/card.c`, `libcard/init.c` | `CARD.OBJ`, `INIT.OBJ` | Adapted from `psyz` |
| `libsnd/midibank.c`, `midibend.c`, `midicc.c`, `midicntl.c`, `mididata.c`, `midimeta.c`, `midinote.c`, `midiprog.c` | the MIDI event handlers | Written here |
| `libsnd/cc_6.c`, `midiread.c`, `next.c`, `sspause.c`, `ssreplay.c`, `tempo.c`, `ut_rfb.c`, `ut_sva.c`, `vm_don.c`, `vm_init.c`, `vm_key.c`, `vm_noise.c`, `vm_pb.c`, `vm_tone.c`, `vm_vol.c` | the functions `psyz` has only as assembly | Written here |
| `libsnd/*.c` (all others), `libsnd_private.h` | object of the same name | Adapted from `psyz` |

`libsnd` and the `GsTMDdiv` functions are linked only by the [Perfect Guide](perfect-guide.md). `libgs` calls the latter for
large polygons. The `dmyGs` fallback handlers are separate functions. Only the `GsTMDdiv` routines call the
recursive polygon subdivision code (`RCpoly`).

The `model_*.c` files and `display_object.c` in `src/GUIDE` hold the `libgs` routines that sort and draw models.
They are written here from the disassembly, only the names come from `psyz`.

The Guide links PsyQ 4.0 versions of `SYS.OBJ`, `EXT.OBJ`, `PRIM.OBJ` and `TMD.OBJ` in `libgpu`, `INTR.OBJ` and
`VSYNC.OBJ` in `libetc`, and `LIBPRESS.OBJ` in `libpress`.
Where they differ from the library of the game, the functions stand under `RETAIL_GUIDE` in the same file. Those of
`libgpu` are adapted from `psyz`, except for `SetDrawTPage`, which is written here. In `unpack_packet`, the Guide clears
the entire 120-byte `TMD_PRIM` before decoding a polygon. The older build clears only the four-byte ID.

The Guide has its own version of `libsnd`. Its sequence state occupies 172 bytes.
The PsyQ 4.0 version in `psyz` uses 176 bytes and a different field order. The Guide shares a handler for the
expression and damper controllers. The last three getters in `vm_seq.c` use names from `psyz` and new implementations.

Paths are below `src/retail/main/psxsdk/`. Assembly of Sony, not in C: the calls of the BIOS (`A07`-`A91`, `C57`-`C173`,
`L10`), 16 bytes each, and the corrections of the kernel in `libcard` (`PATCH.OBJ`, `END.OBJ`).

Every streaming object of `libcd` (`CDROM.OBJ`, `C_002.OBJ` to `C_015.OBJ`) has its own copy of the four pointers to the
registers of the drive, used or not; `cd_registers.h` defines them.

## Tables used by assembly

The following data were reconstructed here from the demo executables and the instructions that read them.
Both demos and all eight retail profiles have the same five blocks. Only the data are counted here.

| Source under `src/retail/main/psxsdk/` | Bytes | Contents |
|---|---:|---|
| `libpress/table.c` | 69,632 | Two DC tables and two AC tables used by `DecDCTvlc` |
| `libgte/cstbl.c` | 16,384 | 4,096 pairs of signed sine and cosine samples |
| `libgte/sqrt.c` | 384 | Square roots for mantissas 64 through 255 |
| `libgte/isqrt.c` | 384 | Inverse square roots for the same mantissas |
| `libgte/matrix_stack.c` | 784 | Save area, stack offset, 20 matrices and diagnostics |
| **Total per executable** | **87,568** | |

The video decoder looks up an eight-bit prefix for DC and a thirteen-bit prefix for AC. An AC entry holds the
total number of bits consumed and up to three run/level pairs. The first 32 entries have no result. For those
prefixes the decoder drops eight zero bits and indexes a second table with nine bits. The escape marker
(`0x7C1F`) and end of block (`0xFE00`) end a group even when more bits are available.

In `CSTBL.OBJ` the cosine column is a reversed copy of the 1,024 sine samples in the first quadrant.
The next three quadrants exchange the columns and change signs. The boundary pair occurs twice. Evaluating
sine and cosine separately at all 4,096 angles would change 3,888 of the 8,192 halfwords.

The first 656 bytes of the matrix block are zero on disk. The addresses in `configs/retail/data.txt` follow
`PushMatrix` and `PopMatrix`. Both routines save the return address at byte 0, read the stack offset at byte 12,
and index matrices from byte 16. The limit is `0x280` bytes. Their error paths point to bytes 656 and 705.
In the USA executable the block begins at `0x8004B988` and the routines at `0x8003AE38` and `0x8003AED8`.

## The demos

`PREVIEWS` and `SAMPLER` link the same files; `configs/<VERSION>/main.yaml` lists them.

- `PREVIEWS` has the library of the releases: every C file above that it contains matches without a change.
  It also links `src/PREVIEWS/main/psxsdk/libspu/s_quit.c`, recovered from the demo. `SpuQuit` clears the
  transfer and IRQ callbacks and unregisters the DMA callback. The executable calls `CloseEvent` before
  `DisableEvent` on the same handle.
- `SAMPLER` has an older one. The version string in its `intr.c` is `1.71 1995/08/29`; the other demo and the releases
  have `1.73 1995/11/10`. Real differences are under `VERSION_SAMPLER` in `intr.c`, `pad.c`, `cdread.c`, `s_sav.c`,
  `s_sca.c`, `s_srmp.c`, `s_ini.c`, `s_m_util.c`, `s_sk.c`, `s_stsa.c`, `spu.c`, `libspu_private.h` and
  `libapi/counter.c`. The shared counter file supplies `SetRCnt`, `GetRCnt`, the pointers to the interrupt
  controller and root counters, and the four interrupt masks.
- The Sampler [start](../src/SAMPLER/main/psxsdk/libapi/start.c) and
  [reset](../src/SAMPLER/main/psxsdk/libapi/reset.c) routines adapt the same `COUNTER.OBJ` source.
  Counter 3 enables the VBlank interrupt even though `StartRCnt` returns zero. Only `StopRCnt` still
  comes from the executable. To reproduce the instruction order with cc1 2.6.3, the build uses
  `-mcpu=4000` for scheduling, keeping only the first pass for Set/Get and the second for Start.
  The assembler still targets R3000. These settings reproduce the bytes without identifying the
  original tool versions.
- The Sampler [serial driver](../src/SAMPLER/main/psxsdk/libsio/driver.c) recovers 192 bytes of data
  and the empty callback shared by twelve unused device operations. The
  [debug console](../src/SAMPLER/main/debug.c) installs this driver and opens `sio:` for writing.
  Initialization passes a separate pair of interrupt callbacks to `SysEnqIntRP` with priority 3.
  The names in the symbol map describe the disassembly. The word at `0x80050BF8` has no known use.
- Three small data blocks of the Sampler are in C while the code that reads them stays assembly:
  [sprintf_data.c](../src/SAMPLER/main/psxsdk/libc2/sprintf_data.c) (the empty format specification and both digit
  strings), [sndef.c](../src/SAMPLER/main/psxsdk/libsn/sndef.c) (stack and memory size for the SN startup) and
  [msc00_data.c](../src/SAMPLER/main/psxsdk/libgte/msc00_data.c) (the return address of `InitGeom`). `PREVIEWS` has the
  last block with the same 16 bytes, but between other objects. The zero bytes at `0x8003D968`, `0x8003DAFC`,
  `0x80050A10` and `0x80050A4C` have no known reader. The name of the memory size follows Sony's documented
  `_ramsize`; the executable does not read it.
- `StopRCnt` of the Sampler stays assembly. The C of `counter.c` gives its 13 instructions in the same order with
  plain cc1 2.6.3, but the executable computes the address of the interrupt mask in `$v0` and moves its `lui` before
  the previous load. None of the available compilers and assembler settings does that.
- In `SAMPLER` the entire `SPU.OBJ` text at `0x80024208..0x80025577` and its data and strings build from
  `spu.c`. The delay loops are inline. Cold initialization passes a 32-byte record to a separate voice setup
  routine. It has a different layout and mask from the public `SpuVoiceAttr`. The names `_spu_stopTransfer`
  and `_spu_initVoices` describe the observed behavior. The names of those two entry points are unconfirmed.
  In `s_ini.c` the 24 center notes precede the key and event state. The word at `0x800385C0` has no known use.
- `src/SAMPLER/main/psxsdk/libspu/s_sva.c` was recovered from the demo. The public entry point sets up
  voices 0 through 23. The internal entry accepts a range and can skip the final register delay.
  With a zero mask the driver also applies the volume and envelope modes.
- `src/SAMPLER/main/psxsdk/libspu/s_n2p.c` was recovered from the demo. All 193 entries of the pitch table
  at `0x8003837C` match `floor(4096 * 2^(i / 192))`. The last entry is the octave endpoint.
  The reverse conversion in `s_p2n.c` uses linear interpolation within each octave.
- `src/SAMPLER/main/psxsdk/libspu/s_it.c` was recovered from the demo. This version of `SpuIsTransferCompleted`
  polls the DMA event in wait mode and records completion in `_spu_inTransfer`.
- `src/SAMPLER/main/psxsdk/libgte/matrix.c` (`EigenMatrix`, `MatrixNormal_2` and others) is compiled C, not assembly
  written as C: it has no inline assembly and cc1 2.6.3 gives its bytes from plain loops and structures. Only this demo
  links it, so it has no counterpart in `src/retail`.
