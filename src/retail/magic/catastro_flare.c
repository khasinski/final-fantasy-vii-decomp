//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

extern ModelRenderDesc g_MagicFlare;

void MagicDrawFlare(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s16 scale;

    frame = effect->frame;
    if (frame < 3) {
        g_MagicFlare.color = 0;
        scale = frame * 0x2000 / 3;
    } else if ((frame -= 3) < 5) {
        g_MagicFlare.color = frame * 0x1000 / 5;
        scale = 0x2000;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, scale, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicFlare, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
