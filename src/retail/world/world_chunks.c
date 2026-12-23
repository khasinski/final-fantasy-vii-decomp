//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define CHUNK_SIZE 0x2000
#define HALF_VIEW 0x380 // angle

// Marks the chunks around a position that are inside the angle of view. The nearest nine always are
void WorldFindVisibleChunks(VECTOR* position, s32 angle, s32 (*visible)[5]) {
    MATRIX m;
    SVECTOR forward = {0, 0, 0xF000, 0};
    SVECTOR rotation = {0, 0, 0, 0};
    VECTOR offset;
    VECTOR chunk;
    VECTOR leftSide;
    VECTOR rightSide;
    VECTOR left;
    VECTOR right;
    VECTOR origin = {0, 0, 0, 0};
    long flag;
    s16 x;
    s16 z;

    TransMatrix(&m, &origin);
    SetTransMatrix(&m);
    rotation.vy = -angle + HALF_VIEW;
    RotMatrix(&rotation, &m);
    SetRotMatrix(&m);
    RotTrans(&forward, &left, &flag);
    rotation.vy = -angle - HALF_VIEW;
    RotMatrix(&rotation, &m);
    SetRotMatrix(&m);
    RotTrans(&forward, &right, &flag);
    offset.vx = (position->vx & (CHUNK_SIZE - 1)) - CHUNK_SIZE / 2;
    offset.vy = 0;
    offset.vz = (position->vz & (CHUNK_SIZE - 1)) - CHUNK_SIZE / 2;
    chunk.vy = 0;
    for (z = -2; z < 3; z++) {
        for (x = -2; x < 3; x++) {
            if (ABS(x) < 2 && ABS(z) < 2) {
                visible[z + 2][x + 2] = 1;
            } else {
                chunk.vx = x * CHUNK_SIZE - offset.vx;
                chunk.vz = z * CHUNK_SIZE - offset.vz;
                OuterProduct12(&left, &chunk, &leftSide);
                OuterProduct12(&right, &chunk, &rightSide);
                visible[z + 2][x + 2] = leftSide.vy < 0 && rightSide.vy > 0;
            }
        }
    }
}
