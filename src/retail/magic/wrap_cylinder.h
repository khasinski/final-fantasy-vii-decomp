#ifndef RETAIL_MAGIC_WRAP_CYLINDER_H
#define RETAIL_MAGIC_WRAP_CYLINDER_H

#include <common.h>
#include <libgte.h>
#include "spad_stack.h"

typedef struct {
    u16 v[4]; // byte offsets into the vertex list
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u8 u2, v2;
    u8 u3, v3;
    u16 pad;
} WrapFace;

typedef struct {
    s32 count;
    WrapFace faces[1];
} WrapFaceList;

typedef struct {
    s16 angle;
    u8 face;
    u8 upper; // row of the quad
} WrapEntry;

typedef struct {
    u8* model; // byte size of the vertices, vertices, then the faces
    u_long* ot;
    s32 shift;
    void* prim;
    s32 header; // upper half of the word before the faces
    u8 pad14[0x9C - 0x14];
    VECTOR forward;
    VECTOR direction;
    VECTOR axis;
} WrapWork;

#define ENTRY_WORD(entry) (*(s32*)&(entry))
#define WRAP_FACES 24

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void* MagicWrapFaces(WrapWork* work, u8* vertices, WrapFaceList* list);
void* MagicWrapPillar(WrapWork* work);

#endif
