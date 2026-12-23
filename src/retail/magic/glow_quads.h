#ifndef RETAIL_MAGIC_GLOW_QUADS_H
#define RETAIL_MAGIC_GLOW_QUADS_H

#include <common.h>
#include <libgpu.h>
#include <psxsdk/inline_c.h>

// The work area holds other data between the fields used here, by overlay.
#ifndef GLOW_UNK20_SIZE
#define GLOW_UNK20_SIZE 8
#define GLOW_UNK2_SIZE 104
#define GLOW_UNK3_SIZE 132
#endif

typedef struct {
    u16 v[4]; // byte offsets into the vertex list
    struct {
        u8 level; // 0 leaves the corner black, 128 shows the full colour
        u8 pad[3];
    } corner[4];
} GlowFace;

typedef struct {
    s32 count;
    GlowFace faces[1];
} GlowFaceList;

typedef struct {
    u8* model; // byte size of the vertices, vertices, then the faces
    u_long* ot;
    s32 shift;
    POLY_G4* prim;
    s32 header; // upper half of the word before the faces
    s32 area;
    s32 unk18;
    s32 otz;
    u8 unk20[GLOW_UNK20_SIZE];
    SVECTOR v[4];
    u8 unk2[GLOW_UNK2_SIZE];
    CVECTOR shaded;
    u8 unk3[GLOW_UNK3_SIZE];
    CVECTOR color;
    CVECTOR farColor;
} GlowWork;

void* MagicAddGlowQuads(GlowWork* work, u8* vertices, GlowFaceList* list, s32 fade);
void* MagicAddGlowModel(GlowWork* work, s32 fade);

#endif
