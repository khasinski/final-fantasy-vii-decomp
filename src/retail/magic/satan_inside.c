//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Is the point above the triangle?
s32 MagicIsInside(SVECTOR* point, SVECTOR* a, SVECTOR* b, SVECTOR* c) {
    s32 ab;
    s32 bc;
    s32 ca;

    ab = (point->vx - a->vx) * (a->vz - b->vz) + (point->vz - a->vz) * (b->vx - a->vx);
    bc = (point->vx - b->vx) * (b->vz - c->vz) + (point->vz - b->vz) * (c->vx - b->vx);
    ca = (point->vx - c->vx) * (c->vz - a->vz) + (point->vz - c->vz) * (a->vx - c->vx);
    if (ab == 0) {
        ab = -1;
    }
    if (bc == 0) {
        bc = -1;
    }
    if (ca == 0) {
        ca = -1;
    }
    ab = ab & bc & ca;
    return (u32)ab >> 31;
}
