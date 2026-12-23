#ifndef RETAIL_SNOW_CAMERA_H
#define RETAIL_SNOW_CAMERA_H

#include "tile.h"
#include <inline_o.h>

typedef struct {
    /* 0x00 */ DVECTOR screen;
    /* 0x04 */ u8 pad04[0x0C];
    /* 0x10 */ SVECTOR target;
    /* 0x18 */ u8 pad18[8];
    /* 0x20 */ VECTOR position;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX mat;
} SnowCamWork;

#define SNOW_CAM_WORK ((SnowCamWork*)0x1F800000)

typedef struct {
    SVECTOR rot;
    SVECTOR offset;
} SnowCamRig;

#ifdef SNOW_SECOND_COURSE
#define SNOW_STEEP_PITCH 0x20
#else
#define SNOW_STEEP_PITCH 0x40
#endif

// How the camera turns in a state of the rider.
enum {
    SNOW_CAMERA_KEEP,
    SNOW_CAMERA_BEHIND_RIDER,
    SNOW_CAMERA_ALONG_COURSE
};

extern SnowCamRig g_SnowCamRig;
extern SnowCamRig g_SnowCamPreset;
extern SnowCamRig g_SnowDefaultCamPreset;
extern u8 g_SnowCameraTurns[];

extern s16 g_SnowSegYaw; // of the current segment

void SnowCalcCameraFixed(SnowCamWork* work);
#ifdef SNOW_SECOND_COURSE
void SnowCalcReplayCamera(SnowCamWork* work);
#else
void SnowPlaceGoalCamera(SnowCamWork* work);
void SnowUpdateCamLookAt(SnowCamWork* work);
#endif
s16 SnowStepAngle(s16 target, s32 current, s32 step);

#endif
