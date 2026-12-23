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

#define SNOW_RIDER_STOPPED 1
#define SNOW_STATE_ENTERED 0x8000 // set in the state once its first frame has run

typedef struct {
    /* 0x00 */ s32 flags; // SNOW_RIDER_*
    /* 0x04 */ s16 drift;
    /* 0x06 */ s16 spin;
    /* 0x08 */ s16 spinTicks;
    /* 0x0A */ s16 carve; // how long a sharp turn lasts
    /* 0x0C */ SnowScriptState state;
    /* 0x0E */ s16 stateTicks;
    /* 0x10 */ s16 lean;
    /* 0x12 */ s16 airborneTicks;
    /* 0x14 */ s16 speed;
    /* 0x16 */ s16 pad16;
    /* 0x18 */ s32 ground;
    /* 0x1C */ s32 surface;
    /* 0x20 */ s32 pad20;
    /* 0x24 */ VECTOR position;
    /* 0x34 */ s32 velocityX;
    /* 0x38 */ s32 velocity;
    /* 0x3C */ s32 velocityZ;
    /* 0x40 */ s32 gravity;
    /* 0x44 */ VECTOR direction;
    /* 0x54 */ u8 pad54[8];
    /* 0x5C */ SVECTOR targetTilt;
    /* 0x64 */ SVECTOR tilt;
    /* 0x6C */ SVECTOR normal; // of the ground, and the shift that makes slopes gentler
    /* 0x74 */ s16 pad74;
    /* 0x76 */ s16 heading;
    /* 0x78 */ s16 pad78;
    /* 0x7A */ s16 pad7A[9];
    /* 0x8C */ s16 fall[3];
    /* 0x92 */ s16 pad92[3];
    /* 0x98 */ MATRIX matrix;
} SnowRider;

typedef struct {
    s32 x, y, z;
} SnowPoint;

typedef struct {
    /* 0x00 */ s16 segmentCount;
    /* 0x02 */ u8 closed;
    /* 0x03 */ u8 previous; // courses joined to this one, 0xFF for none
    /* 0x04 */ u8 next;
    /* 0x05 */ u8 nextBranch;
    /* 0x06 */ u8 pad06[2];
    /* 0x08 */ u8* tiles;
    /* 0x0C */ u8* flags;
    /* 0x10 */ u8* sections;
    /* 0x14 */ s32* models; // up to four model numbers a segment
    /* 0x18 */ s16* headings;
    /* 0x1C */ SnowPoint* points;
} SnowCourse;

typedef u8 SnowCommand[4];

// JP embeds both pose tables. Later SNOBO2 loads the layout with the script.
#if defined(SNOW_SECOND_COURSE) && !defined(RETAIL_JP)
#define SNOW_VARIABLE_POSE
typedef struct {
    s32* pose;
    s16* offset;
} SnowNamedPose;

typedef struct {
    s16 poseComponents;
    s16 poseWords;
    s32* poses;
    s16 (*offsets)[3];
    SnowCommand* commands;
    SnowNamedPose upright;
    SnowNamedPose rise;
    SnowNamedPose leanLeft;
    SnowNamedPose leanRight;
    SnowNamedPose crouch;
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

// The run.
extern s16 g_SnowCourseId; // the piece of course the rider is on
extern s16 g_SnowCurSec;   // the segment, counted through all the courses
extern s16 g_SnowCourseFirstSec[];
extern VECTOR g_SnowSavedPosition; // before the last step
extern s16 g_SnowRunActive;        // the clock and the props move
extern s16 g_SnowPaused;
extern s16 g_SnowCrashCount;
extern s16 g_SnowHitSection; // where a prop was hit last
extern s16 g_SnowTrackYaw;
extern SnowPoint g_SnowCamPos; // the origin of the current segment
extern MATRIX g_SnowCamMat;
extern u32 g_SnowButtons;
extern u32 g_SnowPressedButtons;
extern u_long* g_SnowOt;
extern u8* g_SnowPrim; // the next free place for primitives

#endif
