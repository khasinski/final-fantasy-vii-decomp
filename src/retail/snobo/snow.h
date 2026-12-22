#ifndef RETAIL_SNOW_H
#define RETAIL_SNOW_H

#include <common.h>
#include <libgte.h>

// Partial layouts. The script dispatcher reads the low byte of a state
// written as a halfword. Positive Y points down.
typedef union {
    s16 value;
    u8 bytes[2];
} SnowScriptState;

typedef struct {
    /* 0x00 */ u8 pad00[12];
    /* 0x0C */ SnowScriptState state;
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 airborneTicks;
    /* 0x14 */ s16 speed;
    /* 0x16 */ s16 pad16;
    /* 0x18 */ s32 ground;
    /* 0x1C */ s32 surface;
    /* 0x20 */ s32 pad20;
    /* 0x24 */ VECTOR position;
    /* 0x34 */ s32 pad34;
    /* 0x38 */ s32 velocity;
    /* 0x3C */ s32 pad3C;
    /* 0x40 */ s32 gravity;
} SnowRider;

typedef struct {
    s32 x, y, z;
} SnowPoint;

typedef struct {
    /* 0x00 */ s32 pad00[3];
    /* 0x0C */ u8* flags;
    /* 0x10 */ s32 pad10[3];
    /* 0x1C */ SnowPoint* points;
} SnowCourse;

typedef u8 SnowCommand[4];

// JP embeds both pose tables. Later SNOBO2 loads the layout with the script.
#if defined(SNOW_SECOND_COURSE) && !defined(RETAIL_JP)
#define SNOW_VARIABLE_POSE
typedef struct {
    s16 poseComponents;
    s16 poseWords;
    s32* poses;
    s16 (*offsets)[3];
    SnowCommand* commands;
} SnowScriptData;

extern SnowScriptData* g_SnowScriptData;
#endif

typedef s32 (*SnowCurve)(s32 progress);

extern s32 g_SnowPose[];
extern s32 g_SnowPoseFrom[];
extern s32 g_SnowPoseTo[];
extern SVECTOR g_SnowOffset;
extern SVECTOR g_SnowOffsetFrom;
extern SVECTOR g_SnowOffsetTo;
extern SnowCurve g_SnowPoseCurve;
extern s16 g_SnowPoseId;
extern s16 g_SnowPoseFrames;
extern s16 g_SnowPoseFramesLeft;
void SnowCopyPose(s32* dst, const s32* src);

extern SnowRider g_SnowRider;
extern SnowCourse* g_SnowCourse;
extern s16 g_SnowSegment;
extern u8 g_SnowTriggerPending[4];

#endif
