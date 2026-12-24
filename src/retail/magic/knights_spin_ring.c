//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern ModelRenderDesc g_MagicSpinRing;
extern KnightRingWork* g_MagicSpinRingWork;

// A ring that grows, turns and fades out.
void MagicDrawSpinRing(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 10) {
        g_MagicSpinRing.flags = MODEL_DEPTH_CUE;
        g_MagicSpinRing.color = 0;
    } else if ((frame -= 10) < 10) {
        g_MagicSpinRing.flags |= MODEL_SEMI_TRANS;
        g_MagicSpinRing.color = (frame << 12) / 10;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicSpinRingWork->scale.vx = g_MagicSpinRingWork->scale.vy = g_MagicSpinRingWork->scale.vz =
        LERP(0, 0x2000, MagicEaseCamera((effect->frame << 12) / 20, 0x3FF));
    RotMatrixYXZ(&effect->rot, &g_MagicSpinRingWork->mat);
    g_MagicSpinRingWork->rot.vx = 0;
    g_MagicSpinRingWork->rot.vy = effect->frame * 32;
    g_MagicSpinRingWork->rot.vz = 0;
    RotMatrixYXZ(&g_MagicSpinRingWork->rot, &g_MagicSpinRingWork->baseMat);
    MulMatrix0(&g_MagicSpinRingWork->mat, &g_MagicSpinRingWork->baseMat, &g_MagicSpinRingWork->baseMat);
    g_MagicSpinRingWork->baseMat.t[0] = effect->pos.vx;
    g_MagicSpinRingWork->baseMat.t[1] = effect->pos.vy;
    g_MagicSpinRingWork->baseMat.t[2] = effect->pos.vz;
    CompMatrix(&g_MagicView, &g_MagicSpinRingWork->baseMat, &g_MagicSpinRingWork->baseMat);
    ScaleMatrix(&g_MagicSpinRingWork->baseMat, &g_MagicSpinRingWork->scale);
    SetRotMatrix(&g_MagicSpinRingWork->baseMat);
    SetTransMatrix(&g_MagicSpinRingWork->baseMat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSpinRing, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
