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

#endif
