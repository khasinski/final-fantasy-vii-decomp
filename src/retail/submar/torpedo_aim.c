//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "aim.h"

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

#include "vector.inc"
