// The routines that draw the polygons of a model without dividing them.
#ifndef GUIDE_POLYGON_H
#define GUIDE_POLYGON_H

#include "display.h"
#include <inline_c.h>

// A color or a tag in one access.
#define WORD(value) (*(u32*)&(value))

#define GTE_ERROR 0x80000000 // in the flags: a corner is too near or too far away

// The work area in the scratchpad.
typedef struct {
    CVECTOR color;
    s32 unknown04[2];
    s32 shift;
    GsOT_TAG* table;
    s32 unknown14;
    long depth;
    s32 unknown1C[2];
    long flag3;
    long flag4; // of quadrangles with a color per corner
    s32 unknown2C[2];
    GsOT_TAG* tag3;
    GsOT_TAG* tag4;
} PolygonWork;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR c0, c1, c2;
    u16 normal, v0, v1, v2;
} GradientF3;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR c0, c1, c2;
    u16 n0, v0, n1, v1, n2, v2;
} GradientG3;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR c0, c1, c2, c3;
    u16 normal, v0, v1, v2, v3, unused;
} GradientF4;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR c0, c1, c2, c3;
    u16 n0, v0, n1, v1, n2, v2, n3, v3;
} GradientG4;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR color;
    u16 normal, v0, v1, v2;
} MaterialF3;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR color;
    u16 normal, v0, v1, v2, v3, unused;
} MaterialF4;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR color;
    u16 n0, v0, n1, v1, n2, v2;
} MaterialG3;

typedef struct {
    u8 out, in, flags, mode;
    CVECTOR color;
    u16 n0, v0, n1, v1, n2, v2, n3, v3;
} MaterialG4;

// The words with texture coordinates have a palette or a texture page in their upper half, as in the packets.
typedef struct {
    u8 out, in, flags, mode;
    u32 u0, u1, u2;
    u16 normal, v0, v1, v2;
} MaterialTF3;

typedef struct {
    u8 out, in, flags, mode;
    u32 u0, u1, u2, u3;
    u16 normal, v0, v1, v2, v3, unused;
} MaterialTF4;

typedef struct {
    u8 out, in, flags, mode;
    u32 u0, u1, u2;
    u16 n0, v0, n1, v1, n2, v2;
} MaterialTG3;

typedef struct {
    u8 out, in, flags, mode;
    u32 u0, u1, u2, u3;
    u16 n0, v0, n1, v1, n2, v2, n3, v3;
} MaterialTG4;

extern s32 g_ObjectMaterial, g_ObjectLight, g_ObjectLightSet;

// A model has its own kind of light or uses the one that is set for all.
#define IS_SHINY(mode) \
    (g_ObjectLightSet == 0 && g_LightMode == (mode)) || (g_ObjectLightSet == 1 && g_ObjectLight == (mode))

// Squares the brightness as often as the material tells.
#define MATERIAL_COLOR(normal, rgb, BLEND) \
    gte_ldv0(&(normal));                   \
    gte_ll();                              \
    for (j = 0; j < power; j++) {          \
        gte_sqr12();                       \
    }                                      \
    BLEND();                               \
    gte_strgb(&(rgb))

#endif
