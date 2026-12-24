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
| `src/retail/main/psxsdk/libgte/geo_00.c` | `libgte` / `GEO_00.OBJ` | `psyz` (`decomp/src/libgte/geo_00.c`) |
| `src/retail/main/psxsdk/libgte/geo_01.c` | `libgte` / `GEO_01.OBJ` | `psyz` (`decomp/src/libgte/geo_01.c`) |
| `src/retail/main/psxsdk/libgte/ratan.c` | `libgte` / `RATAN.OBJ` | `psyz` (`decomp/src/libgte/ratan.c`) |
| `src/retail/main/psxsdk/libgte/fog_02.c` | `libgte` / `FOG_02.OBJ` | `parasite-eve-decomp` (`src/main/psyq/libgte/fog_02.c`) |
| `src/retail/main/psxsdk/libgte/cor_05.c` | `libgte` / `COR_05.OBJ` (`csqrt`) | `ridge-racer-type-4-decomp` (`src/main/PAL/psyq/libgte/gtecord.c`) |
| `src/retail/main/psxsdk/libpress/libpress.c` | `libpress` / `LIBPRESS.OBJ` (14/16 fns) | Adapted from `psyz` (`decomp/src/libpress/libpress.c`) |
| `src/retail/main/psxsdk/libgpu/ext.c` | `libgpu` / `EXT.OBJ` | Adapted from `psyz` (`decomp/src/libgpu/ext.c`) |
| `src/retail/main/psxsdk/libgpu/prim.c` | `libgpu` / `PRIM.OBJ` | Adapted from `psyz` (`decomp/src/libgpu/prim.c`) |
| `src/retail/main/psxsdk/libgpu/sys.c` | `libgpu` / `SYS.OBJ` (44/54 fns) | Adapted from `psyz` (`decomp/src/libgpu/sys.c`) and `rage-racer-decomp` (`src/main/PAL/lib/libgpu/`) |
| `src/retail/main/psxsdk/libgpu/tmd.c` | `libgpu` / `TMD.OBJ` (4/7 fns) | `psyz` (`decomp/src/libgpu/tmd.c`) |
