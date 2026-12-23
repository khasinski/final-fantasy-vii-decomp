#ifndef RETAIL_MAGIC_BUSHIN2_H
#define RETAIL_MAGIC_BUSHIN2_H

#include "effect.h"

// One layout for the tasks of the attack. The drawing units name the fields after their own use.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel; // or a rotation
    s16 duration; // or an angle, or how slowly a ring grows
    s16 pad16;
    s16 scale;
    s16 fade; // or how far a ring has grown, in per cent
    s16 target;
    s16 pad1E;
} Bushin2Effect;

#define TARGET_DISTANCE 1500 // of the caster, from the edge of the target
#define DROP_COUNT 200

// The drops have slots of their own.
typedef struct {
    s16 startFrame; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 pad16;
    s16 length;
    s16 pad1A[3];
} MagicDrop;

#define MODEL_POS(index) ((SVECTOR*)((u8*)&g_BattleModels->rootTrans + (index) * sizeof(BattleModel)))

typedef struct {
    s16 r;
    s16 g;
    s16 b;
} MagicStageColor;

extern ModelRenderDesc g_MagicRingModelA;
extern ModelRenderDesc g_MagicRingModelB;
extern ModelRenderDesc g_MagicBeamModel;
extern VECTOR g_MagicBeamScale;
extern SVECTOR g_MagicSlashRotA;
extern VECTOR g_MagicSlashScaleA;
extern ModelRenderDesc g_MagicSlashModelA;
extern SVECTOR g_MagicSlashRotB;
extern VECTOR g_MagicSlashScaleB;
extern ModelRenderDesc g_MagicSlashModelB;
extern ModelRenderDesc g_MagicHitModel;
extern SpriteRenderDesc g_MagicSparkDesc;
extern s32 g_MagicSparkMaxFrame;
extern SpriteRenderDesc g_MagicHitSpriteDesc;
extern s32 g_MagicHitSpriteMaxFrame;
extern SVECTOR g_MagicPillarRot;
extern VECTOR g_MagicPillarScale;
extern s32 g_MagicPillarAlpha;
extern SVECTOR g_MagicWaveRotA;
extern VECTOR g_MagicWaveScaleA;
extern ModelRenderDesc g_MagicWaveModelA;
extern SVECTOR g_MagicWaveRotB;
extern VECTOR g_MagicWaveScaleB;
extern ModelRenderDesc g_MagicWaveModelB;
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern s16 g_MagicDropIndex;
extern s16 g_MagicDone;
extern s16 g_MagicCaster;
extern u8 g_BattleTargetSlots[]; // targets in the order they are hit
extern u8 g_BattleMenuLocked;

#define ROUND_COUNT 15
#define LAST_ROUND (ROUND_COUNT - 1)
#define TABLE_SIZE 16
extern s16 g_MagicRoundFrames[TABLE_SIZE];
extern s16 g_MagicHitFrames[TABLE_SIZE];
extern s16 g_MagicRingScales[TABLE_SIZE];
extern s16 g_MagicRingRolls[TABLE_SIZE];
extern s16 g_MagicHitScales[TABLE_SIZE];
extern s16 g_MagicHitDurations[TABLE_SIZE];
extern s16 g_MagicBeamCounts[TABLE_SIZE];
extern s16 g_MagicWaveScales[TABLE_SIZE];
extern MagicStageColor g_MagicStageColors[LAST_ROUND];

void MagicDrawVortex(s16 alpha);
void MagicSpawnBushinSparks(SVECTOR* pos, s16 speed, s16 velY, s16 count);
void MagicDrawBushinRingA(void);
void MagicDrawBushinRingB(void);
void MagicDrawBushinBeam(void);
void MagicDrawBushinSlashA(void);
void MagicDrawBushinSlashB(void);
void MagicDrawDrop(void);
void MagicDrawTunnel(void);
void MagicDrawOrb(void);
void MagicDrawBushinHit(void);
void MagicSpawnHitSprites(void);
void MagicDrawBushinPillar(void);
void MagicDrawBushinWaveA(void);
void MagicDrawBushinWaveB(void);
void MagicDrawBurst(void);
void MagicDrawFlash(void);
void MagicUpdateBushin(void);
void MagicUpdateDrops(void);
void MagicInitDrops(void);
s16 MagicAllocDrop(void);
MATRIX* MagicSetSceneMatrix(SVECTOR* pos, SVECTOR* rotation, s16 size);

#endif
