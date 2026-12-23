//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

typedef struct {
    s16 sine;
    s16 cosine;
} SubAngle;

// Makes the axes of a torpedo from its three angles.
void SubRotTorpedo(SVECTOR* rot, MATRIX* axes) {
    s32 unused; // only takes its place on the stack, as in the original
    u32 entry;

    {
        s32 sine;
        s32 cosine;

        entry = SUB_SINCOS(rot->vx);
        gte_ctc2(0, 1);
        cosine = entry >> 16;
        sine = entry & 0xFFFF;
        gte_ctc2(0x1000, 0);
        entry = (-sine << 16) | cosine;
        gte_ctc2(entry, 2);
        entry = sine << 16;
        gte_ctc2(entry, 3);
        gte_ctc2(cosine, 4);
    }
    {
        s32 sine;
        s32 cosine;

        entry = SUB_SINCOS(rot->vz);
        gte_mtc2(0, 1);
        cosine = entry >> 16;
        sine = entry & 0xFFFF;
        entry = cosine | (sine << 16);
        gte_mtc2(entry, 0);
        gte_rtv0();
        sine = -sine;
        cosine <<= 16;
        sine &= 0xFFFF;
        entry = cosine | sine;
        gte_mtc2(entry, 2);
        gte_mtc2(0, 3);
        gte_mtc2(0, 4);
        gte_mtc2(0x1000, 5);
        gte_rtnext(GTE_RTV1_B, 0, 1);
        gte_rtnext(GTE_RTV2_B, 2, 3);
        gte_rtnext("", 4, 5);
    }
    {
        u32 entry = SUB_SINCOS(rot->vy);
        s32 sine;
        s32 cosine;
        s32 one = 0x1000;

        sine = entry & 0xFFFF;
        cosine = entry >> 16;
        gte_ctc2(cosine, 0);
        gte_ctc2(sine, 1);
        gte_ctc2(one, 2);
        sine = -sine & 0xFFFF;
        gte_ctc2(sine, 3);
        gte_ctc2(cosine, 4);
        gte_rtv0();
        gte_rtstore(GTE_RTV1_B, axes, 0, 2, 4);
        gte_rtstore(GTE_RTV2_B, axes, 8, 10, 12);
        gte_rtstore("", axes, 16, 18, 20);
    }
}

// One step of a rotation toward another one: a sixteenth of the way, more when little is left.
#define TURN_STEP(step, turn)                                                                     \
    if (turn > 0) {                                                                               \
        step = turn >> 4;                                                                         \
        if (step == 0) {                                                                          \
            step = turn >> 3;                                                                     \
            if (step == 0) {                                                                      \
                step = turn >> 2;                                                                 \
                if (step == 0) {                                                                  \
                    step = turn / 2;                                                              \
                    if (step == 0) {                                                              \
                        step = turn;                                                              \
                    }                                                                             \
                }                                                                                 \
            }                                                                                     \
        }                                                                                         \
    } else if (turn < 0) {                                                                        \
        step = (turn + 15) >> 4;                                                                  \
        if (step == 0) {                                                                          \
            step = (turn + 7) >> 3;                                                               \
            if (step == 0) {                                                                      \
                step = (turn + 3) >> 2;                                                           \
                if (step == 0) {                                                                  \
                    step = turn / 2;                                                              \
                    if (step == 0) {                                                              \
                        step = turn;                                                              \
                    }                                                                             \
                }                                                                                 \
            }                                                                                     \
        }                                                                                         \
    }

// Turns a torpedo one step toward its target and lets it come to its speed.
void SubSteerTorpedo(SubTorpedo* torpedo) {
    s32 angle;
    s32 turn;
    s32 goal;
    s32 step;
    s32 product;
    s32 depth;
    s32 xy;
    s32 zz;
    SubAngle* pitch;
    SubAngle* yaw;
    s32 cosine;
    s16 sine;
    s16 yawCosine;
    s16 yawSine;
    SVECTOR* v;

    step = 0;
    goal = (torpedo->targetRot.vx + 0x1000) & 0xFFF;
    angle = (torpedo->rot.vx + 0x1000) & 0xFFF;
    turn = goal - angle;
    if (turn > 0x800) {
        turn -= 0x1000;
    }
    if (turn < -0x800) {
        turn += 0x1000;
    }
    TURN_STEP(step, turn);
    angle += step;
    if (angle > 0x800) {
        angle -= 0x1000;
    }
    if (angle < -0x800) {
        angle += 0x1000;
    }
    torpedo->rot.vx = angle;

    goal = (torpedo->targetRot.vy + 0x1000) & 0xFFF;
    angle = (torpedo->rot.vy + 0x1000) & 0xFFF;
    turn = goal - angle;
    if (turn > 0x800) {
        turn -= 0x1000;
    } else if (turn < -0x800) {
        turn += 0x1000;
    }
    TURN_STEP(step, turn);
    angle += step;
    if (angle > 0x800) {
        angle -= 0x1000;
    }
    if (angle < -0x800) {
        angle += 0x1000;
    }
    torpedo->rot.vy = angle;

    torpedo->rot.vz = (torpedo->rot.vz + 0x100) & 0xFFF;
    SubRotTorpedo(&torpedo->rot, (MATRIX*)&torpedo->right);

    pitch = (SubAngle*)&g_SubSinCos[(torpedo->targetRot.vx + 0x1000) & 0xFFF];
    yaw = (SubAngle*)&g_SubSinCos[(torpedo->targetRot.vy + 0x1000) & 0xFFF];
    cosine = pitch->cosine;
    yawSine = yaw->sine;
    yawCosine = yaw->cosine;
    sine = pitch->sine;
    product = cosine * yawSine;
    torpedo->targetDir.vx = product >> 12;
    torpedo->targetDir.vy = -sine;
    depth = cosine * yawCosine;
    torpedo->targetDir.vz = depth >> 12;

    // How well it already goes to the target.
    v = &torpedo->targetDir;
    xy = (u16)torpedo->dir.vx | (torpedo->dir.vy << 16);
    zz = (u16)torpedo->dir.vz;
    gte_ctc2(xy, 8);
    gte_ctc2(zz, 9);
    gte_ldv0(v);
    gte_llv0();
    gte_readmac1(product);
    torpedo->aim = product;

    torpedo->cell = ((torpedo->pos.vx >> 12) + 0x800) / SUB_CELL_SIZE +
                    (0x800 - (torpedo->pos.vz >> 12)) / SUB_CELL_SIZE * SUB_MAP_SIDE;
    {
        s32 speed = torpedo->speed;
        s32 change = torpedo->maxSpeed - speed;

        if (change > 4) {
            speed += change / 4;
        } else if (change > 0) {
            speed++;
        } else if (change < 0) {
            speed--;
        }
        torpedo->speed = speed;
    }
}
