//! PSYQ=3.6 CC1=2.6.3
#include "effect.h"

typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[1];
} MagicShapeModel;

// How far the model is from the shape that it is going to have.
void MagicStartShape(MagicShapeModel* model, SVECTOR* shape, SVECTOR* deltas) {
    s32 count = model->size / (s32)sizeof(SVECTOR);
    SVECTOR* vertex = model->vertices;
    s32 i;

    for (i = 0; i < count; i++) {
        deltas->vx = vertex->vx - shape->vx;
        deltas->vy = vertex->vy - shape->vy;
        deltas->vz = vertex->vz - shape->vz;
        vertex++;
        shape++;
        deltas++;
    }
}

void MagicBlendShape(MagicShapeModel* model, SVECTOR* shape, SVECTOR* deltas, s32 amount) {
    s32 count = model->size / (s32)sizeof(SVECTOR);
    SVECTOR* vertex = model->vertices;
    s32 i;

    amount = 0x1000 - amount;
    for (i = 0; i < count; i++) {
        vertex->vx = shape->vx + (deltas->vx * amount >> 12);
        vertex->vy = shape->vy + (deltas->vy * amount >> 12);
        vertex->vz = shape->vz + (deltas->vz * amount >> 12);
        vertex++;
        shape++;
        deltas++;
    }
}
