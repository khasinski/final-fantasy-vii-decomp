# Final Fantasy VII · PS1 decompilation

Thank you to [Xeeynamo](https://github.com/Xeeynamo) for the groundwork on FFVII.
**Start with [Xeeynamo/ff7-decomp](https://github.com/Xeeynamo/ff7-decomp) for the clean, canonical PS1 decompilation.**

This project rebuilds the game code of two US demos and eight retail releases. **All 2,589 executables and
unpacked code overlays in these ten reference builds match the originals byte for byte.** [C covers 98.86% of all game code](docs/coverage.md)
and 100% of the C target. The remaining 320,688 bytes are [handwritten or hand-edited assembly](docs/hasm.md).

## Walk through the engine

Follow [one encounter from boot to battle rewards](docs/engine.md). Start in [MAIN](src/PREVIEWS/main/main.c),
watch [FIELD](src/common/field/field_battle.c) choose a formation, then see how
[BATTLE](src/common/battle/battle.c) takes over the same memory and returns control to the map.

- [Source tree and symbol search](docs/source-tree.md) · [Data layouts](docs/layouts.md)
- [Battle rules and original bugs](docs/battle-rules.md) · [Regional differences](docs/regions.html)
- [FF7 wiki comparison](docs/wiki-comparison.md) · [Hidden controls](docs/engine/hidden-inputs.md)
- [Build and test](docs/build.md) · [Matching reference](docs/matching.md) · [Remaining workarounds](docs/remaining-workarounds.md) · [Coding style](docs/STYLE.md)

All 69 functions of [Super Nova on Disc 3](docs/cross-disc.md) match in USA, Japan International
and English PAL. The separate [Perfect Guide on Disc 4](docs/perfect-guide.md) has full code coverage
with 1,319 matching C functions and 164 verified assembly routines.

## Quick start

With the [prerequisites](docs/build.md#setup) installed, explore the code without a disc.

```sh
git clone https://github.com/khasinski/final-fantasy-vii-decomp.git
cd final-fantasy-vii-decomp
make setup
make source-index
```

Open `docs/local/sources.html` in a browser. To rebuild the game, supply your own
[disc images](docs/build.md#setup). The [gameplay suite](docs/build.md#gameplay-tests) runs 1,277 tests
across the ten linked profiles. Each retail build uses [Disc 1 as its reference](docs/disc-wishlist.md#retail-discs).
The builds exclude the demo disc launchers.

[AGPL-3.0](LICENSE) · [Source credits](docs/source-tree.md#names)
