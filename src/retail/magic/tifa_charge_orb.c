//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[4];
    s16 scale;
    s16 step;
    s16 angle;
    s16 pad12[7];
} TifaChargeOrbEffect;

extern TifaChargeOrbEffect g_BattleEffectSlots[];

// The ball of light around the charging fist: it swells, pulses and shrinks.
void MagicTifaChargeOrb(void) {
    TifaChargeOrbEffect* effect = CURRENT_EFFECT;
    s32 p;
    u32 base0;
    u32 out0;
    u32 base1;
    u32 out1;

    if (effect->frame < 12) {
        if (!g_BattlePaused) {
            effect->frame++;
        }
        return;
    }

    if (effect->frame < 84) {
        p = 0;
    } else {
        p = (effect->frame - 84) << 10;
    }

    base0 = 0x00108888;
    base1 = 0x00000404;
    SetFarColor(0, 0, 0);
    DpqColor((CVECTOR*)&base0, p, (CVECTOR*)&out0);
    DpqColor((CVECTOR*)&base1, p, (CVECTOR*)&out1);

    BattleSetBillboardMatrix(&g_MagicTifaChargePos, effect->scale, -(effect->scale >> 4));
    MagicDrawDiscFan(TIFA_CTX, 32, out0, out1);

    if (effect->frame >= 88) {
        effect->startFrame = EFFECT_DONE;
    }

    if (!g_BattlePaused) {
        if (effect->frame < 18) {
            effect->scale += effect->step;
        } else if (effect->frame < 68) {
            effect->scale += (rsin(effect->angle) * 240) >> 12;
            effect->angle += 380;
        } else {
            effect->scale -= effect->scale >> 3;
            if (effect->scale < 0) {
                effect->scale = 0;
            }
        }
        effect->frame++;
    }
}
