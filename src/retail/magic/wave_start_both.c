//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR origin;
    SVECTOR target;
    u8 pad[12];
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern s16 g_MagicWaveDirection;
extern s16 g_MagicSineTable[4096];
extern u_long g_MagicTexture[];

s32 BattleEffectRegister(void (*callback)(void));
void BattlePlaySoundAtActor(); // called without a prototype
void MagicFlipPage(void);
void MagicUpdateWave(void);

void MagicStart(s32 targetMask, s32 caster) {
    MagicWaveEffect* effect;
    s16 i;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targetMask;
    for (i = 0; i < 4096; i++) {
        g_MagicSineTable[i] = rsin(i);
    }
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateWave)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->origin);
    BattleEntityGetCenter(targetMask, &effect->target);
    if (effect->origin.vz > effect->target.vz) {
        g_MagicWaveDirection *= -1;
    }
    BattlePlaySoundAtActor(0x132, caster, 0x40);
    BattleEffectRegister(MagicFlipPage);
}

// The enemy's version rolls the other way.
void MagicStartAlternate(s32 targetMask, s32 caster) {
    MagicWaveEffect* effect;
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targetMask;
    for (i = 0; i < 4096; i++) {
        g_MagicSineTable[i] = rsin(i);
    }
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateWave)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->origin);
    BattleEntityGetCenter(targetMask, &effect->target);
    if (effect->origin.vz < effect->target.vz) {
        g_MagicWaveDirection *= -1;
    }
    BattlePlaySoundAtActor(0x132, caster, 0x40);
}
