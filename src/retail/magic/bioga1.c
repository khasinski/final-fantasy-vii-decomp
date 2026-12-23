//! PSYQ=3.3 CC1=2.6.3
#include "bioga1.h"

extern SpriteRenderDesc g_MagicBubble;

void MagicDrawBubble(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 10) {
        *(s32*)&g_MagicBubble.color = 0x2C808080;
    } else if ((frame -= 10) < 10) {
        g_MagicBubble.color.cd = 0x2E;
        g_MagicBubble.color.r = g_MagicBubble.color.g = g_MagicBubble.color.b = -(frame << 7) / 10 + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicBubble.frameIndex = effect->frame % 7;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy -= effect->speed;
    }
}

void MagicSpawnBubbles(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    MagicPoisonEffect* bubble;
    s32 size;

    if (g_BattlePaused) {
        return;
    }
    bubble = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
    bubble->pos.vx = effect->pos.vx + (((rand() % 2000 - 1000) * effect->size) >> 12);
    bubble->pos.vy = 0;
    bubble->pos.vz = effect->pos.vz + (((rand() % 2000 - 1000) * effect->size) >> 12);
    size = ((rand() % 2560 + 0x1000) * effect->size) >> 12;
    if (size > 0x7FFF) {
        size = 0x7FFF;
    }
    bubble->size = size;
    bubble->speed = rand() % 140 + 10;
    if (++effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdatePoison(void) {
    MagicPoisonEffect* effect = CURRENT_EFFECT;
    MagicPoisonEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos = effect->pos;
        child->size = effect->size;
    }
    if (effect->frame >= 0 && effect->frame < 8 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLayer)];
        child->startFrame = effect->frame / 2;
        child->pos.vx = effect->pos.vx + rand() % 2048 - 0x400;
        child->pos.vy = effect->pos.vy + rand() % 2048 - 0x400;
        child->pos.vz = effect->pos.vz + rand() % 2048 - 0x400;
        child->size = effect->size;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnBubbles)];
        child->pos = effect->pos;
        child->size = effect->size;
    }
    if (effect->frame == 30) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnPoison(s32 target, s32 caster) {
    MagicPoisonEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePoison)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->size = BattleGetTargetRadius(target);
}
