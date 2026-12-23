//! PSYQ=3.3 CC1=2.6.3
#include "tail.h"

extern SpriteRenderDesc g_MagicDust;

void MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);
void MagicDrawDebris(void);
void MagicDrawSequence(void);

void MagicDrawDust(void) {
    s32 picture;
    MagicTailEffect* effect = CURRENT_EFFECT;

    picture = effect->frame;
    if (picture >= 8) {
        picture = 7;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)(effect->frame * 0xC0 + 0x2000), 0);
    g_MagicDust.frameIndex = picture;
    g_MagicDust.color.r = g_MagicDust.color.g = g_MagicDust.color.b = 0x60 - effect->frame * 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == DUST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
