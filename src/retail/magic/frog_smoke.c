//! PSYQ=3.3 CC1=2.6.3
#include "frog.h"

extern SpriteRenderDesc g_MagicSmoke;
extern SpriteAnim g_MagicSmokeRise;
extern SpriteAnim g_MagicSmokeFade;

// A puff that plays two animations one after the other.
void MagicDrawSmoke(void) {
    SpriteAnim* animations[2] = {&g_MagicSmokeRise, &g_MagicSmokeFade};
    MagicFrogEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2400, 0);
    g_MagicSmoke.frames = animations[effect->kind];
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= animations[effect->kind]->frameCount) {
            if (effect->kind == 0) {
                effect->kind = 1;
                effect->frame = 0;
            } else {
                effect->startFrame = EFFECT_DONE;
            }
        }
    }
}
