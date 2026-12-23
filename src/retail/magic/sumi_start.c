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
} MagicInkEffect;

extern MagicInkEffect g_BattleEffectSlots[];
extern s16 g_MagicVariant;
extern SpriteRenderDesc g_MagicInk;
extern s16 g_MagicInkSizes[];
extern u_long g_MagicTexture[];

void MagicDrawSplash(void);

void MagicDrawInk(void) {
    MagicInkEffect* effect = CURRENT_EFFECT;
    s32 depth = BattleSetBillboardMatrix(&effect->pos, (s16)(g_MagicInkSizes[effect->angle] * 0x180 >> 8), 0)->t[2];

    if (depth > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[depth >> 4], 0x20);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicInk, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 12) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two shots: the first kind keeps spraying, the other is three quick drops.
void MagicUpdateAttack(void) {
    MagicInkEffect* effect = CURRENT_EFFECT;
    MagicInkEffect* child;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    switch (g_MagicVariant) {
    case 0:
        if (effect->frame < 12 && effect->frame % 4 != 3) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInk)];
                child->pos.vx = effect->pos.vx - i * (effect->velocity.vx / 2);
                child->pos.vy = effect->pos.vy - i * (effect->velocity.vy / 2);
                child->pos.vz = effect->pos.vz - i * (effect->velocity.vz / 2);
                child->velocity.vx = effect->velocity.vx;
                child->velocity.vy = effect->velocity.vy;
                child->velocity.vz = effect->velocity.vz;
                child->angle = effect->frame % 4 * 2 + i;
            }
        }
        if (effect->frame == 12) {
            BattleQueueTargetImpact(effect->scale);
        }
        if (effect->frame == 12) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            BattleGetPartPosition(effect->scale, g_BattleModels[effect->scale].boneIndices[0], &child->pos);
            child->angle = 0;
        }
        if (++effect->frame == 40) {
            effect->startFrame = EFFECT_DONE;
        }
        break;
    case 1:
        if (effect->frame < 3) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInk)];
                child->pos.vx = effect->pos.vx - i * (effect->velocity.vx / 2);
                child->pos.vy = effect->pos.vy - i * (effect->velocity.vy / 2);
                child->pos.vz = effect->pos.vz - i * (effect->velocity.vz / 2);
                child->velocity.vx = effect->velocity.vx;
                child->velocity.vy = effect->velocity.vy;
                child->velocity.vz = effect->velocity.vz;
                child->angle = effect->frame % 3 * 2 + i;
            }
        }
        if (effect->frame == 10) {
            BattleQueueTargetImpact(effect->scale);
        }
        if (effect->frame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            BattleGetPartPosition(effect->scale, g_BattleModels[effect->scale].boneIndices[0], &child->pos);
        }
        if (++effect->frame == 40) {
            effect->startFrame = EFFECT_DONE;
        }
        break;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicInkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    SVECTOR center;

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &center);
    switch (g_MagicVariant) {
    case 0:
        effect->velocity.vx = (center.vx - effect->pos.vx) / 12;
        effect->velocity.vy = (center.vy - effect->pos.vy) / 12;
        effect->velocity.vz = (center.vz - effect->pos.vz) / 12;
        break;
    case 1:
        effect->velocity.vx = (center.vx - effect->pos.vx) / 10;
        effect->velocity.vy = (center.vy - effect->pos.vy) / 10;
        effect->velocity.vz = (center.vz - effect->pos.vz) / 10;
        break;
    }
    effect->scale = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x8A, caster, 0x40);
}

void MagicStartAlternate(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x8A, caster, 0x40);
    g_MagicVariant = 1;
}
