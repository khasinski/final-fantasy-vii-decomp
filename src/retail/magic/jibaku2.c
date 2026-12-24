//! PSYQ=3.3 CC1=2.6.3
#include "jibaku2.h"

#define SMOKE_FRAMES 24
#define SMOKE_PICTURES 8

extern SpriteRenderDesc g_MagicBurst;
extern SpriteAnim* g_MagicBurstFrames[BURST_KINDS];
extern SpriteRenderDesc g_MagicSmoke;

// Darkens the stage and lights it again.
void MagicUpdateDarkness(void) {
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

// The kind that flies away is larger.
void MagicDrawBurst(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->kind == BURST_FLYING ? 0x3000 : 0x2000, 0);
    g_MagicBurst.frames = g_MagicBurstFrames[effect->kind];
    g_MagicBurst.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->kind == BURST_FLYING) {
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
    if (picture >= SMOKE_PICTURES) {
        picture = SMOKE_PICTURES - 1;
    }
    scale = effect->frame * 192 + 0x2000;
    BattleSetBillboardMatrix(&effect->pos, scale, 0);
    g_MagicSmoke.frameIndex = picture;
    g_MagicSmoke.color.r = g_MagicSmoke.color.g = g_MagicSmoke.color.b = 96 - effect->frame * 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == SMOKE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
