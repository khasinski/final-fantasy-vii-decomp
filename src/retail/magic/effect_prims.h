#ifndef RETAIL_MAGIC_EFFECT_PRIMS_H
#define RETAIL_MAGIC_EFFECT_PRIMS_H

// Primitives that are ready in the data: the first word and the command byte, setlen() and setcode() as constants.
#define PRIM_LENGTH(words) ((words) << 24)
#define PRIM_POLY_F4 0x28
#define PRIM_POLY_FT4 0x2C
#define PRIM_POLY_G4 0x38
#define PRIM_TILE 0x60
#define PRIM_SPRT 0x64
#define PRIM_TRANS 0x2 // or'ed into the command: translucent

// The colour word of a POLY_FT4 or a sprite description
#define FT4_GREY ((PRIM_POLY_FT4 << 24) | 0x808080) // the texture in its own colours
#define FT4_CODE_TRANS ((PRIM_POLY_FT4 | PRIM_TRANS) << 24) // or'ed with a level for each channel
#define FT4_GREY_TRANS (FT4_CODE_TRANS | 0x808080)

#endif
