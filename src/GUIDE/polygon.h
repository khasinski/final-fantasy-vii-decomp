// The routines that draw the polygons of a model without dividing them.
#ifndef GUIDE_POLYGON_H
#define GUIDE_POLYGON_H

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <libgs.h>
#include <inline_c.h>

// A color or a tag in one access.
#define WORD(value) (*(u32*)&(value))

// The work area in the scratchpad.
typedef struct {
    CVECTOR color;
    s32 unknown04[2];
    s32 shift;
    GsOT_TAG* table;
    s32 unknown14;
    long depth;
    s32 unknown1C[2];
    long flag3; // of triangles
    long flag4; // of quadrangles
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

#endif
