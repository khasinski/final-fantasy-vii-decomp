#ifndef RETAIL_MAGIC_KNIGHTS_H
#define RETAIL_MAGIC_KNIGHTS_H

#include "effect.h"

#define PORTAL_RINGS 16
#define PORTAL_SECTORS 32
#define LERP(from, to, t) ((from) + ((((to) - (from)) * (t)) >> 12))

// One quad of the portal, with a primitive for each of the two pages.
typedef struct {
    SVECTOR* corners[4];
    POLY_GT4 polys[2];
} KnightPortalQuad;

// The ground around the knights: rings of vertices that sink and drag the picture of the stage with them.
typedef struct {
    SVECTOR verts[PORTAL_RINGS + 1][PORTAL_SECTORS];
    KnightPortalQuad quads[PORTAL_RINGS][PORTAL_SECTORS];
    u32 colors[PORTAL_RINGS + 1];
} KnightPortalMesh;

#define KNIGHT_BONES 50

typedef struct {
    MATRIX m;
    SVECTOR rot;
    SVECTOR offset; // from the end of the parent
    MATRIX* parent;
} KnightBone;

typedef struct {
    s16 parent;
    s16 length;
    u32 model; // offset from the skeleton
} KnightBoneInit;

typedef struct {
    s16 boneCount;
    s16 pad02;
    KnightBoneInit bones[1];
} KnightSkeletonInit;

#define KNIGHT_IN_VIEW 1 // the matrices of the bones do not include the camera

enum { KNIGHT_AIM_ROTATION, KNIGHT_AIM_POINT, KNIGHT_AIM_DIRECTION };

typedef struct {
    s16 flags;
    s16 pad02;
    u8 pad04[0x20];
    SVECTOR rot; // or the point to look at, see aim
    SVECTOR pos;
    u8 pad34[4];
    SVECTOR scenePos;
    KnightBone bones[KNIGHT_BONES];
    SVECTOR tilt;
    s16 boneLens[KNIGHT_BONES];
    s32* boneModels[KNIGHT_BONES];
    s32* animData;
    s32 animCursor;
    s16 boneCount;
    s16 scale;
    s16 aim;
    s16 fade;
    s32 param; // from g_MagicKnightParams, never read
    s16 swordBone;
    s16 padBB2;
    MATRIX place;
} KnightModel;

// The slot of a picture that flies away
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[6];
} KnightSpriteEffect;

// The slot of an attack, of a knight that is drawn and of a spark of him
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    KnightModel* knight;
    s16 pad18[4];
} KnightEffect;

// Scratchpad of the parts that place a model themselves.
typedef struct {
    VECTOR scale;
    MATRIX mat;
} KnightScaleWork;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} KnightSpinWork;

#define KNIGHTS 13

// Where a knight stands: the scene is seen from eye to target.
typedef struct {
    SVECTOR target;
    SVECTOR eye;
} KnightView;

// The trail between two points of a sword.
typedef struct {
    SVECTOR ends[2];
    CVECTOR color;
} KnightTrailDesc;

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
    s16 unused1C; // -1 for all but Arthur
    s16 pad1E;
} KnightRingDesc;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
    MATRIX baseMat;
} KnightRingWork;

#define MODEL_FLIP_V 0x200 // of the flags of a KnightShiftDesc, and of the texture offset of the tunnels A and B
#define FIRST_ENEMY 4

// Everything in the tunnel is drawn around this point in front of the camera.
#define TUNNEL_CENTER_Y -37
#define TUNNEL_CENTER_Z 0x200

// A ModelRenderDesc and how far the model is moved.
typedef struct {
    s32* model;
    s32 flags;
    s16 uvOffset;
    s16 color;
    u16 tpage;
    u16 clut;
    SVECTOR* offset;
} KnightShiftDesc;

extern KnightPortalMesh* g_MagicPortalMesh;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicTargetPos[];
extern KnightRingWork* g_MagicRingWork;
extern ModelRenderDesc g_MagicRingRender;
extern MATRIX g_MagicView;
extern MATRIX g_MagicPlace; // of the whole scene on the battlefield
extern KnightModel g_MagicKnightModels[2];
extern s16 g_MagicHiddenUnits;
extern s16 g_MagicFollowers; // targets that move with another one
extern u8 g_MagicSavedFlags[];
extern u8 g_MagicLeaders[];
extern s32 g_MagicTunnelDrawn;
extern void* g_MagicTunnelPrim; // the first two segments of a frame have their own buffer

s32 RotTransPers3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, s32* sxy0, s32* sxy1, s32* sxy2, s32* depth, s32* flag);
s32 MagicEaseCamera(s32 t, s32 weight);
MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
void MagicGetBoneLocalPos(s32 actor, s32 bone, SVECTOR* out);
s32 MagicGetGroundHeight(s32 distance);
void MagicGetKnightPart(MATRIX* bone, SVECTOR* pos);
void MagicDrawKnight(KnightModel* knight);
void MagicStepKnightSkeleton(KnightModel* knight);
void MagicStartKnight(s32* file, KnightModel* knight, void (*update)()); // none of their results is used
void MagicSpawnSwordTrail(KnightModel* knight, s32 duration, KnightTrailDesc* desc);
void MagicDrawEmber(void);
void MagicDrawGroundWave(void);
void MagicQueueKnightDamage(void);
void* MagicAddTintedModel(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim, CVECTOR* tint, s32 fade);

// Parts that the sequence starts
void MagicSpawnFallingTarget(s32 index);
void MagicUpdatePortal(void);
void MagicSpawnDebris(void);
void MagicUpdatePillar(void);
void MagicUpdateFirstKnight(void);
void MagicUpdateKnight2(void);
// From here on the attacks have a result type but never set a result: as void functions they do not match.
s32 MagicUpdateKnight3(void);
s32 MagicUpdateKnight4(void);
s32 MagicUpdateKnight5(void);
s32 MagicUpdateKnight6(void);
s32 MagicUpdateKnight7(void);
s32 MagicUpdateKnight8(void);
s32 MagicUpdateKnight9(void);
s32 MagicUpdateKnight10(void);
s32 MagicUpdateKnight11(void);
s32 MagicUpdateKnight12(void);
s32 MagicUpdateArthur(void);
void MagicStartTunnelA(void);
void MagicStartTunnelB(void);
void MagicStartTunnelRays(void);
void MagicStartTunnelMist(void);
void MagicStartTunnelPulse(void);
void MagicStartTunnelCore(void);
void MagicStartInRays(void);
void MagicDrawShatter(void);

// Looks where the targets are and starts a ring of a slash at each of them.
#define TRIGGER_SLASH_RINGS(effect, spawn)                                                                             \
    if (!g_BattlePaused) {                                                                                             \
        if (effect->frame == 0) {                                                                                      \
            s32 i;                                                                                                     \
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {                                                                   \
                if ((g_MagicTargets >> i) & 1) {                                                                       \
                    MagicGetBoneLocalPos(i, g_BattleModels[i].boneIndices[0], &g_MagicTargetPos[i]);                   \
                }                                                                                                      \
            }                                                                                                          \
        }                                                                                                              \
        MagicAnimationRegister(g_MagicTargets, 0, 0, spawn);                                                           \
        if (++effect->frame > 0) {                                                                                     \
            effect->startFrame = EFFECT_DONE;                                                                          \
        }                                                                                                              \
    }

#endif
