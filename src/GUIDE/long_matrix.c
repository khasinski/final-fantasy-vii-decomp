//! PSYQ=3.3 O=1
#include "object.h"

// Unused. Like GuideLongRotation with the 12 fractional bits of MATRIX, but the products of three factors are shifted
// once too often.
void GuideRotation(SVECTOR* angles, MATRIX* m) {
    s32 cx = rcos(angles->vx);
    s32 cy = rcos(angles->vy);
    s32 cz = rcos(angles->vz);
    s32 sx = rsin(angles->vx);
    s32 sy = rsin(angles->vy);
    s32 sz = rsin(angles->vz);

    m->m[0][0] = cy * cz >> 12;
    m->m[0][1] = -cy * sz >> 12;
    m->m[0][2] = sy;
    m->m[1][0] = (((cz * sx >> 12) * sy >> 12) + cx * sz) >> 12;
    m->m[1][1] = (((-sx * sy >> 12) * sz >> 12) + cx * cz) >> 12;
    m->m[1][2] = -cy * sx >> 12;
    m->m[2][0] = (((-cx * cz >> 12) * sy >> 12) + sx * sz) >> 12;
    m->m[2][1] = (((cx * sy >> 12) * sz >> 12) + cz * sx) >> 12;
    m->m[2][2] = cx * cy >> 12;
}

s32 GuideMulLong(s32 a, s32 b) { return (a >> 15) * (b >> 15); }

void GuideLongRotation(SVECTOR* angles, LongMatrix* m) {
    s32 cx = rcos(angles->vx);
    s32 cy = rcos(angles->vy);
    s32 cz = rcos(angles->vz);
    s32 sx = rsin(angles->vx);
    s32 sy = rsin(angles->vy);
    s32 sz = rsin(angles->vz);

    m->m[0][0] = cy * cz << 6;
    m->m[0][1] = -cy * sz << 6;
    m->m[0][2] = sy << 18;
    m->m[1][0] = (cz * sx >> 6) * sy + (cx * sz << 6);
    m->m[1][1] = (-sx * sy >> 6) * sz + (cx * cz << 6);
    m->m[1][2] = -cy * sx << 6;
    m->m[2][0] = (-cx * cz >> 6) * sy + (sx * sz << 6);
    m->m[2][1] = (cx * sy >> 6) * sz + (cz * sx << 6);
    m->m[2][2] = cx * cy << 6;
}

void GuideToLongMatrix(LongMatrix* dst, MATRIX* src) {
    s32 i;

    for (i = 0; i < 9; i++) {
        ((s32*)dst->m)[i] = (u32)((s16*)src->m)[i] << 18;
    }
}

void GuideFromLongMatrix(MATRIX* dst, LongMatrix* src) {
    s32 i;

    for (i = 0; i < 9; i++) {
        ((s16*)dst->m)[i] = ((s32*)src->m)[i] >> 18;
    }
}

#define ROW_BY_COLUMN(row, column)                              \
    (GuideMulLong(left->m[row][0], right->m[0][column]) +       \
     GuideMulLong(left->m[row][1], right->m[1][column]) +       \
     GuideMulLong(left->m[row][2], right->m[2][column]))

// left = left * right
void GuideMulLongMatrix(LongMatrix* left, LongMatrix* right) {
    LongMatrix result;

    result.m[0][0] = ROW_BY_COLUMN(0, 0);
    result.m[0][1] = ROW_BY_COLUMN(0, 1);
    result.m[0][2] = ROW_BY_COLUMN(0, 2);
    result.m[1][0] = ROW_BY_COLUMN(1, 0);
    result.m[1][1] = ROW_BY_COLUMN(1, 1);
    result.m[1][2] = ROW_BY_COLUMN(1, 2);
    result.m[2][0] = ROW_BY_COLUMN(2, 0);
    result.m[2][1] = ROW_BY_COLUMN(2, 1);
    result.m[2][2] = ROW_BY_COLUMN(2, 2);
    *left = result;
}
