//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[6];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern u8 g_MagicTexture[];

void MagicFlipPage(void);
void MagicUpdateAttack(void);

void MagicStart(s32 targets, s32 caster) {
    MagicSpriteEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattlePlaySoundAtActor(0xBA, caster, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
}
