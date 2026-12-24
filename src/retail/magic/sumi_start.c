//! PSYQ=3.3 CC1=2.6.3
#include "sumi.h"

enum { INK_SPRAY, INK_DROPS }; // of g_MagicVariant

// Frames that the ink takes to the target.
#define SPRAY_FLIGHT 12
#define DROPS_FLIGHT 10
#define INK_FRAMES 12 // how long the ink is seen, in both variants

extern s16 g_MagicVariant;
extern SpriteRenderDesc g_MagicInk;
extern s16 g_MagicInkSizes[];
extern u_long g_MagicTexture[];

void MagicDrawInk(void) {
    MagicInkEffect* effect = CURRENT_EFFECT;
    s32 depth = BattleSetBillboardMatrix(&effect->pos, (s16)(g_MagicInkSizes[effect->size] * 0x180 >> 8), 0)->t[2];

    if (depth > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[depth >> 4], BLEND_ADD);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicInk, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == INK_FRAMES) {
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
    case INK_SPRAY:
        if (effect->frame < 12 && effect->frame % 4 != 3) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInk)];
                child->pos.vx = effect->pos.vx - i * (effect->velocity.vx / 2);
                child->pos.vy = effect->pos.vy - i * (effect->velocity.vy / 2);
                child->pos.vz = effect->pos.vz - i * (effect->velocity.vz / 2);
                child->velocity.vx = effect->velocity.vx;
                child->velocity.vy = effect->velocity.vy;
                child->velocity.vz = effect->velocity.vz;
                child->size = effect->frame % 4 * 2 + i;
            }
        }
        if (effect->frame == SPRAY_FLIGHT) {
            BattleQueueTargetImpact(effect->target);
        }
        if (effect->frame == SPRAY_FLIGHT) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->size = 0;
        }
        if (++effect->frame == 40) {
            effect->startFrame = EFFECT_DONE;
        }
        break;
    case INK_DROPS:
        if (effect->frame < 3) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInk)];
                child->pos.vx = effect->pos.vx - i * (effect->velocity.vx / 2);
                child->pos.vy = effect->pos.vy - i * (effect->velocity.vy / 2);
                child->pos.vz = effect->pos.vz - i * (effect->velocity.vz / 2);
                child->velocity.vx = effect->velocity.vx;
                child->velocity.vy = effect->velocity.vy;
                child->velocity.vz = effect->velocity.vz;
                child->size = effect->frame % 3 * 2 + i;
            }
        }
        if (effect->frame == DROPS_FLIGHT) {
            BattleQueueTargetImpact(effect->target);
        }
        if (effect->frame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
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
    case INK_SPRAY:
        effect->velocity.vx = (center.vx - effect->pos.vx) / SPRAY_FLIGHT;
        effect->velocity.vy = (center.vy - effect->pos.vy) / SPRAY_FLIGHT;
        effect->velocity.vz = (center.vz - effect->pos.vz) / SPRAY_FLIGHT;
        break;
    case INK_DROPS:
        effect->velocity.vx = (center.vx - effect->pos.vx) / DROPS_FLIGHT;
        effect->velocity.vy = (center.vy - effect->pos.vy) / DROPS_FLIGHT;
        effect->velocity.vz = (center.vz - effect->pos.vz) / DROPS_FLIGHT;
        break;
    }
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x8A, caster, AKAO_PAN_CENTER);
}

void MagicStartAlternate(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x8A, caster, AKAO_PAN_CENTER);
    g_MagicVariant = INK_DROPS;
}
