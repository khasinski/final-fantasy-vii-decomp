//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 pad14[4];
    s16 target;
    s16 caster;
} MagicAttackEffect;

extern MagicAttackEffect g_BattleEffectSlots[];
extern s32 g_MagicSparkFrames[2]; // a SpriteAnim, of which only the length is read
extern SpriteRenderDesc g_MagicSpark;
extern void* g_BattlePrim;
extern u_long g_MagicTexture[];

void BattleSpawnFloatingIconAtPart(s32 actor, s32 icon, s32 scale);
void MagicDrawBattleImpact(void);

void MagicDrawSpark(void) {
    MagicAttackEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicSpark.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == g_MagicSparkFrames[1]) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A ring of sparks on the ground, then the hit.
void MagicUpdateAttack(void) {
    MagicAttackEffect* effect = CURRENT_EFFECT;
    MagicAttackEffect* child;
    s32 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 32) {
        BattlePlaySoundAtActor(0x30, effect->caster, 0);
    }
    if (effect->frame == 58) {
        for (i = 0; i < 16; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            angle = i * 256;
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = 0;
            child->pos.vz = effect->velocity.vz;
            child->velocity.vx = (rsin(angle) * 200) >> 12;
            child->velocity.vz = (rcos(angle) * 200) >> 12;
            child->velocity.vy = -rand() % 200;
        }
        BattleSpawnFloatingIconAtPart(effect->target, 33, 0x1000);
        BattlePlaySoundAtActor(0x15A, effect->caster, 0);
    }
    if (effect->frame == 68) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBattleImpact)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        BattleQueueTargetImpact(effect->target);
        BattlePlaySoundAtActor(0x141, effect->caster, 0);
    }
    if (++effect->frame == 100) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnAttack(s32 target, s32 caster) {
    MagicAttackEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->caster = caster;
}

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnAttack);
}
