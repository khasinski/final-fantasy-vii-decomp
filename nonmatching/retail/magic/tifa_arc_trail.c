//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

s32 MagicVectorAngle(VECTOR* a, VECTOR* b, VECTOR* axis);
void MagicAxisRotation(s32 angle, MATRIX* m, VECTOR* axis);
void TifaRingPush(TifaRingBuf* ring, s32 value);

void TifaPushArcTrail(TifaRingBuf* ring, SVECTOR* buf, SVECTOR* endPos, SVECTOR* center, s32 angleStep) {
    SVECTOR unused[3]; // Original function reserves 24 unused stack bytes before the vectors.
    VECTOR v0;
    VECTOR v1;
    VECTOR axis;
    VECTOR rot;
    MATRIX mat;
    s32 i;
    s32 steps;
    s32 r0;
    s32 r1;
    s32 rStep;
    SVECTOR* prev;

    if (ring->count != 0) {
        prev = (SVECTOR*)ring->entries[ring->lastHead];
        v0.vx = prev->vx - center->vx;
        v0.vy = prev->vy - center->vy;
        v0.vz = prev->vz - center->vz;
        r0 = SquareRoot0(VectorNormal(&v0, &v0));

        v1.vx = endPos->vx - center->vx;
        v1.vy = endPos->vy - center->vy;
        v1.vz = endPos->vz - center->vz;
        r1 = SquareRoot0(VectorNormal(&v1, &v1));

        steps = MagicVectorAngle(&v0, &v1, &axis) / angleStep;
        if (steps >= 2) {
            if (steps >= 4) {
                steps--;
            }
            rStep = (r1 - r0) / steps;
            for (i = 1; i < steps; i++) {
                MagicAxisRotation(i * angleStep, &mat, &axis);
                ApplyMatrixLV(&mat, &v0, &rot);
                r0 += rStep;
                buf[ring->head].vx = ((r0 * rot.vx) >> 12) + center->vx;
                buf[ring->head].vy = ((r0 * rot.vy) >> 12) + center->vy;
                buf[ring->head].vz = ((r0 * rot.vz) >> 12) + center->vz;
                TifaRingPush(ring, (s32)&buf[ring->head]);
            }
        }
    }
    buf[ring->head] = *endPos;
    TifaRingPush(ring, (s32)&buf[ring->head]);
}

void TifaPushArcTrailAlt(TifaRingBuf* ring, SVECTOR* buf, SVECTOR* endPos, SVECTOR* center, s32 angleStep) {
    SVECTOR unused[3]; // Original function reserves 24 unused stack bytes before the vectors.
    VECTOR v0;
    VECTOR v1;
    VECTOR axis;
    VECTOR rot;
    MATRIX mat;
    s32 i;
    s32 steps;
    s32 r0;
    s32 r1;
    s32 rStep;
    SVECTOR* prev;

    if (ring->count != 0) {
        prev = (SVECTOR*)ring->entries[ring->lastHead];
        v0.vx = prev->vx - center->vx;
        v0.vy = prev->vy - center->vy;
        v0.vz = prev->vz - center->vz;
        r0 = SquareRoot0(VectorNormal(&v0, &v0));

        v1.vx = endPos->vx - center->vx;
        v1.vy = endPos->vy - center->vy;
        v1.vz = endPos->vz - center->vz;
        r1 = SquareRoot0(VectorNormal(&v1, &v1));

        steps = MagicVectorAngle(&v0, &v1, &axis) / angleStep;
        if (steps >= 2) {
            if (steps >= 4) {
                steps--;
            }
            rStep = (r1 - r0) / steps;
            for (i = 1; i < steps; i++) {
                MagicAxisRotation(i * angleStep, &mat, &axis);
                ApplyMatrixLV(&mat, &v0, &rot);
                r0 += rStep;
                buf[ring->head].vx = ((r0 * rot.vx) >> 12) + center->vx;
                buf[ring->head].vy = ((r0 * rot.vy) >> 12) + center->vy;
                buf[ring->head].vz = ((r0 * rot.vz) >> 12) + center->vz;
                TifaRingPush(ring, (s32)&buf[ring->head]);
            }
        }
    }
    buf[ring->head] = *endPos;
    TifaRingPush(ring, (s32)&buf[ring->head]);
}
