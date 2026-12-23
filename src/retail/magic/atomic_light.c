//! PSYQ=3.3 CC1=2.6.3
#include "atomic.h"

#define SPARKLE_FRAMES 30
#define SPARKLE_FADE_FRAMES 8
#define LIGHT_FRAMES 48

extern SpriteRenderDesc g_MagicSparkle;
extern SpriteRenderDesc g_MagicLight;
extern SpriteAnim* g_MagicLightFrames[2];

// Circles around the target and fades out.
void MagicDrawSparkle(void) {
    SVECTOR offset;
    SVECTOR unused[2]; // the original reserves this space
    MATRIX matrix;
    s32 flag[2];
    MagicAtomicEffect* effect = CURRENT_EFFECT;
    s16 level;

    if (effect->frame < SPARKLE_FRAMES - SPARKLE_FADE_FRAMES) {
        level = SPARKLE_FADE_FRAMES;
    } else {
        level = SPARKLE_FRAMES - effect->frame;
    }
    offset.vx = rcos(effect->angle) * 800 >> 12;
    offset.vz = rsin(effect->angle) * 800 >> 12;
    offset.vy = 0;
    RotMatrixYXZ(&effect->velocity, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTransSV(&offset, &offset, flag);
    BattleSetBillboardMatrix(&offset, effect->scale, 0);
    g_MagicSparkle.color.r = g_MagicSparkle.color.g = g_MagicSparkle.color.b = level << 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSparkle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->angle += 0x100;
        if (++effect->frame == SPARKLE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The two ends of the bolt. They flicker in size.
void MagicDrawLight(void) {
    MagicAtomicEffect* effect = CURRENT_EFFECT;
    s32 flicker = effect->frame % 2;

    BattleSetBillboardMatrix(&effect->pos, (s16)(flicker * 1024 + (effect->kind == 0 ? 0x1000 : 0x2000)), -800);
    g_MagicLight.frames = g_MagicLightFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicLight, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == LIGHT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
