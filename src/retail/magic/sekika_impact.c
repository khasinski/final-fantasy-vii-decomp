//! PSYQ=3.3 CC1=2.6.3
#include "sekika.h"

// The animation is set while the effect runs; on the disc the pointer is empty.
extern SpriteRenderDesc g_MagicBeamImpact;
extern SpriteAnim g_MagicBeamImpactOpen;
extern SpriteAnim g_MagicBeamImpactFade;

// The spark at the end of a beam plays two animations, one after the other.
void MagicDrawImpact(void) {
    SpriteAnim* anims[2] = {&g_MagicBeamImpactOpen, &g_MagicBeamImpactFade};
    MagicStoneEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2400, 0);
    g_MagicBeamImpact.frames = anims[effect->type];
    g_MagicBeamImpact.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBeamImpact, g_cDb->ot, 12, g_MagicPrimBuffer);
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
