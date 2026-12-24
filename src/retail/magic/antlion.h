#ifndef RETAIL_MAGIC_ANTLION_H
#define RETAIL_MAGIC_ANTLION_H

#include "effect.h"

// The ground opens to a pit of whirling sand that swallows the targets, and closes again.
#define PIT_OPEN_FRAMES 30
#define PIT_STAY_FRAMES 60
#define PIT_CLOSE_FRAMES 30
#define PIT_FRAMES (PIT_OPEN_FRAMES + PIT_STAY_FRAMES + PIT_CLOSE_FRAMES)
#define PIT_DEPTH 1000
#define PIT_RINGS 16
#define PIT_SEGMENTS 16

typedef struct {
    SVECTOR* v[4];
    POLY_GT4 bgPrims[2];
    POLY_GT4 drawPrims[4];
} AntlionPitQuad;

typedef struct {
    SVECTOR verts[PIT_RINGS + 1][PIT_SEGMENTS];
    AntlionPitQuad quads[PIT_RINGS][PIT_SEGMENTS];
    CVECTOR colors[PIT_RINGS + 1];
} AntlionPitMesh;

// Variables in the scratchpad.
typedef struct {
    s32 pad00[6];
    s32 otz;
    s32 p;
    s32 flag;
    MATRIX mat;
    VECTOR scale;
    CVECTOR color;
} AntlionPitWork;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} AntlionShadowWork;

typedef struct {
    SVECTOR pos;
    SVECTOR turned;
    MATRIX mat;
} AntlionSinkWork;

typedef struct {
    SVECTOR rot;
    MATRIX mat;
    s32 otz;
    s32 p;
    s32 flag;
} AntlionSandWork;

typedef struct {
    s16 startFrame; // a target that sinks: its number
    s16 frame;
    SVECTOR pos;      // of a target: where it stood
    SVECTOR rot;      // of a target: how it stood; of a grain of sand: its speed
    s16 specialFlags; // of a target before the attack
    s16 pad16[5];
} AntlionEffect;

extern s32 g_dbIndex;
extern DB g_db[2];
extern void* g_BattleStageFirstPart;
extern u8 g_BattleMenuLocked;

extern SVECTOR g_MagicPlaceAngle;
extern MATRIX g_MagicPlace;
extern s32 g_MagicPitOffsetZ;
extern ModelRenderDesc g_MagicStageModel;
extern TILE g_MagicClearTile;
extern POLY_FT4 g_MagicBgPoly;
extern AntlionPitMesh* g_MagicPitMesh;
extern SVECTOR g_MagicVortexRot0;
extern SVECTOR g_MagicVortexRot1;
extern CVECTOR g_MagicSandColor;
extern AntlionSandWork* g_MagicSandWork;
extern s32 g_MagicSandAccum;
extern DR_ENV g_MagicDrawEnv;
extern DR_AREA g_MagicDrawArea;
extern DR_OFFSET g_MagicDrawOffset;
extern u16 g_MagicDrawOffsetPos[2];
extern MATRIX g_MagicView;
extern s16 g_MagicTargetMask;
extern s32 g_MagicPitScale;
extern s16 g_MagicCameraScript[];
extern u8 g_MagicTimData[];

extern void* MagicDrawModelPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim);
extern s32 MagicEaseCamera(s32 t, s32 mode);
extern void MagicDrawGroundWave(void);
extern s32 MagicGetPitHeight(SVECTOR* pos);
extern void MagicUpdatePit(void);
extern void MagicDrawPitEffect(void);
extern void MagicUpdateVortex(void);
extern void MagicSinkBystander(void);
extern void MagicSwallowTarget(void);
extern void MagicSpawnSandParticles(void);
extern void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);

#endif
