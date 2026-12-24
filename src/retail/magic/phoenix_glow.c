//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

extern ModelRenderDesc g_MagicGlow;

// The glow grows a little while it comes up and fades away again.
void MagicDrawGlow(void) {
    MagicPhoenixEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 5) {
        g_MagicGlow.color = -(frame * 0x1000) / 5 + 0x1000;
    } else if ((frame -= 5) < 5) {
        g_MagicGlow.color = 0;
    } else if ((frame -= 5) < 5) {
        g_MagicGlow.color = frame * 0x1000 / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    MagicSetSpriteMatrix(&effect->pos, (s16)(effect->frame * 768 / 15 + 2048), -1000);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
