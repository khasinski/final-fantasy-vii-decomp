//! PSYQ=3.3 CC1=2.6.3
#include "debucho.h"

// The statement macro ends a scheduling region: written out, the arguments of CompMatrix are loaded too early.
#define INTERPOLATE(value, frame, frames, from, change)                                                                \
    do {                                                                                                               \
        value = ((frame) << 12) / (frames);                                                                            \
        value = ((value * (change)) >> 12) + (from);                                                                   \
    } while (0)

extern ModelRenderDesc g_MagicRing;
extern MATRIX g_MagicRingMatrix;
extern MATRIX* g_MagicRingView;

// The shock wave of the landing: it widens for 15 frames and fades over the last five.
void MagicDrawRing(void) {
    MagicDebuchoEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s16 scale;

    frame = effect->frame;
    if (frame < 10) {
        g_MagicRing.color = 0;
    } else {
        frame -= 10;
        if (frame >= 5) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicRing.color = (frame << 12) / 5;
    }
    INTERPOLATE(frame, effect->frame, 15, 0x1000, 0x5000);
    scale = frame;
    g_MagicRingMatrix.m[0][0] = g_MagicRingMatrix.m[1][1] = g_MagicRingMatrix.m[2][2] = scale;
    CompMatrix(&g_MagicView, &g_MagicRingMatrix, g_MagicRingView);
    SetRotMatrix(g_MagicRingView);
    SetTransMatrix(g_MagicRingView);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRing, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
