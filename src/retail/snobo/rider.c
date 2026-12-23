//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "rider.h"
#include "tmd.h"
#include <inline_o.h>

#ifdef SNOW_SECOND_COURSE
#define SNOW_SHADOW_MODEL 0xAD
#else
#define SNOW_SHADOW_MODEL 0x110
#endif

// Takes the rider, a flag for the first frame and the work area. Few states need all of them.
typedef void (*SnowRiderState)();

extern MATRIX g_SnowModelMatrix;
extern u8 g_SnowShadowVisible;
#ifdef SNOW_VARIABLE_POSE
extern SnowScriptData g_SnowRiderScripts[];
#endif

void SnowStateScript();
void SnowStateIdle();
void SnowStatePush();
void SnowStateJump();
void SnowStateTrick();
void SnowStateTumble();
void SnowStateCrash();
void SnowStateFall();
void SnowStateDown();
void SnowStateReady();
void SnowStateTurnLeft();
void SnowStateTurnRight();
void SnowStateHold();
void SnowStateCrouch();
void SnowStateSpinLeft();
void SnowStateSpinRight();
#ifdef SNOW_SECOND_COURSE
void SnowStateStopped();
void SnowStateTurnToStop();
#else
void SnowStateNone();
#endif

SnowRiderState g_SnowRiderStates[SNOW_STATE_COUNT] = {
#ifdef SNOW_SECOND_COURSE
    SnowStateStopped,
#else
    SnowStateScript,
#endif
    SnowStateIdle,
    SnowStatePush,
    SnowStateJump,
    SnowStateJump,
    SnowStateJump,
    SnowStateTrick,
    SnowStateIdle,
    SnowStateTumble,
    SnowStateTumble,
    SnowStateCrash,
    SnowStateFall,
    SnowStateCrash,
    SnowStateDown,
    SnowStateCrash,
    SnowStateDown,
    SnowStateReady,
    SnowStateTurnLeft,
    SnowStateTurnRight,
    SnowStateHold,
    SnowStateHold,
    SnowStateHold,
    SnowStateCrouch,
    SnowStateSpinLeft,
    SnowStateSpinRight,
    SnowStateHold,
    SnowStateScript,
#ifdef SNOW_SECOND_COURSE
    SnowStateStopped,
    SnowStateTurnToStop,
    SnowStateStopped,
    SnowStateStopped,
    SnowStateStopped,
#else
    SnowStateScript,
    SnowStateNone,
    SnowStateScript,
    SnowStateScript,
    SnowStateScript,
#endif
};

// How high the rider jumps before the shadow shows, or 0 for a state without a shadow.
s16 g_SnowShadowHeights[SNOW_STATE_COUNT] = {
    [SNOW_STATE_IDLE] = 32,
    [SNOW_STATE_PUSH] = 32,
    [SNOW_STATE_JUMP] = 4,
    [SNOW_STATE_JUMP_RIGHT] = 4,
    [SNOW_STATE_JUMP_LEFT] = 4,
    [SNOW_STATE_TRICK] = 4,
    [SNOW_STATE_LANDED] = 64,
    [SNOW_STATE_TUMBLE_LEFT] = 64,
    [SNOW_STATE_TUMBLE_RIGHT] = 64,
    [SNOW_STATE_CRASH] = 4,
    [SNOW_STATE_FALL] = 64,
    [SNOW_STATE_CRASH_BACK] = 4,
    [SNOW_STATE_CRASH_FAST] = 4,
    [SNOW_STATE_TURN_LEFT] = 64,
    [SNOW_STATE_TURN_RIGHT] = 64,
    [SNOW_STATE_CROUCH] = 64,
    [SNOW_STATE_SPIN_LEFT] = 64,
    [SNOW_STATE_SPIN_RIGHT] = 64,
};

void SnowUpdateSlideSfx(SnowRider* rider);
void SnowDrawRiderModel(MATRIX* matrix, MATRIX* camera);
void SnowDrawPlayerShadow(SnowRiderWork* work);

#if defined(SNOW_SECOND_COURSE) && defined(RETAIL_JP)
// Lets the script of the rider go on where it waits for a trigger.
void SnowPullTrigger(s32 trigger) {
    g_SnowTriggerPending[trigger] = 1;
}
#endif

