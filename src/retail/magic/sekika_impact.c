//! PSYQ=3.3 CC1=2.6.3
#include "sekika.h"

extern SpriteRenderDesc g_MagicImpact;
extern SpriteAnim g_MagicImpactOpen;
extern SpriteAnim g_MagicImpactFade;

// The spark at the end of a beam plays two animations, one after the other.
void MagicDrawImpact(void) {
    SpriteAnim* anims[2] = {&g_MagicImpactOpen, &g_MagicImpactFade};
    MagicStoneEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2400, 0);
    g_MagicImpact.frames = anims[effect->type];
    g_MagicImpact.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicImpact, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= anims[effect->type]->frameCount) {
            if (effect->type == 0) {
                effect->type = 1;
                effect->frame = 0;
            } else {
                effect->startFrame = EFFECT_DONE;
            }
        }
    }
}
