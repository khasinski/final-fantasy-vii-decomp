//! PSYQ=3.3 CC1=2.6.3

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
    s32 unk0;
    u_long* ot;
    s32 shift;
    POLY_G4* prim;
    s32 unk10;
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

// The corner fades from black to the colour by its own level, then to the far colour.
#define GLOW_CORNER(field, n)                                                                                          \
    if (face->corner[n].level != 0) {                                                                                  \
        depth = 4096 - face->corner[n].level * 32;                                                                     \
        SetFarColor(0, 0, 0);                                                                                          \
        gte_ldrgb(&work->color);                                                                                       \
        gte_lddp(depth);                                                                                               \
        gte_dpcs();                                                                                                    \
        gte_strgb(&work->shaded);                                                                                      \
        SetFarColor(work->farColor.r, work->farColor.g, work->farColor.b);                                             \
        gte_ldrgb(&work->shaded);                                                                                      \
        gte_lddp(fade);                                                                                                \
        gte_dpcs();                                                                                                    \
        gte_strgb(&prim->field);                                                                                       \
    } else {                                                                                                           \
        *(u32*)&prim->field = 0;                                                                                       \
    }

// Draws a list of semi-transparent shaded quads, visible from both sides. Returns
// what follows the list.
void* MagicAddGlowQuads(GlowWork* work, u8* vertices, GlowFaceList* list, s32 fade) {
    s32 count = list->count;
    s32 i;
    s32 shift = 14 - work->shift;
    GlowFace* face = list->faces;
    POLY_G4* prim = work->prim;
    s32 depth;

    for (i = 0; i < count; i++, face++) {
        work->v[0] = *(SVECTOR*)(vertices + face->v[0]);
        work->v[1] = *(SVECTOR*)(vertices + face->v[1]);
        work->v[2] = *(SVECTOR*)(vertices + face->v[2]);
        work->v[3] = *(SVECTOR*)(vertices + face->v[3]);
        gte_ldv3(&work->v[0], &work->v[1], &work->v[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&work->area);
        if (work->area != 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_ldv0(&work->v[3]);
            gte_rtps();
            gte_stsxy(&prim->x3);
            gte_avsz4();
            gte_stotz(&work->otz);
            GLOW_CORNER(r0, 0);
            GLOW_CORNER(r1, 1);
            GLOW_CORNER(r2, 2);
            GLOW_CORNER(r3, 3);
            setlen(prim, 8);
            prim->code = 0x3A;
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->prim = prim;
    return face;
}
