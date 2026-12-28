# Discs

The PlayStation discs with Final Fantasy VII code, and which of them this repository covers. No disc images are here.

## Covered

- [x] Final Fantasy VII (USA) (Interactive Sampler CD)
- [x] Final Fantasy VII (USA) (Square Soft on PlayStation Previews)
- [x] Final Fantasy VII (USA) (Disc 1)
- [x] Final Fantasy VII (Japan) (Disc 1)
- [x] Final Fantasy VII International (Japan) (Disc 1)
- [x] Final Fantasy VII (Europe) (Disc 1)
- [x] Final Fantasy VII (France) (Disc 1)
- [x] Final Fantasy VII (Germany) (Disc 1)
- [x] Final Fantasy VII (Spain) (Disc 1)
- [x] Final Fantasy VII (Spain) (Disc 1) (Rev 1)

Both Spanish revisions have the same executable. The SHA-1 of `INIT/KERNEL.BIN` tells them apart.

## Retail discs

We count the game code once per release. Disc 1 supplies the executable and code overlays for byte
comparisons, including code used late in the story. For example, the
[retail battle file table](../src/retail/battle/battle_scene_files.inc) already references
`MAGIC/LASTBOSS.LZS` on Disc 1.

[FF7Tools](https://github.com/cebix/ff7tools#readme) documents the main differences between the three
discs of a release. The movies vary, Disc 3 includes the `SNOVA` directory and some control files differ.
We have not independently compared Discs 2 and 3 against Disc 1.

## Not covered

The Japanese demos are the most interesting ones, for content that the game does not use:

- [ ] Square's Preview (Japan), SLPS-00401
- [ ] Square's Preview Extra - FF VII Sample & SIGGRAPH '95 Works (Japan), SLPM-80048

Extra material:

- [ ] Final Fantasy VII International (Japan) (Disc 4) (Perfect Guide), SLPS-01060
- [ ] Final Fantasy Extra Collection (Japan), SLPM-80073

No archived image of these was found on Redump (December 2026):

- [ ] Square's Preview (V Jump), SLPM-80040
- [ ] Final Fantasy VII (Asia), SCPS-45007, SCPS-45008 and SCPS-45009
