#ifndef RETAIL_MAGIC_KNIGHTS_H
#define RETAIL_MAGIC_KNIGHTS_H

#include "effect.h"

typedef struct {
    SVECTOR verts[16][32];
    u8 pad1000[0x100];
    u32 colors[16];
} KnightPortalMesh;

typedef struct {
    s32 flags;
    u8 pad04[0x20];
    SVECTOR rot;
    SVECTOR pos;
    u8 pad34[0xC];
    struct {
        u8 pad00[0x28];
        s16 rotX;
        s16 rotY;
        s16 parentLen;
        s16 pad2E;
        void* parent;
    } bones[50];
    s32 padA68[2];
    s16 boneLens[50];
    void* boneModels[50];
    s32 animData;
    s32 animCursor;
    s16 boneCount;
    s16 scale;
    s16 facing;
    s16 depthCue;
    s16 padBAC[2];
    s16 impactBone;
    s16 padBB2;
    MATRIX camera;
} KnightSkeleton;

typedef struct {
    s32* model;
    s16 duration;
    s16 scaleStart;
    s16 scaleEnd;
    s16 scaleWeight;
    s16 pad0C;
    s16 colorWeight;
    s16 rotYEnd;
    s16 rotYWeight;
    SVECTOR baseRot;
} KnightRingDesc;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
    MATRIX baseMat;
} KnightRingWork;

extern MATRIX g_MagicPlace;
extern KnightPortalMesh* g_MagicPortalMesh;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicTargetPos[];
extern KnightRingWork* g_MagicRingWork;
extern ModelRenderDesc g_MagicRingRender;
extern MATRIX g_MagicView;
extern void* g_BattlePrim;

s32 MagicEaseZero(s32 t, s32 weight);
void MagicGetBoneLocalPos(s32 actor, s32 bone, SVECTOR* out);

#endif
