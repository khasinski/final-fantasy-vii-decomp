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
} MagicQuasarEffect;

extern MagicQuasarEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicFlare;
extern s16 g_MagicFlareLevel;
extern SpriteRenderDesc g_MagicOrb;
extern s16 g_MagicOrbFrame;
extern s16 g_MagicOrbLevel;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicTargetCenter;
extern MATRIX g_MagicDirection;
extern s16 g_MagicDistance;
extern u_long g_MagicTexture[];

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MagicDrawBolt(void);
void MagicDrawStorm(void);

void MagicDrawFlare(void) {
    MagicQuasarEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicFlare.color.r = g_MagicFlare.color.g = g_MagicFlare.color.b = g_MagicFlareLevel * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlare, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->scale += 0x800;
        g_MagicFlareLevel--;
        if (++effect->frame == 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Rises, then opens and throws the storm and ten bolts at the targets.
void MagicDrawOrb(void) {
    MagicQuasarEffect* effect = CURRENT_EFFECT;
    MagicQuasarEffect* child;
    SVECTOR direction;
    s16 i;

    BattleSetBillboardMatrix(&effect->pos, (s16)(((rsin(effect->frame * 0x300) * 0x800) >> 12) + 0x3000), 0);
    g_MagicOrb.frameIndex = g_MagicOrbFrame;
    g_MagicOrb.color.r = g_MagicOrb.color.g = g_MagicOrb.color.b = g_MagicOrbLevel * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicOrb, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 15) {
            effect->pos.vy -= 100;
        }
        if (effect->frame == 15) {
            g_MagicOrbFrame++;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->scale = 0x800;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStorm)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            direction.vx = g_MagicTargetCenter.vx - effect->pos.vx;
            direction.vy = g_MagicTargetCenter.vy - effect->pos.vy;
            direction.vz = g_MagicTargetCenter.vz - effect->pos.vz;
            BattleMatrixFromDirection(&direction, &g_MagicDirection);
            g_MagicDistance = SquareRoot0(direction.vx * direction.vx + direction.vy * direction.vy + direction.vz * direction.vz);
            for (i = 0; i < 10; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBolt)];
                child->pos.vx = effect->pos.vx;
                child->pos.vy = effect->pos.vy;
                child->pos.vz = effect->pos.vz;
                child->scale = (g_MagicDistance << 12) / 2000;
                child->velocity.vx = rand() % 1024 - 512;
                child->velocity.vy = rand() % 1024 + 512;
                child->velocity.vz = 1024;
                child->angle = rand() % 8;
                child->kind = i % 2;
            }
        }
        if (effect->frame >= 16) {
            g_MagicOrbLevel--;
        }
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    MagicQuasarEffect* effect = CURRENT_EFFECT;
    MagicQuasarEffect* child;
    SVECTOR unused[7];
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        SET_STAGE_FADE(0x1000);
    }
    if (effect->frame == 13) {
        BattleFixedPointRampInit(2);
    }
    if (effect->frame == 15) {
        BattleFixedPointRampReconfigure(15);
    }
    if (effect->frame == 70) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 80) {
        BattleFixedPointRampUpdateInit(0, 20);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicQuasarEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &g_MagicTargetCenter);
    BattlePlaySoundAtActor(0x131, caster, 0);
}
