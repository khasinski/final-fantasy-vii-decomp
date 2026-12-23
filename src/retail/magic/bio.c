//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 pad06;
    SVECTOR pos;
    s16 scale;
    s16 speed;
    s16 pad14[6];
} MagicBubbleEffect;

extern MagicBubbleEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicBubble;
extern SpriteRenderDesc g_MagicSplash;

void MagicDrawBubble(void) {
    MagicBubbleEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 10) {
        *(u32*)&g_MagicBubble.color = 0x2C808080;
    } else {
        frame -= 10;
        if (frame < 10) {
            g_MagicBubble.color.cd = 0x2E;
            g_MagicBubble.color.r = g_MagicBubble.color.g = g_MagicBubble.color.b = -(frame << 7) / 10 + 0x80;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    g_MagicBubble.frameIndex = effect->frame % 7;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy -= effect->speed;
    }
}

void MagicDrawSplash(void) {
    MagicBubbleEffect* effect = CURRENT_EFFECT;

    g_MagicSplash.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateBubbles(void) {
    MagicBubbleEffect* effect = CURRENT_EFFECT;
    MagicBubbleEffect* child;
    s32 spread;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 0 && effect->frame < 15) {
        if (effect->frame % 4 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
            spread = 500;
            child->pos.vx = effect->pos.vx - spread + rand() % 1000;
            child->pos.vy = 0;
            child->pos.vz = effect->pos.vz - spread + rand() % 1000;
            child->scale = rand() % 1280 + 0x1000;
            child->speed = rand() % 90 + 60;
        }
        if (effect->frame >= 0 && effect->frame < 15 && effect->frame % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            child->pos.vx = effect->pos.vx + rand() % 800 - 400;
            child->pos.vy = effect->pos.vy + rand() % 800 - 400;
            child->pos.vz = effect->pos.vz + rand() % 800 - 400;
            child->scale = rand() % 2304 + 0x700;
        }
    }
    frame = effect->frame;
    if (frame == 15) {
        BattleQueueTargetImpact(effect->target);
        if (effect->frame == frame) {
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}
