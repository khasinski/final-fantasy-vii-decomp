//! PSYQ=3.3 CC1=2.6.3
#include "graviga1.h"

#define CIRCLE_SPARKS 16

extern SpriteRenderDesc g_MagicFlare;
extern BattleSpriteDesc g_MagicGlow;
extern BattleSpriteDesc g_MagicSpark;
extern SpriteRenderDesc g_MagicHalo;

void MagicDrawFlare(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    s32 depth = BattleSetBillboardMatrix(&effect->pos, 0x1200, 0)->t[2];

    if (depth > 0) {
        BattleAddDrawModePrim(&g_cDb->ot[depth >> 4], 0x20);
        g_MagicFlare.frameIndex = effect->frame;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlare, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Flies to the target, leaving flares behind.
void MagicUpdateShot(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* flare;

    if (g_BattlePaused) {
        return;
    }
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    flare = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)];
    flare->pos = effect->pos;
    if (++effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawGlow(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 size;
    s32 depth;

    frame = effect->frame;
    if (frame < 15) {
        g_MagicGlow.r = g_MagicGlow.g = g_MagicGlow.b = 0x80;
        size = frame * 0x2400 / 15 + 0x100;
    } else if ((frame -= 15) < 20) {
        g_MagicGlow.r = g_MagicGlow.g = g_MagicGlow.b = 0x80;
        size = 0x2500;
    } else if ((frame -= 20) < 15) {
        g_MagicGlow.r = g_MagicGlow.g = g_MagicGlow.b = -(frame << 7) / 15 + 0x80;
        size = frame * 0x1B00 / 15 + 0x2500;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    depth = BattleSetBillboardMatrix(&effect->pos, (s16)size, effect->depth)->t[2];
    if (depth > 0) {
        BattleAddDrawModePrim(&g_cDb->ot[depth >> 4], 0x20);
        g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Sparks on a figure of eight that turns around the target.
void MagicDrawCircle(void) {
    SVECTOR point;
    SVECTOR unused; // the original reserves this space
    MATRIX matrix;
    MagicGravityEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 radius;
    s32 angle;
    s32 i;

    frame = effect->frame;
    if (frame < 5) {
        g_MagicSpark.r = g_MagicSpark.g = g_MagicSpark.b = (frame << 7) / 5;
    } else if ((frame -= 5) < 30) {
        g_MagicSpark.r = g_MagicSpark.g = g_MagicSpark.b = 0x80;
    } else if ((frame -= 30) < 5) {
        g_MagicSpark.r = g_MagicSpark.g = g_MagicSpark.b = -(frame << 7) / 5 + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    radius = (effect->depth * (((rsin(((effect->startFrame + effect->frame) << 12) / 30) << 10) >> 12) + 0xC00)) >> 12;
    for (i = 0; i < CIRCLE_SPARKS; i++) {
        angle = (effect->frame << 6) + (i << 8);
        point.vx = (((rsin(angle) * rcos(angle)) >> 12) * radius) >> 12;
        point.vy = (rcos(angle) * radius) >> 12;
        point.vz = 0;
        RotMatrixYXZ(&effect->velocity, &matrix);
        ApplyMatrixSV(&matrix, &point, &point);
        point.vx += effect->pos.vx;
        point.vy += effect->pos.vy;
        point.vz += effect->pos.vz;
        BattleSetBillboardMatrix(&point, 0x900, 0);
        g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->velocity.vx += 0x50;
        effect->velocity.vy += 0x40;
        effect->velocity.vz += 0x50;
        effect->frame++;
    }
}

void MagicDrawHalo(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix;
    s32 frame;

    frame = effect->frame;
    if (frame < 5) {
        g_MagicHalo.color.r = g_MagicHalo.color.g = g_MagicHalo.color.b = (frame << 7) / 5;
    } else if ((frame -= 5) < 40) {
        g_MagicHalo.color.r = g_MagicHalo.color.g = g_MagicHalo.color.b = 0x80;
    } else if ((frame -= 40) < 5) {
        g_MagicHalo.color.r = g_MagicHalo.color.g = g_MagicHalo.color.b = -(frame << 7) / 5 + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicHalo.frameIndex = (effect->frame + effect->startFrame) % 12;
    matrix = BattleSetBillboardMatrix(&effect->pos, effect->size, effect->depth);
    matrix->t[0] += effect->velocity.vx;
    matrix->t[1] += effect->velocity.vy;
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHalo, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
