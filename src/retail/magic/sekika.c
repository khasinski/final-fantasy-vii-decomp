//! PSYQ=3.3 CC1=2.6.3
#include "sekika.h"

extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffAnims[3];
extern SpriteRenderDesc g_MagicSpark;
extern s32 g_MagicSparkFrames;
extern SpriteRenderDesc g_MagicDust;

void MagicDrawPuff(void) {
    MagicStoneEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffAnims[effect->type];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame == g_MagicPuffAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A spark that circles its place and rises.
void MagicDrawOrbitSpark(void) {
    MagicStoneEffect* effect = CURRENT_EFFECT;
    SVECTOR pos;

    pos.vx = effect->pos.vx + (rcos(effect->angle) * effect->radius >> 12);
    pos.vz = effect->pos.vz + (rsin(effect->angle) * effect->radius >> 12);
    pos.vy = effect->pos.vy;
    BattleSetBillboardMatrix(&pos, 0x2000, 0);
    g_MagicSpark.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 50;
        effect->angle += 0x100;
        effect->frame++;
        if (effect->frame == g_MagicSparkFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawDust(void) {
    MagicStoneEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x3000, 0);
    g_MagicDust.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 20;
        effect->frame++;
        if (effect->frame == g_MagicSparkFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
