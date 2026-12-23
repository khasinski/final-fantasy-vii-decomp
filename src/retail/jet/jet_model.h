#ifndef JET_MODEL_H
#define JET_MODEL_H

#include <game.h>

#define COPY_MATRIX(to, from)                                                                                          \
    (to)->m[0][0] = (from)->m[0][0];                                                                                   \
    (to)->m[0][1] = (from)->m[0][1];                                                                                   \
    (to)->m[0][2] = (from)->m[0][2];                                                                                   \
    (to)->m[1][0] = (from)->m[1][0];                                                                                   \
    (to)->m[1][1] = (from)->m[1][1];                                                                                   \
    (to)->m[1][2] = (from)->m[1][2];                                                                                   \
    (to)->m[2][0] = (from)->m[2][0];                                                                                   \
    (to)->m[2][1] = (from)->m[2][1];                                                                                   \
    (to)->m[2][2] = (from)->m[2][2];                                                                                   \
    (to)->t[0] = (from)->t[0];                                                                                         \
    (to)->t[1] = (from)->t[1];                                                                                         \
    (to)->t[2] = (from)->t[2]

typedef struct {
    /* 0x00 */ SVECTOR v0;
    /* 0x08 */ SVECTOR v1;
    /* 0x10 */ SVECTOR v2;
    /* 0x18 */ CVECTOR c0;
    /* 0x1C */ CVECTOR c1;
    /* 0x20 */ CVECTOR c2;
} JetTriangle; // size: 0x24

// HIGHWAY draws these with HighwayDrawDepthFT3. The words with the texture go to the packet as they are.
typedef struct {
    /* 0x00 */ SVECTOR v0;
    /* 0x08 */ SVECTOR v1;
    /* 0x10 */ SVECTOR v2;
    /* 0x18 */ s32 reserved18;
    /* 0x1C */ u32 uv0Clut;
    /* 0x20 */ u32 uv1TPage;
    /* 0x24 */ u32 uv2;
} JetTexturedTriangle; // size: 0x28

typedef struct {
    /* 0x00 */ s16 polyCount;
    /* 0x02 */ s16 unused2; // only cleared
    /* 0x04 */ s16 triCount;
    /* 0x06 */ s16 texturedTriCount;
    /* 0x08 */ s16 unused8; // only cleared
    /* 0x0A */ s16 : 16;
    /* 0x0C */ JetTriangle* tris;
    /* 0x10 */ JetTexturedTriangle* texturedTris;
    /* 0x14 */ s16 boundsMaxX;
    /* 0x16 */ s16 boundsMinX;
    /* 0x18 */ s16 boundsMaxZ;
    /* 0x1A */ s16 boundsMinZ;
    /* 0x1C */ s16 radius;
    /* 0x1E */ s16 : 16;
} JetModel; // size: 0x20

// Argument block for the GTE renderers in project.s.
typedef struct {
    /* 0x0 */ JetTriangle* tris;
    /* 0x4 */ POLY_G3* prim;
    /* 0x8 */ OT_TYPE* ot;
    /* 0xC */ JetModel* model;
} JetModelDrawArgs; // size: 0x10

// A model with its place in the scene. The nodes of every depth below the root node form a list, between a head and a
// tail that JetNodesInit links.
typedef struct JetNode {
    /* 0x00 */ JetModel* model;
    /* 0x04 */ MATRIX m;
    /* 0x24 */ struct JetNode* parent;
    /* 0x28 */ s16 modelId;
    /* 0x2A */ s16 index;
    /* 0x2C */ u16 depth;
    /* 0x2E */ char pad2E[2];
    /* 0x30 */ struct JetNode* prev;
    /* 0x34 */ struct JetNode* next;
} JetNode; // size: 0x38

#endif
