//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

void MagicCalcMorphDeltas(AlexVertBuf* buf, SVECTOR* target, SVECTOR* deltas) {
    s32 count = buf->byteSize / (s32)sizeof(SVECTOR);
    s32 i;

    for (i = 0; i < count; i++) {
        deltas[i].vx = buf->verts[i].vx - target[i].vx;
        deltas[i].vy = buf->verts[i].vy - target[i].vy;
        deltas[i].vz = buf->verts[i].vz - target[i].vz;
    }
}

void MagicApplyMorph(AlexVertBuf* buf, SVECTOR* target, SVECTOR* deltas, s32 t) {
    s32 count = buf->byteSize / (s32)sizeof(SVECTOR);
    s32 inv = 0x1000 - t;
    s32 i;

    for (i = 0; i < count; i++) {
        buf->verts[i].vx = target[i].vx + ((deltas[i].vx * inv) >> 12);
        buf->verts[i].vy = target[i].vy + ((deltas[i].vy * inv) >> 12);
        buf->verts[i].vz = target[i].vz + ((deltas[i].vz * inv) >> 12);
    }
}
