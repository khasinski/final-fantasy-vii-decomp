#ifndef RETAIL_SNOW_RIDER_MODEL_H
#define RETAIL_SNOW_RIDER_MODEL_H

#include "snow.h"

#ifdef SNOW_VARIABLE_POSE
#define SNOW_BONE_COUNT 21 // room for the largest skeleton
#define SNOW_PART_COUNT 17
#else
#define SNOW_BONE_COUNT 19
#define SNOW_PART_COUNT 15
#endif

// The rotation of a bone, with a free halfword behind it where MATRIX has padding.
typedef struct {
    /* 0x00 */ s16 m[3][3];
    /* 0x12 */ s16 extra;
} SnowJoint;

#ifdef SNOW_VARIABLE_POSE
typedef struct {
    /* 0x00 */ SnowJoint* base; // from the bone to its length
    /* 0x04 */ SnowJoint* rest;
    /* 0x08 */ SnowJoint* axes;
    /* 0x0C */ s16 begin;  // bone it begins at, or -1
    /* 0x0E */ s16 parent; // bone it turns with, or -1
    /* 0x10 */ s16 length;
    /* 0x12 */ s16 fixed; // has no length of its own
} SnowBone;

#define SNOW_BONE_BASE(bone) ((bone)->base)
#define SNOW_BONE_REST(bone) ((bone)->rest)
#define SNOW_BONE_AXES(bone) ((bone)->axes)
#define SNOW_BONE_BEGIN(bone) ((bone)->begin)
#define SNOW_BONE_PARENT(bone) ((bone)->parent)
#define SNOW_BONE_LENGTH(bone) ((bone)->length)
#else
typedef struct {
    /* 0x00 */ SnowJoint base; // from the bone to its length, extra is the bone it begins at, or -1
    /* 0x14 */ SnowJoint rest; // extra is the bone it turns with, or -1
    /* 0x28 */ SnowJoint axes; // extra is the length
    /* 0x3C */ s16 fixed;      // has no length of its own
    /* 0x3E */ s16 pad3E;
} SnowBone;

#define SNOW_BONE_BASE(bone) (&(bone)->base)
#define SNOW_BONE_REST(bone) (&(bone)->rest)
#define SNOW_BONE_AXES(bone) (&(bone)->axes)
#define SNOW_BONE_BEGIN(bone) ((bone)->base.extra)
#define SNOW_BONE_PARENT(bone) ((bone)->rest.extra)
#define SNOW_BONE_LENGTH(bone) ((bone)->axes.extra)
#endif

typedef struct {
    /* 0x00 */ s16 model;
    /* 0x02 */ s16 drawMode;
    /* 0x04 */ s16 bone;
    /* 0x06 */ s16 end; // bone at whose end the part is, or -1 for the middle of the body
} SnowBodyPart;

#ifdef SNOW_VARIABLE_POSE
extern s16 g_SnowBoneCounts[SNOW_RIDER_COUNT];
extern SnowBone* g_SnowSkeletons[SNOW_RIDER_COUNT];
extern SnowBodyPart* g_SnowBodies[SNOW_RIDER_COUNT];
#endif

#endif
