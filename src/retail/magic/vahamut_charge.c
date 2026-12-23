//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicSkyEffect;

extern MagicSkyEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicMouth;
extern ModelRenderDesc g_MagicCharge;

void MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

// Gathers for 30 frames and bursts in the last five.
void MagicDrawCharge(void) {
    MagicSkyEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 25) {
        g_MagicCharge.color = 0;
        scale = frame * 0x180 / 25;
    } else if ((frame -= 25) < 5) {
        g_MagicCharge.color = 0;
        scale = 0x180;
    } else if ((frame -= 5) < 5) {
        scale = frame * 0xE80 / 5 + 0x180;
        g_MagicCharge.color = (frame << 12) / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    MagicSetSpriteMatrix(&g_MagicMouth, (s16)scale, 0);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCharge, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
