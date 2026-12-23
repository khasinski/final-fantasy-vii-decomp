//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 kind;
    s16 pad18[4];
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern SpriteRenderDesc g_MagicBurst;
extern SpriteAnim* g_MagicBurstFrames[6];
extern SpriteRenderDesc g_MagicSmoke;

void BattleFixedPointRampUpdateInit(s32 level, s32 frames);

void MagicDrawDarkness(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;

    if (effect->frame == 0) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        BattleFixedPointRampUpdateInit(0x1000, 20);
    }
    if (++effect->frame == 40) {
        BattleFixedPointRampUpdateInit(0, 20);
        effect->startFrame = EFFECT_DONE;
    }
}

// The last kind is larger and flies away.
void MagicDrawBurst(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->kind == 5 ? 0x3000 : 0x2000, 0);
    g_MagicBurst.frames = g_MagicBurstFrames[effect->kind];
    g_MagicBurst.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->kind == 5) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame == g_MagicBurstFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSmoke(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;
    s32 picture;
    s16 scale;

    picture = effect->frame;
    if (picture >= 8) {
        picture = 7;
    }
    scale = effect->frame * 192 + 0x2000;
    BattleSetBillboardMatrix(&effect->pos, scale, 0);
    g_MagicSmoke.frameIndex = picture;
    g_MagicSmoke.color.r = g_MagicSmoke.color.g = g_MagicSmoke.color.b = 96 - effect->frame * 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 24) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
