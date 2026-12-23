//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "tmd.h"
#include "snow.h"
#include "yaw.h"
#include <inline_o.h>
#include <gtemac.h>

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

typedef struct {
    s16 x, y, z;
} SnowAngles;

// Work area in the scratchpad. The offsets are the ones of SNOBO up to the length.
typedef struct {
    /* 0x000 */ SnowJoint bones[SNOW_BONE_COUNT];
    /* 0x17C */ SVECTOR ends[SNOW_BONE_COUNT];
    /* 0x214 */ SVECTOR parts[SNOW_PART_COUNT];
    /* 0x28C */ u8 pad28C[0x20];
    /* 0x2AC */ MATRIX mat;
    /* 0x2CC */ MATRIX model;
    /* 0x2EC */ MATRIX view;
    /* 0x30C */ SnowJoint turn;
    /* 0x320 */ SnowJoint axis;
    /* 0x334 */ VECTOR result;
    /* 0x344 */ SVECTOR length;
#ifdef SNOW_VARIABLE_POSE
    /* 0x394 */ SnowBone* skeleton;
    /* 0x398 */ SnowBodyPart* body; // up to a part without a model
    /* 0x39C */ s32 pad39C;
    /* 0x3A0 */ s16 boneCount;
#endif
} SnowModelWork;

#ifdef SNOW_VARIABLE_POSE
extern s16 g_SnowBoneCounts[];
extern SnowBone* g_SnowSkeletons[];
extern SnowBodyPart* g_SnowBodies[];

#define SNOW_SKELETON(work) ((work)->skeleton)
#define SNOW_BODY(work) ((work)->body)
#define SNOW_FOR_BONES(work, i) for (i = (work)->boneCount; --i != -1;)
#define SNOW_FOR_PARTS(part, i) while ((part)->model >= 0)
#else
extern SnowBone g_SnowBones[SNOW_BONE_COUNT];

// The models of the rider and the board, from the first one that is drawn.
SnowBodyPart g_SnowBodyParts[SNOW_PART_COUNT] = {
    {14, SNOW_DRAW_FT3, 2, 1},
    {13, SNOW_DRAW_G3, 14, 13},
    {12, SNOW_DRAW_G3, 0, -1},
    {11, SNOW_DRAW_G3, 1, 0},
    {0, SNOW_DRAW_G3, 2, 1},
    {4, SNOW_DRAW_G3, 5, 4},
    {2, SNOW_DRAW_G3, 9, 8},
    {3, SNOW_DRAW_G3, 6, 5},
    {1, SNOW_DRAW_G3, 10, 9},
    {10, SNOW_DRAW_G3, 12, 11},
    {7, SNOW_DRAW_G3, 16, 15},
    {9, SNOW_DRAW_G3, 13, 12},
    {6, SNOW_DRAW_G3, 17, 16},
    {8, SNOW_DRAW_G3, 14, 13},
    {5, SNOW_DRAW_G3, 18, 17},
};

#define SNOW_SKELETON(work) g_SnowBones
#define SNOW_BODY(work) g_SnowBodyParts
#define SNOW_FOR_BONES(work, i) for (i = SNOW_BONE_COUNT; --i != -1;)
#define SNOW_FOR_PARTS(part, i) for (i = SNOW_PART_COUNT; --i != -1;)
#endif

static inline void SnowTurnZ(SnowModelWork* work, s16 angle) {
    s16* p = (s16*)g_SnowSinCos[angle & 0xFFF];
    s16 sinVal = p[0];
    s16 cosVal = p[1];

    p = (s16*)&work->turn;
    p[2] = 0;
    p[5] = 0;
    p[6] = 0;
    p[7] = 0;
    p[8] = 0x1000;
    p[0] = cosVal;
    p[1] = -sinVal;
    p[3] = sinVal;
    p[4] = cosVal;
}

