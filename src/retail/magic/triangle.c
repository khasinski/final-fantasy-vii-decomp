//! PSYQ=3.3 CC1=2.6.3
#include "triangle.h"

extern SpriteRenderDesc g_MagicSmoke;
extern SpriteAnim* g_MagicSmokeAnims[5];

void MagicDrawSmoke(void) {
    MagicTriangleEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicSmoke.color.r = g_MagicSmoke.color.g = g_MagicSmoke.color.b = effect->type == SMOKE_PLAIN ? 0x40 : 0x60;
    g_MagicSmoke.frames = g_MagicSmokeAnims[effect->type];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == g_MagicSmokeAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
