//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // of a flake: when it was made
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicFreezeEffect;

extern MagicFreezeEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicFlare;
extern MATRIX g_MagicFlareMatrix;

// A flash in front of the scene where the ice appears. It always faces the screen.
void MagicDrawFlare(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    DVECTOR screen;
    s32 depth;
    s32 flag;
    s32 x;
    s32 y;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 4) {
        g_MagicFlare.color = 0;
        scale = frame * 0x440 + 0x400;
    } else {
        frame -= 4;
        if (frame < 4) {
            g_MagicFlare.color = frame << 10;
            scale = 0x1500;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(&effect->pos, (s32*)&screen, &depth, &flag);
    ReadGeomOffset(&x, &y);
    g_MagicFlareMatrix.t[0] = (screen.vx - x) << 5;
    g_MagicFlareMatrix.t[1] = (screen.vy - y) << 5;
    g_MagicFlareMatrix.t[2] = ReadGeomScreen() << 5;
    g_MagicFlareMatrix.m[0][0] = g_MagicFlareMatrix.m[1][1] = g_MagicFlareMatrix.m[2][2] = scale;
    SetRotMatrix(&g_MagicFlareMatrix);
    SetTransMatrix(&g_MagicFlareMatrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlare, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
