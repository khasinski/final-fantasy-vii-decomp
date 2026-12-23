//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

#define HIT_FRAMES 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[2];
    s16 scale;
    s16 fade;
    s16 pad1C[2];
} Bushin2ImpactEffect;

extern Bushin2ImpactEffect g_BattleEffectSlots[];

extern SpriteRenderDesc g_MagicImpact;
extern s32 g_MagicImpactFrameCount; // of its animation

// The flash of the later hits: grows for two frames, then fades.
void MagicDrawBushinHit(void) {
    Bushin2ImpactEffect* effect = CURRENT_EFFECT;
    MATRIX local; // unused, like `view`: left over, MagicDrawBushinBeam in bushin2_rings.c has them for its model
    MATRIX view;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    SetFarColor(0, 0, 0);
    g_MagicHitModel.color = effect->fade;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHitModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 2) {
            effect->scale += 0x2000;
        }
        if (effect->frame >= 2) {
            effect->fade += 0x2A8;
        }
        if (++effect->frame == HIT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBushinSpark(void) {
    Bushin2ImpactEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicSparkDesc.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSparkDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->vel.vx;
        effect->pos.vy += effect->vel.vy;
        effect->pos.vz += effect->vel.vz;
        effect->vel.vx = (effect->vel.vx * 192) / 256;
        effect->vel.vy = (effect->vel.vy * 192) / 256;
        effect->vel.vz = (effect->vel.vz * 192) / 256;
        if (++effect->frame == g_MagicSparkMaxFrame) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Sparks along the ground in every direction, all with the same speed upwards.
void MagicSpawnBushinSparks(SVECTOR* pos, s16 speed, s16 velY, s16 count) {
    Bushin2ImpactEffect* child;
    s16 i;
    s16 angle;

    for (i = 0; i < count; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBushinSpark)];
        child->pos.vx = pos->vx;
        child->pos.vy = pos->vy;
        child->pos.vz = pos->vz;
        angle = rand() % 0x1000;
        child->vel.vx = (rsin(angle) * speed) >> 12;
        child->vel.vz = (rcos(angle) * speed) >> 12;
        child->scale = rand() % 0x1800 + 0x1000;
        child->vel.vy = velY;
    }
}

void MagicDrawImpact(void) {
    Bushin2ImpactEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicImpact.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicImpact, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == g_MagicImpactFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
