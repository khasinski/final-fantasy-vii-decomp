#ifndef RETAIL_MAGIC_BUSHIN2_H
#define RETAIL_MAGIC_BUSHIN2_H

#include "effect.h"

typedef struct {
    u8 pad00[0x8];
    s16 frame;
} Bushin2SpriteDesc;

// One layout for the tasks of the attack. The drawing units name the fields after their own use.
typedef struct {
    s16 state;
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

#define DROP_COUNT 200

// The drops have slots of their own.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 pad16;
    s16 length;
    s16 pad1A[3];
} MagicDrop;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MODEL_POS(index) ((SVECTOR*)((u8*)&g_BattleModels->rootTrans + (index) * sizeof(BattleModel)))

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
extern Bushin2SpriteDesc g_MagicSparkDesc;
extern s32 g_MagicSparkMaxFrame;
extern Bushin2SpriteDesc g_MagicHitSpriteDesc;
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
extern void* g_BattlePrim;
extern u8 g_BattleTargetSlots[]; // targets in the order they are hit
extern u8 g_BattleMenuLocked;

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
