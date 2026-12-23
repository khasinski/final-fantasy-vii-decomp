//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0RingEffect;

extern Vahamut0RingEffect g_BattleEffectSlots[];

// A ring in front of the mouth that shrinks to nothing.
void MagicUpdateRing(void) {
    Vahamut0RingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;

    if (frame < 5) {
        frame = (frame << 12) / 5;
        g_MagicRingModel.color = 0x1000 - frame;
    } else {
        frame -= 5;
        if (frame < 5) {
            g_MagicRingModel.color = 0;
        } else {
            slot->state = -1;
            return;
        }
    }

    g_MagicRingMat.m[0][0] = g_MagicRingMat.m[1][1] = g_MagicRingMat.m[2][2] =
        (-(MagicEaseZero((slot->frame << 12) / 10, -0x2FF) << 12) >> 12) + 0x1000;
    CompMatrix(&VAHAMUT0_MOUTH_MATRIX, &g_MagicRingMat, g_MagicRingWork);
    SetRotMatrix(g_MagicRingWork);
    SetTransMatrix(g_MagicRingWork);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

// Starts rings faster and faster, up to one in two frames. The count is in 1/256 rings.
void MagicSpawnVahamutRings(void) {
    Vahamut0RingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 t;

    if (!g_BattlePaused) {
        t = (slot->frame << 12) / 65;
        g_MagicRingAccum += 4 + ((t * 124) >> 12);
        while (g_MagicRingAccum >= 0x100) {
            BattleEffectRegister(MagicUpdateRing);
            g_MagicRingAccum -= 0x100;
        }
        slot->frame++;
        if (slot->frame >= 65) {
            slot->state = -1;
        }
    }
}
