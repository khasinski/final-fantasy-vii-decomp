//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"
#include "satan_ground.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[8];
    s16 step;
    s16 stepFrame;
    s16 pad18[4];
} SatanViewEffect;

// Something that moves. The pad of the way counts the frames that are left; when it
// is negative, the way has not been cut into steps yet.
typedef struct {
    SVECTOR value;
    SVECTOR way;
    SVECTOR step;
} SatanMove;

typedef struct {
    VECTOR direction; // the camera looks in
    SatanMove pos;
    SatanMove target;
    SatanMove turn; // of the position about the value
} SatanView;

extern SatanView g_MagicView;
extern SatanViewEffect g_BattleEffectSlots[];
extern SatanViewEffect g_BattleDetachedSlots[];
extern SVECTOR g_BattleCameraPos;

void RotTransSV(SVECTOR* v0, SVECTOR* v1, long* flag);

#define NEXT_STEP()                                                                                                    \
    effect->step++;                                                                                                    \
    effect->stepFrame = 0

#define MOVE(move)                                                                                                     \
    if ((move).way.pad != 0) {                                                                                         \
        if ((move).way.pad < 0) {                                                                                      \
            amount = -(move).way.pad;                                                                                  \
            (move).step.vx = (move).way.vx / amount;                                                                   \
            (move).step.vy = (move).way.vy / amount;                                                                   \
            (move).step.vz = (move).way.vz / amount;                                                                   \
            (move).way.pad = amount;                                                                                   \
        } else {                                                                                                       \
            (move).way.pad--;                                                                                          \
            (move).value.vx += (move).step.vx;                                                                         \
            (move).value.vy += (move).step.vy;                                                                         \
            (move).value.vz += (move).step.vz;                                                                         \
        }                                                                                                              \
    }

