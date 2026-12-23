//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"
#include <psxsdk/inline_o.h>

#define TILT_ON 0x80
#define TILT_DELAY 15
#define TILT_STEP 5
#define TILT_MAX 350
#define RISE_MAX 256

extern s32 g_WorldBoardingAngle; // of the camera, from half a turn to the left to half a turn to the right
extern s32 g_WorldCameraDistances[];
extern s32 g_WorldCameraHeight;
extern s32 g_WorldCameraHeights[];
extern s32 g_WorldCameraPreviousView;
extern s32 g_WorldCameraTransitionDistance;
extern s32 g_WorldDanceSteps;
extern s32 g_WorldFogDistance;
extern s32 g_WorldPreviousMusic;
extern s32 g_WorldRise; // the way between the ground and the height of the flight
extern s32 g_WorldRiseSpeed;
extern MATRIX g_WorldViewOffset;
extern MATRIX g_WorldViewRotation;
extern s32 g_WorldTiltOn;
extern s32 g_WorldTiltMoving;
extern s32 g_WorldTiltWasOn;
extern s32 g_WorldTiltAverage;
extern s32 g_WorldTiltDelay;
extern s32 g_WorldTiltFrames;

s32 WmGetPcEntityOriginalY(void);
void WmGetPos2FromPcEntity(VECTOR* position);
void WmSetPcEntityYAndMarkMoved(s32 y);

void WorldSetPlayerDirection(s16 direction) {
    g_WorldPlayerDirection = direction - HALF_TURN + g_WorldCameraTargetAngle;
}

s32 WorldInputHasNoDelay(void) { return !g_WorldInputDelay; }

// The camera, its distance and the fog follow the height of the vehicle
void UpdateFogRanges(void) {
    s32 level;

    if (g_WorldCameraPreviousView == VIEW_HIGH) {
        level = 120 - ((g_WorldRise * 30) >> 8);
    } else {
        level = 160 - ((g_WorldRise * 70) >> 8);
    }
    g_WorldScreenShift = level;
    g_WorldScreenDistance = 400 - ((g_WorldRise * 200) >> 8);
    g_WorldCameraDistance = 10000 - ((g_WorldRise * 6000) >> 8);
    g_WorldFogDistance = 5000 - ((g_WorldRise * 2500) >> 8);
}

s32 WorldGetCameraDistance(void) { return g_WorldFogDistance; }

// Moves the camera while the player boards a vehicle or leaves it, and returns its height
s16 WmUpdateCameraTransition(void) {
    VECTOR position;
    VECTOR ground;
    s32 step;
    s32 rate;
    s32 y;
    s32 target;
    s32 view;
    s32 height;
    s32 distance;
    s32 nextHeight;
    s32 nextDistance;

    if (g_WorldBoarding != 0) {
        if (g_WorldRiseSpeed == 0) {
            if (g_WorldBoarding > 0) {
                WmSetCamView(VIEW_AIRSHIP);
                g_WorldFlightCeiling =
                    WmGetModelIdFromPcEntity() == MODEL_HIGHWIND ? HIGHWIND_CEILING : OVERWORLD_CEILING;
            }
            g_WorldBoardingAngle = g_WorldCameraTargetAngle;
            if (g_WorldCameraTargetAngle >= HALF_TURN) {
                g_WorldBoardingAngle = g_WorldCameraTargetAngle - FULL_TURN;
            }
        }
        if (g_WorldRise < RISE_MAX / 2) {
            step = g_WorldRiseSpeed + g_WorldFrameSteps;
        } else {
            rate = g_WorldFrameSteps;
            step = g_WorldRiseSpeed - rate;
        }
        g_WorldRiseSpeed = step;
        if (g_WorldRiseSpeed != 0) {
            g_WorldRise += g_WorldRiseSpeed;
            if (g_WorldRise < 0) {
                g_WorldRise = 0;
            } else if (g_WorldRise > RISE_MAX) {
                g_WorldRise = RISE_MAX;
            }
            UpdateFogRanges();
            WmGetPosFromPcEntity(&position);
            WmGetPos2FromPcEntity(&ground);
            y = WmGetPcEntityOriginalY();
            if (g_WorldBoarding > 0) {
                target = g_WorldFlightCeiling;
            } else {
                target = ground.vy;
            }
            target = ((target - y) * g_WorldRise) >> 8;
            WmSetPcEntityYAndMarkMoved(y + target);
            if ((u32)g_WorldCameraPreviousView < VIEW_BEHIND) {
                g_WorldCameraTargetAngle = (g_WorldRise * g_WorldBoardingAngle) >> 8;
            }
        } else {
            if (g_WorldBoarding < 0) {
                WmSetCamView(g_WorldCameraPreviousView);
                WmFadeOut(0, 2);
            }
            g_WorldBoarding = 0;
        }
    }
    if (g_WorldBoarding >= 0 || g_WorldCameraPreviousView != VIEW_HIGH) {
        view = g_WorldCameraView;
    } else {
        view = VIEW_HIGH;
    }
    height = g_WorldCameraTransition;
    if (height == 0) {
        height = g_WorldCameraHeights[view] + g_WorldCameraTilt;
    }
    if (g_WorldFrameSteps == 1) {
        nextHeight = ((g_WorldCameraHeight * 7) + height) >> 3;
    } else {
        nextHeight = ((g_WorldCameraHeight * 3) + height) >> 2;
    }
    distance = g_WorldCameraTransitionDistance;
    g_WorldCameraHeight = nextHeight;
    if (distance == 0) {
        distance = g_WorldCameraDistances[view];
    }
    if (g_WorldFrameSteps == 1) {
        nextDistance = ((g_WorldCameraDistance * 7) + distance) >> 3;
    } else {
        nextDistance = ((g_WorldCameraDistance * 3) + distance) >> 2;
    }
    g_WorldCameraDistance = nextDistance;
    return ((((g_WorldGroundHeight >> 5) + 1750) * g_WorldRise) + ((RISE_MAX - g_WorldRise) * g_WorldCameraHeight)) >>
           8;
}

