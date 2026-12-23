//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0GlowEffect;

extern Vahamut0GlowEffect g_BattleEffectSlots[];

#define GLOW_DEPTH_BIAS 0

// The ball of light in the mouth: grows slowly, swells before the shot and collapses.
void MagicDrawMouthGlow(void) {
    Vahamut0GlowEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    VECTOR dir;
    s32 flag;
    s32 frame = slot->frame;
    s32 scale;
    s32 back;

    if (frame < 75) {
        scale = (MagicEaseZero((frame << 12) / 75, 0) * 0x400) >> 12;

    } else {
        frame -= 75;
        if (frame < 8) {
            back = MagicEaseZero((frame << 12) / 8, 0x4FF);
            scale = ((back * 0x1C00) >> 12) + 0x400;

        } else {
            frame -= 8;
            if (frame < 2) {
                back = MagicEaseZero((frame << 12) / 2, 0x1FF);
                scale = (-(back * 0x1A00) >> 12) + 0x2000;

            } else {
                frame -= 2;
                if (frame < 5) {
                    scale = 0x600;
                } else {
                    slot->state = -1;
                    return;
                }
            }
        }
    }

    g_MagicGlowMat.m[0][0] = g_MagicGlowMat.m[1][1] = g_MagicGlowMat.m[2][2] = scale;
    SetRotMatrix(&VAHAMUT0_MOUTH_MATRIX);
    SetTransMatrix(&VAHAMUT0_MOUTH_MATRIX);
    RotTrans(&g_MagicGlowPos, (VECTOR*)g_MagicGlowMat.t, &flag);
    VectorNormal((VECTOR*)g_MagicGlowMat.t, &dir);
    g_MagicGlowMat.t[0] += (GLOW_DEPTH_BIAS * dir.vx) >> 12;
    g_MagicGlowMat.t[1] += (GLOW_DEPTH_BIAS * dir.vy) >> 12;
    g_MagicGlowMat.t[2] += (GLOW_DEPTH_BIAS * dir.vz) >> 12;
    SetRotMatrix(&g_MagicGlowMat);
    SetTransMatrix(&g_MagicGlowMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGlowModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
