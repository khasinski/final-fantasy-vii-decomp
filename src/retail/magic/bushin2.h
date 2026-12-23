#ifndef RETAIL_MAGIC_BUSHIN2_H
#define RETAIL_MAGIC_BUSHIN2_H

#include "effect.h"

typedef struct {
    u8 pad00[0x8];
    s16 frame;
} Bushin2SpriteDesc;

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Bushin2PoolSlot;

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
extern Bushin2PoolSlot g_MagicPool[200];
extern s16 g_MagicPoolCursor;
extern s16 g_MagicDoneFlag;
extern void* g_BattlePrim;

void MagicDrawVortex(s16 alpha);
void MagicSpawnBushinSparks(SVECTOR* pos, s16 speed, s16 velY, s16 count);
void MagicDrawBushinPart(void);

#endif
