//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];
extern CVECTOR g_BattleStageFarColor;

void MagicDrawFlash(void);
void MagicDrawBlast(void);
void MagicDrawWave(void);

void MagicUpdateAttack(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;
    MagicWaveEffect* child;
    SVECTOR unused[6];
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = 0;
        child->pos.vy = -1200;
        child->pos.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos.vx = 0;
        child->pos.vy = -1200;
        child->pos.vz = 0;
        BattlePlaySoundAtActor(0x164, -1, 0x40);
    }
    if (effect->frame == 12) {
        BattleEffectRegister(MagicDrawFlash);
    }
    if (effect->frame == 28) {
        BattleFixedPointRampUpdateInit(0, 16);
    }
    if (effect->frame == 40) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 50) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicWaveEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 16);
}
