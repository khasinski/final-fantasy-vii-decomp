#ifndef WORLD_CAMERA_H
#define WORLD_CAMERA_H

#include "world_private.h"

extern s32 g_WorldBoarding; // 1: a vehicle takes off, -1: it lands, 0: neither
extern s32 g_WorldCameraAngle;
extern s32 g_WorldCameraTransitionPitch;
extern s32 g_WorldCameraRoll;
extern s32 g_WorldCameraRotation; // only written
extern s32 g_WorldCameraTargetAngle;
extern s32 g_WorldCameraTilt;
extern s32 g_WorldCameraView;
extern s32 g_WorldCanRise;
extern s32 g_WorldControlMode;
extern s32 g_WorldFlightCeiling;
extern s32 g_WorldCameraTargetHeight; // height of what the camera looks at, follows the player
extern s32 g_WorldTiltInput;
extern s32 g_WorldCameraDistance;
extern s32 g_WorldCameraDistances[];
extern s32 g_WorldCameraPitch;
extern s32 g_WorldCameraPitches[];
extern s32 g_WorldCameraPreviousView;
extern s32 g_WorldCameraTiltSpeed;
extern s32 g_WorldCameraTransitionDistance;
extern s32 g_WorldCameraTurnSpeed;
extern s32 g_WorldCameraZoomSpeed;
extern s32 g_WorldFogDistance;

extern s32 g_WorldBoardingAngle; // of the camera, from half a turn to the left to half a turn to the right

void WorldSetPlayerDirection(s16 direction);
s32 WorldInputHasNoDelay(void);
void WorldUpdateCameraAndFog(void);
s32 WorldGetFogDistance(void);
s16 WorldUpdateCameraTransition(void);
void WorldSetBoarding(s32 boarding);
s32 WorldGetBoarding(void);
void WorldSetModelTransformMatrix(FieldModel* model, SVECTOR* rotation, MATRIX* m, s32 isPlayer);

#endif
