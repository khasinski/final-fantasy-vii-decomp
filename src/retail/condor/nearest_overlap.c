//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x03];
    /* 0x05 */ u8 unk05;
    /* 0x06 */ u8 pad06[0x1C];
    /* 0x22 */ u8 width;
    /* 0x23 */ u8 height;
    /* 0x24 */ u8 pad24[0x24];
    /* 0x48 */ s16 x;
    /* 0x4A */ s16 y;
    /* 0x4C */ u8 pad4C[0x2C];
} CondorUnit;

typedef struct {
    /* 0x0 */ CondorUnit* unit;
    /* 0x4 */ s16 idx;
    /* 0x6 */ s16 pad06;
} CondorHitEntry;

extern CondorUnit g_CondorUnits[];
extern CondorHitEntry g_CondorHitList[];
extern s16 g_CondorOverlapCount;

s16 CondorFindNearestOverlap(CondorUnit* self, s16 start, s16 end) {
    CondorUnit* other;
    s16 i;
    s16 minDist;
    s16 bestIdx;
    s32 halfW;
    s16 dx;
    s16 dy;

    g_CondorOverlapCount = 0;
    minDist = 0x4000;
    bestIdx = -1;
    other = &g_CondorUnits[start];
    for (i = start; i < end; i++, other++) {
        if (other->flags == 0) {
            continue;
        }
        if (other->y < self->y) {
            if (other->y < self->y - self->height) {
                continue;
            }
        } else {
            if (self->y < other->y - other->height) {
                continue;
            }
        }
        halfW = (other->width + self->width) >> 1;
        if (other->x < self->x) {
            if (other->x < self->x - halfW) {
                continue;
            }
        } else {
            if (self->x < other->x - halfW) {
                continue;
            }
        }
        if (other == self) {
            continue;
        }
        if (other->unk05 != 0) {
            continue;
        }
        g_CondorHitList[g_CondorOverlapCount].unit = other;
        g_CondorHitList[g_CondorOverlapCount].idx = i;
        g_CondorOverlapCount++;
        dx = other->x - self->x;
        if (dx < 0) {
            dx = -dx;
        }
        dy = other->y - self->y;
        if (dy < 0) {
            dy = -dy;
        }
        if (dx > dy) {
            dx = dy;
        }
        if (dx < minDist) {
            minDist = dx;
            bestIdx = i;
        }
    }
    return bestIdx;
}
