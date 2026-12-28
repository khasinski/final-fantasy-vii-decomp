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

### Optional cross-disc checks

Start with the USA pair to compare one full set against its Disc 1. Checking all eight releases
independently takes the 16 images below. The CRC32 values identify raw `.bin` files in the
[Libretro Redump catalog](https://github.com/libretro/libretro-database/blob/master/metadat/redump/Sony%20-%20PlayStation.dat).
Both Spanish revisions use the same serials, so check the CRC32 for each disc.

- [ ] `Final Fantasy VII (USA) (Disc 2).bin` — `A997A8CC`
- [ ] `Final Fantasy VII (USA) (Disc 3).bin` — `1C27B277`
- [ ] `Final Fantasy VII (Japan) (Disc 2).bin` — `CC395BF9`
- [ ] `Final Fantasy VII (Japan) (Disc 3).bin` — `8F7C1D37`
- [ ] `Final Fantasy VII International (Japan) (Disc 2).bin` — `C9A14FFF`
- [ ] `Final Fantasy VII International (Japan) (Disc 3).bin` — `AA2C49E3`
- [ ] `Final Fantasy VII (Europe) (Disc 2).bin` — `F6CF67CF`
- [ ] `Final Fantasy VII (Europe) (Disc 3).bin` — `7AB00A42`
- [ ] `Final Fantasy VII (France) (Disc 2).bin` — `A46C7AC1`
- [ ] `Final Fantasy VII (France) (Disc 3).bin` — `B812F8F7`
- [ ] `Final Fantasy VII (Germany) (Disc 2).bin` — `30EFFACA`
- [ ] `Final Fantasy VII (Germany) (Disc 3).bin` — `243ED628`
- [ ] `Final Fantasy VII (Spain) (Disc 2).bin` — `637AC6D8`
- [ ] `Final Fantasy VII (Spain) (Disc 3).bin` — `46444B3B`
- [ ] `Final Fantasy VII (Spain) (Disc 2) (Rev 1).bin` — `2FB8FA1F`
- [ ] `Final Fantasy VII (Spain) (Disc 3) (Rev 1).bin` — `521C27EB`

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