static inline void SnowTurnX(SnowModelWork* work, s16 angle) {
    s16* p = (s16*)g_SnowSinCos[angle & 0xFFF];
    s16 sinVal = p[0];
    s16 cosVal = p[1];

    p = (s16*)&work->axis;
    p[0] = 0x1000;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[6] = 0;
    p[4] = cosVal;
    p[5] = -sinVal;
    p[7] = sinVal;
    p[8] = cosVal;
}

static inline void SnowTurnY(s16 angle, SnowJoint* joint) {
    u16* entry = g_SnowSinCos[angle & 0xFFF];
    s32 sinVal = entry[SNOW_SIN];
    s32 cosVal = entry[SNOW_COS];

    joint->m[0][1] = 0;
    joint->m[1][0] = 0;
    joint->m[1][1] = 0x1000;
    joint->m[1][2] = 0;
    joint->m[2][1] = 0;
    joint->m[0][2] = sinVal;
    joint->m[0][0] = cosVal;
    joint->m[2][0] = -sinVal;
    joint->m[2][2] = cosVal;
}

// Turns every bone into the current pose, still without the bones it hangs on.
static inline void SnowPoseBones(SnowModelWork* work) {
    SnowJoint* joint;
    SnowAngles* angles;
    SnowBone* bone;
    s32 i;

    joint = work->bones;
    angles = (SnowAngles*)g_SnowPose;
    bone = SNOW_SKELETON(work);
    SNOW_FOR_BONES (work, i) {
        SnowTurnZ(work, angles->z);
        SnowTurnX(work, angles->x);
        gte_MulMatrix0(&work->turn, &work->axis, &work->turn);
        SnowTurnY(angles->y, &work->axis);
        gte_MulMatrix0(&work->turn, &work->axis, &work->turn);
        gte_MulMatrix0(SNOW_BONE_REST(bone), &work->turn, &work->turn);
        gte_MulMatrix0(&work->turn, SNOW_BONE_AXES(bone), joint);
        joint++;
        angles++;
        bone++;
    }
}

// Turns the bones with the ones they hang on, and finds the way each one goes.
static inline void SnowTurnBones(SnowModelWork* work) {
    SnowBone* bone;
    SnowJoint* joint;
    SVECTOR* pos;
    s32 i;

    bone = SNOW_SKELETON(work);
    joint = work->bones;
    pos = work->ends;
    work->length.vx = work->length.vy = 0;
    work->mat.t[0] = work->mat.t[1] = work->mat.t[2] = 0;
    gte_SetTransMatrix(&work->mat);
    SNOW_FOR_BONES (work, i) {
        if (SNOW_BONE_PARENT(bone) >= 0) {
            gte_MulMatrix0(&work->bones[SNOW_BONE_PARENT(bone)], joint, joint);
        }
        if (!bone->fixed) {
            gte_MulMatrix0(joint, SNOW_BONE_BASE(bone), &work->mat);
            gte_SetRotMatrix(&work->mat);
            work->length.vz = SNOW_BONE_LENGTH(bone);
            gte_ldv0(&work->length);
            gte_rt();
            gte_stlvnl(&work->result);
            pos->vx = work->result.vx >> 3;
            pos->vy = work->result.vy >> 3;
            pos->vz = work->result.vz >> 3;
        }
        bone++;
        joint++;
        pos++;
    }
}

// Joins the bones to each other.
static inline void SnowJoinBones(SnowModelWork* work) {
    SnowBone* bone;
    SVECTOR* pos;
    s32 i;

    bone = SNOW_SKELETON(work);
    pos = work->ends;
    SNOW_FOR_BONES (work, i) {
        if (SNOW_BONE_BEGIN(bone) >= 0) {
            SVECTOR* begin = &work->ends[SNOW_BONE_BEGIN(bone)];

            pos->vx += begin->vx;
            pos->vy += begin->vy;
            pos->vz += begin->vz;
        }
        bone++;
        pos++;
    }
}

