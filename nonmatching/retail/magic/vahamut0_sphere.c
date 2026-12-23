//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Vahamut0SphereSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} Vahamut0SphereSlot;

typedef struct Vahamut0SphereWork {
    VECTOR scale;
    MATRIX mat;
} Vahamut0SphereWork;

extern Vahamut0SphereSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicVahamut0SphereDesc;
extern SVECTOR g_MagicVahamut0SphereRot;
extern Vahamut0SphereWork* g_MagicVahamut0SphereWork;
extern MATRIX g_MagicVahamut0CameraMat;

void MagicVahamut0SphereTick(void) {
    Vahamut0SphereSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 s;

    if (frame < 5) {
        g_MagicVahamut0SphereDesc.color = 0;
    } else {
        frame -= 5;
        if (frame < 25) {
            g_MagicVahamut0SphereDesc.color = (frame << 12) / 25;
        } else {
            slot->state = -1;
            return;
        }
    }

    s = (((slot->frame << 12) / 30) * 0x1800) >> 12;
    g_MagicVahamut0SphereWork->scale.vz = s;
    g_MagicVahamut0SphereWork->scale.vy = s;
    g_MagicVahamut0SphereWork->scale.vx = s;
    RotMatrixYXZ(&g_MagicVahamut0SphereRot, &g_MagicVahamut0SphereWork->mat);

    g_MagicVahamut0SphereWork->mat.t[0] = 0;
    g_MagicVahamut0SphereWork->mat.t[1] = -3536;
    g_MagicVahamut0SphereWork->mat.t[2] = -3536;
    ScaleMatrix(&g_MagicVahamut0SphereWork->mat, &g_MagicVahamut0SphereWork->scale);

    CompMatrix(&g_MagicVahamut0CameraMat, &g_MagicVahamut0SphereWork->mat, &g_MagicVahamut0SphereWork->mat);
    SetRotMatrix(&g_MagicVahamut0SphereWork->mat);
    SetTransMatrix(&g_MagicVahamut0SphereWork->mat);
    SetFarColor(0, 0, 0);

    g_BattlePrim = BattleModelAddPrims(&g_MagicVahamut0SphereDesc, &g_cDb->ot[4089], 0, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
