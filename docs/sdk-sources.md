# Sony PSX SDK (PsyQ) Source Provenance

This document records the origin and license status of C source files under
`src/retail/main/psxsdk/` (and shared `src/*/main/psxsdk/` units referenced by
retail builds).

## Reference Projects

| Project | Path / Upstream | License status |
|---|---|---|
| `psyz` | `psyz/decomp/src/` (PsyQ 4.0 decompilation) | **Unclear / unspecified for `decomp/src`**: `psyz/LICENSE` lists MIT for `nugget/`, `psyq2elf/`, `samples/`, `ztest/`; MPL 2.0 for `psyz/src/platform/`, `psyz/src/psyz/`; and Unlicensed for `psyz/include`, `psyz/src/psyq`. `decomp/src` is not explicitly listed. |
| `rage-racer-decomp` | `src/main/PAL/lib/` | No open-source license selected (`LICENSE.md`: default copyright of authors). |
| `ridge-racer-type-4-decomp` | `src/main/PAL/psyq/` | No LICENSE file in repository. |
| `parasite-eve-decomp` | `src/main/psyq/` | No open-source license selected (`LICENSE.md`: default copyright of authors). |

No code is copied from `reference/ff7-decomp` (AGPL). Sony assembly modules
(`2mbyte.obj`, BIOS stubs, GTE assembly objects) remain assembly and are not
rewritten as C.

## Files (`libc2`, `libgte`, `libpress`, `libgpu`)

| File | Library / Object | Provenance |
|---|---|---|
| `src/retail/main/sprintf.c` | `libc2` / `SPRINTF.OBJ` | Reuses `src/PREVIEWS/main/psxsdk/libc2/sprintf.c` (existing in repository) |
| `src/retail/main/psxsdk/libc2/memmove.c` | `libc2` / `MEMMOVE.OBJ` | Adapted from `rage-racer-decomp` (`src/main/PAL/lib/libc/memmove.c`) |

## Files (`libspu`, `libcd`, `libetc`, `libapi`, `libcard`)

`psyz/decomp`, where most of these files come from, has a licence of its own: `decomp/LICENSE` is the MIT licence
(Copyright (c) 2024 github.com/psyqz members, (c) 2025 github.com/xeeynamo/sotn-decomp contributors); its text is in
[licenses/psyz-decomp.txt](licenses/psyz-decomp.txt). The table above describes the
`LICENSE` in the root of `psyz`, which does not name this folder.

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

Paths are below `src/retail/main/psxsdk/`. Assembly of Sony, not in C: the calls of the BIOS (`A07`-`A91`, `C57`-`C173`,
`L10`), 16 bytes each, and the corrections of the kernel in `libcard` (`PATCH.OBJ`, `END.OBJ`).
