//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

extern SpriteAnim g_MagicBurstFrames;
extern SpriteRenderDesc g_MagicBurst;
extern CVECTOR g_MagicBurstColor;
extern CVECTOR g_MagicBurstFarColors[3];

void DpqColor(CVECTOR* in, s32 p, CVECTOR* out);

// Rises and takes on one of three colours. startFrame holds which one.
void MagicDrawBurst(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    u16 frame = effect->frame;
    s32 fade = (frame << 12) / (u8)g_MagicBurstFrames.frameCount;

    g_MagicBurst.frameIndex = frame;
    SetFarColor(g_MagicBurstFarColors[effect->startFrame].r, g_MagicBurstFarColors[effect->startFrame].g,
                g_MagicBurstFarColors[effect->startFrame].b);
    DpqColor(&g_MagicBurstColor, fade, (CVECTOR*)&g_MagicBurst.color);
    g_MagicBurst.color.cd = 0x2E;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -500);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicBurstFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        } else {
            effect->pos.vy -= 20;
        }
    }
}
