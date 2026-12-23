//! PSYQ=3.3 CC1=2.6.3
#include "heart2.h"

void BattleModelDeactivate(u8 actor);

extern s32 g_MagicTargetMask;
extern s32 g_MagicCaster;
extern s32 g_MagicFirstTarget;
extern s16 g_BattleHitTargetMask;
extern s32 g_MagicRadius;
extern s32 g_MagicSparkleMinScale;
extern s32 g_MagicSparkleMaxScale;
extern SVECTOR g_MagicCenter;
extern u16 g_MagicPalette[16];

// The victim shrinks into the light. Then its model is put back in place and switched off.
void MagicUpdateDying(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= DYING_FRAMES) {
        g_BattleModels[effect->target].rootTrans = effect->pos;
        g_BattleModels[effect->target].scale = effect->scale;
        BattleModelDeactivate(effect->target);
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_BattleModels[effect->target].scale = effect->scale + -effect->scale * effect->frame / DYING_FRAMES;
    g_BattleModels[effect->target].rootTrans.vx += effect->velocity.vx;
    g_BattleModels[effect->target].rootTrans.vy += effect->velocity.vy;
    g_BattleModels[effect->target].rootTrans.vz += effect->velocity.vz;
    effect->frame++;
}

void MagicUpdateHeart(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;
    MagicHeartEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGround)];
        child->pos = g_MagicCenter;
    }
    if (effect->frame >= 0 && effect->frame < 30) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
            child->pos.vx = g_MagicCenter.vx + rand() % (g_MagicRadius * 2) - g_MagicRadius;
            child->pos.vy = -rand() % g_MagicRadius;
            child->pos.vz = g_MagicCenter.vz + rand() % (g_MagicRadius * 2) - g_MagicRadius;
            child->velocity.vx = (g_MagicCenter.vx - child->pos.vx) / SPARKLE_FRAMES;
            child->velocity.vy = -child->pos.vy / SPARKLE_FRAMES;
            child->velocity.vz = (g_MagicCenter.vz - child->pos.vz) / SPARKLE_FRAMES;
            child->scale = g_MagicSparkleMinScale + rand() % (g_MagicSparkleMaxScale - g_MagicSparkleMinScale);
        }
    }
    if (effect->frame == 2) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos = g_MagicCenter;
        child->pos.vy = 0;
    }
    if (effect->frame == 20) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                if ((g_BattleHitTargetMask >> i) & 1) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDying)];
                    child->pos = g_BattleModels[i].rootTrans;
                    child->scale = g_BattleModels[i].scale;
                    child->target = i;
                    child->velocity.vx = (g_MagicCenter.vx - child->pos.vx) / DYING_FRAMES;
                    child->velocity.vy = (g_MagicCenter.vy - child->pos.vy) / DYING_FRAMES;
                    child->velocity.vz = (g_MagicCenter.vz - child->pos.vz) / DYING_FRAMES;
                } else {
                    BattleQueueTargetImpact(i);
                }
            }
        }
    }
    if (effect->frame == 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Fifteen copies of the palette, each turned by one more colour.
void MagicCardResolve(s32 target, s32 caster) {
    u16* source;
    s32 color;
    s32 i;
    s32 j;

    BattleEntityGetCenter(g_MagicTargetMask, &g_MagicCenter);
    source = &g_MagicPalette[1];
    for (i = 0; i < 15; i++) {
        color = *source++;
        g_MagicPalettes[i][0] = 0;
        for (j = 0; j < 15; j++) {
            g_MagicPalettes[j][(j + i) % 15 + 1] = color;
        }
    }
    BattleEffectRegister(MagicUpdateHeart);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), 0x4F);
}

// Sizes everything to the first target.
void MagicCardTrigger(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;
    s32 radius;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 90) {
        radius = g_BattleModels[g_MagicFirstTarget].collisionRadius + 224;
        if (radius > 1900) {
            radius = 1900;
        }
        g_MagicGroundScale = (radius << 12) / 560;
        g_MagicRadius = radius * 5000 / 1295;
        g_MagicPillarScale = g_MagicGroundScale * 0x3000 / 9472;
        g_MagicSparkleMinScale = g_MagicGroundScale * 0x500 / 9472;
        g_MagicSparkleMaxScale = g_MagicGroundScale * 0x1200 / 9472;
        MagicCardResolve(g_MagicFirstTarget, g_MagicCaster);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
