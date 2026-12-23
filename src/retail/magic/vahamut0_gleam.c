//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0GleamEffect;

extern Vahamut0GleamEffect g_BattleEffectSlots[];

// A turning gleam behind the face that flashes up after ten frames.
void MagicDrawGleam(void) {
    Vahamut0GleamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    if (slot->frame == 0) {
        g_MagicGleamModel.model = (s32*)FILE_PART(g_MagicFaceFile, 4);
    }

    frame = slot->frame;
    if (frame < 10) {
        if (!g_BattlePaused) {
            slot->frame++;
        }
        return;
    }
    frame -= 10;
    if (frame < 5) {
        frame = (frame << 12) / 5;
        g_MagicGleamWork->scale.vx = g_MagicGleamWork->scale.vy = g_MagicGleamWork->scale.vz =
            (frame * 0x400) >> 12;
    } else {
        frame -= 5;
        if (frame < 5) {
            frame = (frame << 12) / 5;
            g_MagicGleamWork->scale.vx = g_MagicGleamWork->scale.vy = g_MagicGleamWork->scale.vz =
                ((0x1000 - frame) * 0x400) >> 12;
        } else {
            slot->state = -1;
            return;
        }
    }

    frame = (slot->frame << 12) / 10;
    g_MagicGleamWork->angles.vx = 0;
    g_MagicGleamWork->angles.vy = 0;
    g_MagicGleamWork->angles.vz = (frame * 0x600) >> 12;
    RotMatrixYXZ(&g_MagicGleamWork->angles, &g_MagicGleamWork->mat);
    g_MagicGleamWork->mat.t[0] = 0;
    g_MagicGleamWork->mat.t[1] = -296;
    g_MagicGleamWork->mat.t[2] = 0x1000;
    ScaleMatrix(&g_MagicGleamWork->mat, &g_MagicGleamWork->scale);
    SetRotMatrix(&g_MagicGleamWork->mat);
    SetTransMatrix(&g_MagicGleamWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGleamModel, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
