//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/submar.h"
#include "../../../src/retail/submar/gte.h"

// NONMATCHING: the original has the root of SubLengthXZ in t4 to t6, the compiler takes a0, a1, v0 and v1
// (23 lines differ, 3 without the registers; same size). It matches only with variables pinned to these registers.

typedef struct {
    /* 0x00 */ VECTOR dir;
    /* 0x10 */ VECTOR side;
} AimWork;

#define AIM_WORK ((AimWork*)0x1F800000)

// The root of the squares that the GTE has for X and Z.
static inline s32 SubLengthXZ(void) {
    s32 square;
    s32 shift;
    s32 zeros;

    __asm__ volatile("mfc2 %0,$25; mfc2 %1,$27; nop" : "=r"(square), "=r"(shift));
    square += shift;
    gte_mtc2(square, 30);
    __asm__ volatile("nop; nop; mfc2 %0,$31; nop" : "=r"(zeros));
    zeros = (zeros >> 1) << 1;
    shift = (31 - zeros) / 2;
    if (zeros == 32) {
        square = 0;
    }
    if (zeros < 24) {
        square >>= 24 - zeros;
    } else {
        square <<= zeros - 24;
    }
    return (g_SubSqrt[square - 64] << shift) >> 12;
}

// Turns the torpedoes to their targets.
void SubAimTorpedoes(void) {
    SubTorpedo* torpedo;
    AimWork* work;
    VECTOR* axis;
    s32 x;
    s32 yz;

    work = AIM_WORK;
    torpedo = g_SubTorpedoes;
    do {
        work->dir.vx = (torpedo->targetPos.vx - torpedo->pos.vx) >> 12;
        work->dir.vy = (torpedo->targetPos.vy - torpedo->pos.vy) >> 12;
        work->dir.vz = (torpedo->targetPos.vz - torpedo->pos.vz) >> 12;
        torpedo->targetDist = SubNormalize(&work->dir);

        // The outer product of the direction and the first axis that is not parallel to it.
        x = work->dir.vx;
        yz = work->dir.vy;
        gte_ctc2(x, 0);
        gte_ctc2(yz, 2);
        yz = work->dir.vz;
        gte_ctc2(yz, 4);
        axis = &g_SubUp;
        gte_ldlvl3(axis);
        gte_op0();
        gte_stmac(&work->side);
        if (SubNormalize(&work->side) == 0) {
            axis = &g_SubAxisZ;
            gte_ldlvl3(axis);
            gte_op0();
            gte_stmac(&work->side);
            if (SubNormalize(&work->side) == 0) {
                axis = &g_SubAxisX;
                gte_ldlvl3(axis);
                gte_op0();
                gte_stmac(&work->side);
                SubNormalize(&work->side);
            }
        }


        gte_ldflat(&work->dir);
        gte_sqr0();
        torpedo->targetRot.vx = -SubAtan2(work->dir.vy, SubLengthXZ());
        torpedo->targetRot.vy = -SubAtan2(work->side.vz, work->side.vx);
        torpedo->targetRot.vz = 0;
        torpedo++;
    } while (torpedo < &g_SubTorpedoes[SUB_TORPEDOES]);
}
