//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

extern SVECTOR g_MagicWavePos;
extern s32 g_MagicWaveZ;

void MagicInitWave(SVECTOR* pos, RECT* screen);
void MagicDrawWave(SVECTOR* pos);

// Not matching: 4 bytes short, the two uses of g_MagicWavePos share a register here.
// The piece of ground that the beam can push down. It shows the finished picture, taken from the video memory.
void MagicUpdateRipple(void) {
    RECT screen = {0x380, 0, 0x80, 0x100};
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    SVECTOR unused;

    if (effect->frame == 0) {
        g_MagicWavePos.vz = g_MagicWaveZ;
        MagicInitWave(&g_MagicWavePos, &screen);
    }
    g_MagicWavePos.vy = 0;
    MagicDrawWave(&g_MagicWavePos);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 138) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
