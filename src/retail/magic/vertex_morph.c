//! PSYQ=3.3 CC1=2.6.3
#include "vertex_morph.h"

// How far every vertex of a model is from that of another one.
void MagicGetVertexDeltas(s32* from, SVECTOR* to, SVECTOR* deltas) {
    s32 count = from[0] / 8;
    s32 i;
    SVECTOR* vertex = (SVECTOR*)(from + 1);

    for (i = 0; i < count; i++) {
        deltas->vx = vertex->vx - to->vx;
        deltas->vy = vertex->vy - to->vy;
        deltas->vz = vertex->vz - to->vz;
        vertex++;
        to++;
        deltas++;
    }
}

// 0 is the model itself, 0x1000 the other one.
void MagicMorphVertices(s32* model, SVECTOR* to, SVECTOR* deltas, s32 progress) {
    s32 count = model[0] / 8;
    s32 i;
    SVECTOR* vertex = (SVECTOR*)(model + 1);

    progress = 0x1000 - progress;
    for (i = 0; i < count; i++) {
        vertex->vx = to->vx + ((deltas->vx * progress) >> 12);
        vertex->vy = to->vy + ((deltas->vy * progress) >> 12);
        vertex->vz = to->vz + ((deltas->vz * progress) >> 12);
        vertex++;
        to++;
        deltas++;
    }
}
