//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[1];
} MagicVertexList;

// How far every vertex of a model is from that of another one.
void MagicGetVertexDeltas(MagicVertexList* from, SVECTOR* to, SVECTOR* deltas) {
    s32 unused;
    s32 count = from->size / 8;
    s32 i;
    SVECTOR* vertex = from->vertices;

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
void MagicMorphVertices(MagicVertexList* model, SVECTOR* to, SVECTOR* deltas, s32 progress) {
    s32 unused;
    s32 count = model->size / 8;
    s32 i;
    SVECTOR* vertex = model->vertices;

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
