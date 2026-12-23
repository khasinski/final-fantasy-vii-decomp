#ifndef MAGIC_GAISEI_H
#define MAGIC_GAISEI_H

#include "model_prims_scatter.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[3];
    s16 type;
    s16 slot;
    s16 caster;
} MagicMeteorEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SHARD_COUNT 112
#define ACTOR_COUNT 10
#define FLIGHT_FRAMES 10
#define BLAST_FRAMES 15
#define SWELL_FRAMES 30
#define GROUND_FRAMES 50
#define SHAKE_FRAMES 40
#define UPDATE_FRAMES 112

extern MagicMeteorEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern void* g_BattlePrim;
extern SVECTOR g_MagicRestPositions[ACTOR_COUNT];
extern s16 g_MagicNearestVertices[ACTOR_COUNT];
extern s16 g_MagicGroundModel[]; // the shape between the two below
extern VECTOR g_MagicPagePos;

void MagicDrawSmoke(void);
void MagicUpdateMeteor(void);
void MagicDrawBlast(void);
void MagicDrawGlow(void);
void MagicUpdateFall(void);
void MagicFindVertices(void);
void MagicDrawDebris(void);
void MagicRandomOffset(s32 low, s32 range, SVECTOR* offset);

#endif
