//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 index;
    s16 pad16;
    s16 target;
    s16 pad1A[3];
} MagicShotEffect;

extern MagicShotEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicShot;
extern s16 g_MagicShotScales[];
extern u8 g_BattleHitActor;
extern u_long g_MagicShotTexture[];
extern u_long g_MagicImpactTexture[];

void MagicDrawImpactExact(void);

void MagicDrawShot(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, g_MagicShotScales[effect->index], 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 12) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateShots(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;
    MagicShotEffect* child;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 3) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShot)];
            child->pos.vx = effect->pos.vx - i * (effect->velocity.vx / 2);
            child->pos.vy = effect->pos.vy - i * (effect->velocity.vy / 2);
            child->pos.vz = effect->pos.vz - i * (effect->velocity.vz / 2);
            child->velocity.vx = effect->velocity.vx;
            child->velocity.vy = effect->velocity.vy;
            child->velocity.vz = effect->velocity.vz;
            child->index = i + effect->frame * 2;
        }
    }
    if (effect->frame == 12) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 11 && effect->frame < 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
        BattleGetPartPosition(effect->target, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
        child->pos.vx += -400 + rand() % 800;
        child->pos.vy += -400 + rand() % 800;
        child->pos.vz += -400 + rand() % 800;
    }
    if (++effect->frame == 40) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnShots(s32 target, s32 caster) {
    MagicShotEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShots)];
    SVECTOR to;

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &to);
    effect->velocity.vx = (to.vx - effect->pos.vx) / 12;
    effect->velocity.vy = (to.vy - effect->pos.vy) / 12;
    effect->velocity.vz = (to.vz - effect->pos.vz) / 12;
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicShotTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicImpactTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnShots);
    BattlePlaySoundAtActor(0x66, caster, 0x40);
}
