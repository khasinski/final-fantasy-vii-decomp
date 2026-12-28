# Runtime, CD and overlays

[Engine walkthrough](../engine.md) · [Building the game](../build.md)

**Start with a change of mode.** A jump from a map to a battle needs two things. The game has to
bring new code into RAM, and it has to leave enough state outside that code to resume the map later.
In [MAIN](../../src/PREVIEWS/main/main.c), read `HandleField` and `RunBattle` side by side.

## What stays in memory?

The executable contains the mode dispatcher, file loading, shared menu routines, audio and game data.
An overlay is a separately linked program fragment. The executable loads its bytes at the address
the linker expected and calls its entry point. The same address can refer to unrelated functions at
different times. Always identify the active module before looking up an address.

The following addresses apply to the FIELD battle path in PREVIEWS and the retail games.
Compare the [module definitions](../../include/PREVIEWS/main/main_private.h),
[battle definitions](../../include/PREVIEWS/battle/battle_private.h) and the top of MAIN.

| Address | While entering battle | While leaving battle |
|---|---|---|
| `0x800A0000` | BATTLE takes the place of FIELD | FIELD replaces BATTLE after it returns |
| `0x801B0000` | BATINI runs setup for the scene | BATRES runs results in the same space |
| `0x801C0000` | Compressed input for the smaller battle overlays | Holds the next packed FIELD or WORLD module |

For example, the party can keep its new experience after BATRES disappears because the character
records belong to `Savemap`. A pointer to a function in BATINI, on the other hand, is only useful
while that overlay is still present.

## Follow one file request

1. [`SysLoadYamadaTable`](../../src/PREVIEWS/main/yamada.c) reads the file directory from
   `INIT/YAMADA.BIN`. `SysLoadYamadaFile` turns a file number into a sector and byte length.
2. [`SystemLoadFileBySector`](../../src/PREVIEWS/main/cd.c) starts a raw read. `SysCdromSetChainParam`
   drains the previous request, rounds the length up to 2,048-byte sectors and records a destination
   and optional callback in `g_CdRequest`.
3. `SystemCdromReadChain` invokes **one** handler selected by the current [`CdOp`](../../include/PREVIEWS/main/cd.h).
   A raw read sets the disc location, waits, starts the transfer and polls for completion.
   `CDOP_COMPLETE` schedules the callback. The callback handler sets the request to idle before invoking user code.
4. `SystemCdWaitCallback` repeatedly advances that chain. Its own argument is work to do
   **while waiting**. In [`BATTLE_Main`](../../src/common/battle/battle.c), look for the call with
   `BattleRunFrame` while BATRES loads. The screen can keep updating during the transfer.
5. `SysRunYamadaModule` waits for the compressed file, calls `SysGzipBinDecompress`, then calls the entry point.
   A field map uses a different path. `SysCdromStartLoadLzs` reads up to nine sectors at a time
   and continues extraction between reads.

## Why a poll is different from a frame

A tight wait loop can poll the drive many times during one display interval. The seek timeout compares
the current VSync count with the last one and advances only on a change. The original retries a failed
seek by issuing Setloc again. That step clears the retry counter, so ordinary retries never reach the
nominal limit of 16. The [drive tests](../../tools/scripts/test_systems.py) hold VSync still across polls
and inject repeated disc errors to exercise both paths.

## Following the same code in another version

The [retail MAIN wrapper](../../src/retail/main/main.c) includes the demo source under a different set
of flags. For a symbol in a different overlay, check the [retail source list](../../configs/retail/sources.txt)
and the [US address map](../../configs/retail/USA.json). The [matching reference](../matching.md#whole-modules)
explains how the linker checks that those pieces fit together again.