// Lives until the camera has come to its end.
void MagicWaitCameraEnd(void) {
    SatanViewEffect* slot;

    if (g_BattlePaused == 0) {
        slot = CURRENT_EFFECT;
        if (g_MagicFlags & SCENE_LEAVE) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

// Not used, like MagicWaitCameraEnd: a camera of its own for the scene, which runs a camera script instead.
void MagicUpdateSatanView(void) {
    SatanViewEffect* effect;
    SVECTOR angle;
    SVECTOR arm;
    MATRIX turn;
    long flag;
    s32 amount; // frames of a move, or how far it goes

    if (g_BattlePaused) {
        SetRotMatrix(&g_MagicGroundMatrix);
        SetTransMatrix(&g_MagicGroundMatrix);
        RotTransSV(&g_MagicView.pos.value, &g_BattleCameraPos, &flag);
        RotTransSV(&g_MagicView.target.value, &g_BattleCameraTarget, &flag);
        return;
    }
    effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
    if (g_MagicFlags & SCENE_SECOND_PART) {
        g_BattleMenuLocked = 0;
        effect->state = EFFECT_DONE;
        return;
    }
    switch (effect->step) {
    case 0:
        g_MagicView.pos.value.vx = -3000;
        g_MagicView.pos.value.vy = -500;
        g_MagicView.pos.value.vz = -9000;
        g_MagicView.target.value.vx = 0;
        g_MagicView.target.value.vy = 0;
        g_MagicView.target.value.vz = 0;
        g_MagicView.turn.value = g_MagicView.target.value;
        g_MagicView.pos.way.pad = g_MagicView.target.way.pad = g_MagicView.turn.way.pad = 0;
        g_BattleMenuLocked = 1;
        effect->step++;
    case 1:
        if (effect->stepFrame < 10) {
            break;
        }
        NEXT_STEP();
    case 2:
        if (effect->stepFrame == 0) {
            g_MagicView.pos.way.vx = 0;
            g_MagicView.pos.way.vy = -3500;
            g_MagicView.pos.way.vz = 0;
            g_MagicView.pos.way.pad = -24;
            g_MagicView.turn.step.vy = 16;
            g_MagicView.turn.way.pad = 160;
        }
        if (g_MagicView.pos.way.pad != 0) {
            break;
        }
        NEXT_STEP();
    case 3:
        if (effect->stepFrame == 0) {
            g_MagicView.turn.step.vy = 16;
            g_MagicView.turn.way.pad = 80;
        }
        if (g_MagicView.pos.way.pad != 0) {
            break;
        }
        NEXT_STEP();
    case 4:
        if (effect->stepFrame == 0) {
            g_MagicView.pos.way.vx = 0;
            g_MagicView.pos.way.vy = -3500;
            g_MagicView.pos.way.vz = 0;
            g_MagicView.pos.way.pad = -32;
            g_MagicView.turn.step.vy = 16;
            g_MagicView.turn.way.pad = 160;
        }
        break;
    case 5:
        if (effect->stepFrame == 0) {
            g_MagicView.pos.value.vx = 3000;
            g_MagicView.pos.value.vy = -2800;
            g_MagicView.pos.value.vz = -10000;
            BattleEffectRegister(MagicWaitCameraEnd);
        }
        if (!(g_MagicFlags & SCENE_SECOND_PART)) {
            break;
        }
        NEXT_STEP();
    case 6:
        if (effect->stepFrame >= 4) {
            g_BattleMenuLocked = 0;
            effect->state = EFFECT_DONE;
            g_MagicFlags |= SCENE_LEAVE;
        }
        break;
    case 7:
    case 8:
    case 9:
        break;
    case 10:
        if (effect->stepFrame == 0) {
            amount = 1600;
            g_MagicView.pos.way.vx = (g_MagicView.direction.vx * amount) >> 12;
            g_MagicView.pos.way.vy = 2000;
            g_MagicView.pos.way.vz = (g_MagicView.direction.vz * amount) >> 12;
            g_MagicView.pos.way.pad = -40;
            g_MagicView.turn.step.vy = 16;
            g_MagicView.turn.way.pad = 80;
            BattleEffectRegister(MagicWaitCameraEnd);
        }
        if (g_MagicFlags & SCENE_SECOND_PART) {
            effect->step = 6;
            effect->stepFrame = 0;
        }
        break;
    }
    MOVE(g_MagicView.pos);
    MOVE(g_MagicView.target);
    if (g_MagicView.turn.way.pad != 0) {
        if (g_MagicView.turn.way.pad < 0) {
            amount = -g_MagicView.turn.way.pad;
            g_MagicView.turn.step.vy = g_MagicView.turn.way.vy / amount;
            g_MagicView.turn.way.pad = amount;
        } else {
            g_MagicView.turn.way.pad--;
            angle.vx = 0;
            angle.vy = g_MagicView.turn.step.vy;
            angle.vz = 0;
            RotMatrix(&angle, &turn);
            arm.vx = g_MagicView.pos.value.vx - g_MagicView.turn.value.vx;
            arm.vy = 0;
            arm.vz = g_MagicView.pos.value.vz - g_MagicView.turn.value.vz;
            ApplyMatrixSV(&turn, &arm, &arm);
            g_MagicView.pos.value.vx = arm.vx + g_MagicView.turn.value.vx;
            g_MagicView.pos.value.vz = arm.vz + g_MagicView.turn.value.vz;
        }
    }
    SetRotMatrix(&g_MagicGroundMatrix);
    SetTransMatrix(&g_MagicGroundMatrix);
    RotTransSV(&g_MagicView.pos.value, &g_BattleCameraPos, &flag);
    RotTransSV(&g_MagicView.target.value, &g_BattleCameraTarget, &flag);
    g_MagicView.direction.vx = g_MagicView.target.value.vx - g_MagicView.pos.value.vx;
    g_MagicView.direction.vy = g_MagicView.target.value.vy - g_MagicView.pos.value.vy;
    g_MagicView.direction.vz = g_MagicView.target.value.vz - g_MagicView.pos.value.vz;
    VectorNormal(&g_MagicView.direction, &g_MagicView.direction);
    effect->frame++;
    effect->stepFrame++;
}