void WorldSetBoarding(s32 direction) { g_WorldBoarding = direction; }

s32 WorldGetBoarding(void) { return g_WorldBoarding; }

// Puts the position of the model into its matrix
void WmSetModelTransformMatrix(FieldModel* model, SVECTOR* rotation, MATRIX* m, s32 isPlayer) {
    MATRIX local;
    VECTOR trans;
    SVECTOR v;

    local.m[0][0] = local.m[1][1] = local.m[2][2] = 0x1000;
    local.m[0][1] = local.m[0][2] = local.m[1][0] = local.m[1][2] = local.m[2][0] = local.m[2][1] = 0;
    RotMatrixX(rotation->vx, &local);
    RotMatrixZ(rotation->vz, &local);
    RotMatrixY(rotation->vy, &local);
    MulMatrix0(&g_WorldViewRotation, &local, m);
    SetRotMatrix(&g_WorldViewRotation);
    if (g_WorldDanceSteps > 0 && isPlayer) {
        trans.vx = g_WorldViewOffset.t[0] / 8;
        trans.vy = g_WorldViewOffset.t[1] / 8;
        trans.vz = g_WorldViewOffset.t[2] / 8;
        g_WorldDanceSteps--;
        if (g_WorldDanceSteps == 0) {
            PlayMusicTrack(g_WorldPreviousMusic);
        }
    } else {
        trans.vx = g_WorldViewOffset.t[0] / 4;
        trans.vy = g_WorldViewOffset.t[1] / 4;
        trans.vz = g_WorldViewOffset.t[2] / 4;
    }
    TransMatrix(m, &trans);
    SetTransMatrix(m);
    v.vx = model->translationX;
    v.vy = model->translationY;
    v.vz = model->translationZ;
    gte_ldv0(&v);
    gte_rt();
    gte_stlvnl(&trans);
    model->translationX = model->translationY = model->translationZ = 0;
    TransMatrix(m, &trans);
}

// Tilts the camera when the input has been on for a while, and back when it is off
void WorldCameraUpdateTilt(void) {
    if (g_WorldState == WORLD_STATE_RUNNING && g_WorldMapId != WORLD_MAP_UNDERWATER) {
        g_WorldTiltAverage = (g_WorldTiltAverage * 7 + (g_WorldTiltInput << 8)) >> 3;
        g_WorldTiltOn = g_WorldTiltAverage > TILT_ON;
        g_WorldTiltFrames = g_WorldTiltOn ? g_WorldTiltFrames + 1 : 0;
        if (g_WorldTiltWasOn != g_WorldTiltOn) {
            g_WorldTiltMoving = 0;
            g_WorldTiltDelay = TILT_DELAY;
        }
        if (WmIsPcEntityMoving() || g_WorldTiltFrames >= TILT_DELAY) {
            if (g_WorldTiltDelay-- < 0) {
                g_WorldTiltMoving = 1;
            }
        }
        if (g_WorldTiltMoving) {
            if (g_WorldTiltOn) {
                if (g_WorldCameraTilt > -TILT_MAX) {
                    g_WorldCameraTilt -= TILT_STEP;
                }
            } else if (g_WorldCameraTilt < 0) {
                g_WorldCameraTilt += TILT_STEP;
            }
        }
        g_WorldTiltWasOn = g_WorldTiltOn;
    }
}
