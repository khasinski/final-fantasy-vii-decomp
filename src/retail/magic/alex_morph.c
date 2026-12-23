//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

// The way from one pose of a model to its present one.
void MagicCalcMorphDeltas(AlexVertBuf* model, SVECTOR* target, SVECTOR* deltas) {
    s16 d;
    s32 count = model->byteSize / (s32)sizeof(SVECTOR);
    SVECTOR* vert = model->verts;
    s32 i;

    for (i = 0; i < count; i++) {
        d = vert->vx - target->vx;
        deltas->vx = d;
        d = vert->vy - target->vy;
        deltas->vy = d;
        d = vert->vz - target->vz;
        deltas->vz = d;
        vert++;
        target++;
        deltas++;
    }
}

// Puts the model at a point of this way; at 0x1000 it has reached the pose.
void MagicApplyMorph(AlexVertBuf* model, SVECTOR* target, SVECTOR* deltas, s32 progress) {
    s16 d;
    s32 count = model->byteSize / (s32)sizeof(SVECTOR);
    SVECTOR* vert = model->verts;
    s32 i;

    progress = 0x1000 - progress;
    for (i = 0; i < count; i++) {
        d = target->vx + ((deltas->vx * progress) >> 12);
        vert->vx = d;
        d = target->vy + ((deltas->vy * progress) >> 12);
        vert->vy = d;
        d = target->vz + ((deltas->vz * progress) >> 12);
        vert->vz = d;
        vert++;
        target++;
        deltas++;
    }
}
