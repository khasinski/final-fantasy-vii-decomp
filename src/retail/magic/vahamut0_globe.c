//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

extern ModelRenderDesc g_MagicGlobeDesc;
extern MATRIX g_MagicGlobeMat;

// The globe behind the scene grows out of nothing.
void MagicDrawGlobe(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 45) {
        s32 s = ((MagicEaseCamera((frame << 12) / 45, -752) * 992) >> 12) + 16;
        g_MagicGlobeMat.m[2][2] = s;
        g_MagicGlobeMat.m[1][1] = s;
        g_MagicGlobeMat.m[0][0] = s;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }

    SetRotMatrix(&g_MagicGlobeMat);
    SetTransMatrix(&g_MagicGlobeMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGlobeDesc, &g_cDb->ot[4094], 0, g_BattlePrim);

    if (!g_BattlePaused) {
        effect->frame++;
    }
}
