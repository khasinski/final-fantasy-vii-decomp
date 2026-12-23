//! PSYQ=3.3 CC1=2.6.3

#include "wrap_cylinder.h"

extern WrapEntry g_MagicWrapFaces[];

// Stretches a texture once around a cylinder made of a row of quads: sorts the quads
// by their angle and hands out the width of the texture in order.
void* MagicWrapFaces(WrapWork* work, u8* vertices, WrapFaceList* list) {
    WrapFace* face;
    s32 count;
    s32 n; // angle of a quad, then quads in a row
    s32 x, y, z;
    s32 i;
    s32 j; // in the last loop, the edge the next quad starts from
    s32 right;
    s32 swap; // in the last loop, the edge the quad ends at
    s32 rest;

    work->forward.vx = 0;
    work->forward.vy = 0;
    work->forward.vz = -0x1000;
    count = list->count;
    face = list->faces;
    for (i = 0; i < count; i++, face++) {
        SVECTOR* v = (SVECTOR*)(vertices + face->v[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR*)(vertices + face->v[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR*)(vertices + face->v[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR*)(vertices + face->v[3]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        face->u0 = face->u1 = face->u2 = face->u3 = 0;
        x /= 4;
        // The height of the middle is not used, but the original computes it.
        y /= 4;
        z /= 4;
        work->direction.vx = x;
        work->direction.vy = 0;
        work->direction.vz = z;
        VectorNormal(&work->direction, &work->direction);
        n = MagicGetRotationAxis(&work->forward, &work->direction, &work->axis);
        if (work->axis.vy > 0) {
            n = 0x1000 - n;
        }
        g_MagicWrapFaces[i].angle = n;
        g_MagicWrapFaces[i].face = i;
        g_MagicWrapFaces[i].upper = 0;
    }
    n = count;
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            if (g_MagicWrapFaces[i].angle > g_MagicWrapFaces[j].angle) {
                swap = ENTRY_WORD(g_MagicWrapFaces[i]);
                ENTRY_WORD(g_MagicWrapFaces[i]) = ENTRY_WORD(g_MagicWrapFaces[j]);
                ENTRY_WORD(g_MagicWrapFaces[j]) = swap;
            }
        }
    }
    j = 255;
    rest = 256 % n;
    face = list->faces;
    for (i = 0; i < n; i++) {
        y = g_MagicWrapFaces[i].face;
        if (i < n - rest) {
            swap = j - 256 / n;
        } else {
            swap = j - 256 / n - 1;
            if (swap < 0) {
                swap = 0;
            }
        }
        right = j;
        j = swap;
        face[y].u0 = face[y].u1 = right;
        face[y].u2 = face[y].u3 = j;
        face[y].v0 = face[y].v2 = 0xFF;
        face[y].v1 = face[y].v3 = 0x80;
    }
    return face;
}
