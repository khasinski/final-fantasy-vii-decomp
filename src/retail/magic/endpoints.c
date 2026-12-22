//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

s32 BattleEffectRegister(void (*callback)(void));

#ifndef MAGIC_SOURCE_BONE
#define MAGIC_SOURCE_BONE 0
#endif

typedef struct {
    s16 startFrame;
    s16 animationFrame;
    SVECTOR from;
    SVECTOR to;
#ifdef MAGIC_EARLY_TARGET
    u8 pad14[4];
    s16 target;
    u8 pad1A[6];
#else
    u8 pad14[8];
    s16 target;
    s16 pad1E;
#endif
} MagicPathEffect;

extern MagicPathEffect g_BattleEffectSlots[];
void MagicUpdatePath(void);

#ifdef MAGIC_SHARED_START
extern SVECTOR g_MagicPathStart;
#define MagicSpawnPath MagicAttachTarget
#define PATH_START (&g_MagicPathStart)
#else
#define PATH_START (&effect->from)
#endif

void MagicSpawnPath(s32 target, s32 caster) {
    MagicPathEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[MAGIC_SOURCE_BONE], PATH_START);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->to);
    effect->target = target;
}
