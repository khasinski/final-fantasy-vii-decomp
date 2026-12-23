//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"
#include "yaw.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x40];
    /* 0x40 */ MATRIX tilt;
    /* 0x60 */ MATRIX yaw;
} SnowRiderWork;

typedef void (*SnowRiderState)(SnowRider* rider, s32 init, SnowRiderWork* work);

extern SnowRiderState g_SnowRiderStates[];
extern MATRIX g_SnowModelMatrix;
extern MATRIX g_SnowCamMat;
extern s16 g_SnowScriptIndex;
extern s16 g_SnowLoopDepth;
extern u8 g_SnowBranch;
extern u8 g_SnowScriptFlag;
extern u8 g_SnowTriggerEnabled[4];
#ifdef SNOW_VARIABLE_POSE
extern s16 g_SnowRiderKind;
extern SnowScriptData g_SnowRiderScripts[];
#endif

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
    RotMatrixYXZ(&g_SnowRider.tilt, &work->tilt);
    SnowYawMatrix(g_SnowRider.heading, &work->yaw);
    MulMatrix0(&work->tilt, &work->yaw, &work->tilt);
    MulMatrix0(&work->tilt, &g_SnowModelMatrix, &g_SnowRider.matrix);
    g_SnowRider.matrix.t[0] = position->vx;
    g_SnowRider.matrix.t[1] = position->vy;
    g_SnowRider.matrix.t[2] = position->vz;
    SnowDrawRiderModel(&g_SnowRider.matrix, &g_SnowCamMat);
    if (shadow) {
        SnowDrawPlayerShadow(work);
    }
}