static inline void SnowPlaceParts(SnowModelWork* work, MATRIX* rider) {
    SVECTOR* pos;
    SnowBodyPart* part;
    s32 i;

    gte_SetRotMatrix(rider);
    gte_ldv0(&g_SnowOffset);
    gte_rtv0();
    gte_stlvnl(&work->result);
    work->result.vy -= 881;
    work->turn.m[0][0] = rider->m[0][0];
    work->turn.m[1][0] = rider->m[1][0];
    work->turn.m[2][0] = rider->m[2][0];
    work->turn.m[0][1] = -rider->m[0][1];
    work->turn.m[1][1] = -rider->m[1][1];
    work->turn.m[2][1] = -rider->m[2][1];
    work->turn.m[0][2] = -rider->m[0][2];
    work->turn.m[1][2] = -rider->m[1][2];
    work->turn.m[2][2] = -rider->m[2][2];
    gte_SetRotMatrix(&work->turn);
    work->mat.t[0] = (work->result.vx >> 4) + rider->t[0];
    work->mat.t[1] = (work->result.vy >> 4) + rider->t[1];
    work->mat.t[2] = (work->result.vz >> 4) + rider->t[2];
    gte_SetTransMatrix(&work->mat);
    pos = work->parts;
    part = SNOW_BODY(work);
    SNOW_FOR_PARTS (part, i) {
        if (part->end >= 0) {
            gte_ldv0(&work->ends[part->end]);
            gte_rt();
            gte_stlvnl(&work->result);
            pos->vx = work->result.vx;
            pos->vy = work->result.vy;
            pos->vz = work->result.vz;
        } else {
            pos->vx = work->mat.t[0];
            pos->vy = work->mat.t[1];
            pos->vz = work->mat.t[2];
        }
        part++;
        pos++;
    }
}

static inline void SnowQueueParts(SnowModelWork* work, MATRIX* rider, MATRIX* camera) {
    SVECTOR* pos;
    SnowBodyPart* part;
    s32 i;

    pos = work->parts;
#ifndef SNOW_VARIABLE_POSE
    part = SNOW_BODY(work);
#endif
    work->mat = *camera;
    gte_MulMatrix0(&work->mat, rider, &work->view);
#ifdef SNOW_VARIABLE_POSE
    part = SNOW_BODY(work);
#endif
    SNOW_FOR_PARTS (part, i) {
        SnowJoint* joint;
        SnowTmdQueueItem* item;

        gte_SetRotMatrix(&work->mat);
        gte_SetTransMatrix(&work->mat);
        gte_ldv0(pos);
        gte_rt();
        gte_stlvnl(work->model.t);
        joint = &work->bones[part->bone];
        work->model.m[0][0] = joint->m[0][0];
        work->model.m[0][1] = -joint->m[0][1];
        work->model.m[0][2] = -joint->m[0][2];
        work->model.m[1][0] = -joint->m[1][0];
        work->model.m[1][1] = joint->m[1][1];
        work->model.m[1][2] = joint->m[1][2];
        work->model.m[2][0] = -joint->m[2][0];
        work->model.m[2][1] = joint->m[2][1];
        work->model.m[2][2] = joint->m[2][2];
        gte_MulMatrix0(&work->view, &work->model, &work->model);
        pos++;
        item = &g_SnowTmdQueue[g_SnowTmdQueueCount++];
        item->mat = work->model;
        item->xformMode = 0;
        item->objIdx = part->model;
        item->drawMode = part->drawMode;
        item->flags = 0;
        part++;
    }
}

// Draws the rider: bends the skeleton into the current pose and queues the parts of the body.
void SnowDrawRiderModel(MATRIX* rider, MATRIX* camera) {
    // Not used, but the original keeps this room on the stack.
    MATRIX unusedMatrix;
    VECTOR unusedVector;
    SnowModelWork* work = (SnowModelWork*)0x1F800000;

#ifdef SNOW_VARIABLE_POSE
    work->boneCount = g_SnowBoneCounts[g_SnowRiderKind];
    work->skeleton = g_SnowSkeletons[g_SnowRiderKind];
    work->body = g_SnowBodies[g_SnowRiderKind];
#endif
    SnowPoseBones(work);
    SnowTurnBones(work);
    SnowJoinBones(work);
    SnowPlaceParts(work, rider);
    SnowQueueParts(work, rider, camera);
}
