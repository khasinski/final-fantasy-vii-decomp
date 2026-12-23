//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0FaceEffect;

extern Vahamut0FaceEffect g_BattleEffectSlots[];

// The face of Bahamut from near: two models that come up, open and grow.
void MagicDrawFace(void) {
    Vahamut0FaceEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    u_long* file;
    s32 frame;
    s32 t;
    s32 x;
    s32 y;
    s32 weight;
    s32 scale;

    if (slot->frame == 0) {
        g_MagicFaceModelA.model = (s32*)FILE_PART(g_MagicFaceFile, 2);
        file = g_MagicFaceFile;
        g_MagicFaceModelB.model = (s32*)(file + file[3]);
        g_MagicFaceDeltasA = (u8*)(file + file[5]);
        g_MagicFaceDeltasB = (u8*)(file + file[6]);
    }

    frame = slot->frame;
    if (frame < 40) {
        t = (frame << 12) / 40;
        weight = 0;
        x = ((t * 40) >> 12) - 40;
        y = (-(t * 40) >> 12) - 256;
        g_MagicFaceMatA.t[0] = x;
        g_MagicFaceMatA.t[1] = y;
        g_MagicFaceMatA.t[2] = 0x1000;
        g_MagicFaceMatB.t[0] = x;
        g_MagicFaceMatB.t[1] = y;
        g_MagicFaceMatB.t[2] = 0x1000;
        scale = 0x1000;
    } else {
        frame -= 40;
        if (frame < 15) {
            if (frame == 0) {
                g_MagicFaceMatA.t[1] = g_MagicFaceMatB.t[1] = -296;
                g_MagicFaceMatA.t[0] = g_MagicFaceMatB.t[0] = 0;
                g_MagicFaceMatA.t[2] = g_MagicFaceMatB.t[2] = 0x1000;
            }
            t = (frame << 12) / 15;
            scale = ((t * 0x600) >> 12) + 0x1000;
            weight = MagicEaseZero(t, -0x2F0);
            g_MagicFaceRotA.vx = ((weight * 0x800) >> 12) + 0x400;
            weight = MagicEaseZero(t, -0x2F0);
            g_MagicFaceRotB.vx = ((weight * 0x600) >> 12) + 0x400;
            weight = MagicEaseZero(t, 0x3FF);
        } else {
            slot->state = -1;
            return;
        }
    }

    g_MagicFaceScale->vx = g_MagicFaceScale->vy = g_MagicFaceScale->vz = scale;
    RotMatrixYXZ(&g_MagicFaceRotA, &g_MagicFaceMatA);
    ScaleMatrix(&g_MagicFaceMatA, g_MagicFaceScale);
    SetRotMatrix(&g_MagicFaceMatA);
    SetTransMatrix(&g_MagicFaceMatA);
    g_BattlePrim =
        MagicAddMorphedPrims(&g_MagicFaceModelA, &g_cDb->ot[0xFFF], 0, g_BattlePrim, g_MagicFaceDeltasA, weight);
    g_MagicFaceScale->vx = g_MagicFaceScale->vy = g_MagicFaceScale->vz = scale;
    RotMatrixYXZ(&g_MagicFaceRotB, &g_MagicFaceMatB);
    ScaleMatrix(&g_MagicFaceMatB, g_MagicFaceScale);
    SetRotMatrix(&g_MagicFaceMatB);
    SetTransMatrix(&g_MagicFaceMatB);
    g_BattlePrim =
        MagicAddMorphedPrims(&g_MagicFaceModelB, &g_cDb->ot[0xFFF], 0, g_BattlePrim, g_MagicFaceDeltasB, weight);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
