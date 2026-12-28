# Final Fantasy VII · PS1 decompilation

This project rebuilds the game code of two US demos and eight retail releases. **All 2,589 executables and
unpacked code overlays in these ten reference builds match the originals byte for byte.** [C coverage](docs/coverage.md) ranges
from 95.79% to 98.93% of game code. Some routines remain in assembly.

## Walk through the engine

Follow [one encounter from boot to battle rewards](docs/engine.md). Start in [MAIN](src/PREVIEWS/main/main.c),
watch [FIELD](src/common/field/field_battle.c) choose a formation, then see how
[BATTLE](src/common/battle/battle.c) takes over the same memory and returns control to the map.

- [Source tree and symbol search](docs/source-tree.md) · [Data layouts](docs/layouts.md)
- [Battle rules and original bugs](docs/battle-rules.md) · [Regional differences](docs/regions.html)
- [Build and test](docs/build.md) · [Matching reference](docs/matching.md) · [Coding style](docs/STYLE.md)

Partial builds cover [Super Nova on Disc 3](docs/cross-disc.md) and the [Perfect Guide on Disc 4](docs/perfect-guide.md).

## Quick start

With the [prerequisites](docs/build.md#setup) installed, explore the code without a disc.

```sh
make setup
make source-index
```

Open `docs/local/sources.html` in a browser. To rebuild the game, supply your own
[disc images](docs/build.md#setup). The [gameplay suite](docs/build.md#gameplay-tests) runs 1,221 tests
across the ten linked profiles. Each retail build uses [Disc 1 as its reference](docs/disc-wishlist.md#retail-discs).
The builds exclude the demo disc launchers.

Based in part on [Xeeynamo/ff7-decomp](https://github.com/Xeeynamo/ff7-decomp).
[AGPL-3.0](LICENSE) · [Source credits](docs/source-tree.md#names)