// Runs the state of the rider for a frame and draws the model.
void SnowDrawRider(SVECTOR* position, SnowRiderWork* work, s32 update, s32 shadow) {
    s32 init;
    s32 i;

#ifdef SNOW_VARIABLE_POSE
    g_SnowScriptData = &g_SnowRiderScripts[g_SnowRiderKind];
#endif
    if (update) {
        if (!(g_SnowRider.state.value & SNOW_STATE_ENTERED)) {
            g_SnowScriptIndex = 0;
            g_SnowLoopDepth = 0;
            g_SnowBranch = 0;
            g_SnowScriptFlag = 0;
            g_SnowPoseFramesLeft = 0;
            g_SnowRider.flags = 0;
            for (i = 0; i < 4; i++) {
                g_SnowTriggerEnabled[i] = 0;
                g_SnowTriggerPending[i] = 0;
            }
            g_SnowRider.state.value |= SNOW_STATE_ENTERED;
            g_SnowRider.stateTicks = 0;
            init = 1;
        } else {
            init = 0;
        }
        g_SnowRiderStates[g_SnowRider.state.bytes[0]](&g_SnowRider, init, work);
        g_SnowRider.stateTicks++;
        SnowUpdateSlideSfx(&g_SnowRider);
    }
    RotMatrixYXZ(&g_SnowRider.tilt, &work->matrix);
    SnowYawMatrix(g_SnowRider.heading, &work->yaw);
    MulMatrix0(&work->matrix, &work->yaw, &work->matrix);
    MulMatrix0(&work->matrix, &g_SnowModelMatrix, &g_SnowRider.matrix);
    g_SnowRider.matrix.t[0] = position->vx;
    g_SnowRider.matrix.t[1] = position->vy;
    g_SnowRider.matrix.t[2] = position->vz;
    SnowDrawRiderModel(&g_SnowRider.matrix, &g_SnowCamMat);
    if (shadow) {
        SnowDrawPlayerShadow(work);
    }
}

// Shows a shadow on the ground while the rider is high above it.
void SnowDrawPlayerShadow(SnowRiderWork* work) {
    s16 h;
    s16 minH;
    u16* sc;
    s16 sinVal;
    s16 cosVal;
    SnowTmdQueueItem* item;
    MATRIX* mat;

    h = (g_SnowRider.ground - g_SnowRider.position.vy) >> 12;
    if (g_SnowShadowVisible != 0) {
        if (h <= 0) {
            g_SnowShadowVisible = 0;
        }
    } else {
        minH = g_SnowShadowHeights[g_SnowRider.state.bytes[0]];
        if (minH != 0 && minH < h) {
            g_SnowShadowVisible = 1;
        }
    }

    if (g_SnowShadowVisible == 0) {
        return;
    }

    mat = &work->matrix;
    RotMatrixYXZ(&g_SnowRider.targetTilt, mat);
    sc = g_SnowSinCos[g_SnowRider.heading & 0xFFF];
    sinVal = sc[SNOW_SIN];
    cosVal = sc[SNOW_COS];
    work->matrix.m[0][1] = 0;
    work->matrix.m[1][0] = 0;
    work->matrix.m[1][1] = 0x1000;
    work->matrix.m[1][2] = 0;
    work->matrix.m[2][1] = 0;
    work->matrix.m[0][2] = sinVal;
    work->matrix.m[0][0] = cosVal;
    work->matrix.m[2][0] = -sinVal;
    work->matrix.m[2][2] = cosVal;
    work->matrix.t[0] = g_SnowRider.matrix.t[0];
    work->matrix.t[1] = (g_SnowRider.ground >> 12) - g_SnowCamPos.y;
    work->matrix.t[2] = g_SnowRider.matrix.t[2];

    gte_SetRotMatrix(&g_SnowCamMat);
    gte_ldclmv(&mat->m[0][0]);
    gte_rtir();
    gte_stclmv(&mat->m[0][0]);
    gte_ldclmv(&work->matrix.m[0][1]);
    gte_rtir();
    gte_stclmv(&work->matrix.m[0][1]);
    gte_ldclmv(&work->matrix.m[0][2]);
    gte_rtir();
    gte_stclmv(&work->matrix.m[0][2]);
    gte_SetTransMatrix(&g_SnowCamMat);
    gte_ldlv0(&work->matrix.t[0]);
    gte_rt();
    gte_stlvl(&work->matrix.t[0]);

    item = &g_SnowTmdQueue[g_SnowTmdQueueCount++];
    item->mat = work->matrix;
    item->objIdx = SNOW_SHADOW_MODEL;
    item->drawMode = SNOW_DRAW_G3_SEMI_TRANS;
    item->xformMode = SNOW_XFORM_FULL;
    item->flags = 2;
}
