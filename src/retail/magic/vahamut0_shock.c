//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0ShockEffect;

extern Vahamut0ShockEffect g_BattleEffectSlots[];

// The shell of the explosion: grows for a second and fades from the sixth frame.
void MagicDrawShock(void) {
    Vahamut0ShockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 scale;

    if (frame < 5) {
        g_MagicShockModel.color = 0;
    } else {
        frame -= 5;
        if (frame < 25) {
            frame = (frame << 12) / 25;
            g_MagicShockModel.color = frame;
        } else {
            slot->state = -1;
            return;
        }
    }

    frame = (slot->frame << 12) / 30;
    scale = (frame * 0x1800) >> 12;
    g_MagicShockWork->scale.vx = g_MagicShockWork->scale.vy = g_MagicShockWork->scale.vz = scale;
    RotMatrixYXZ(&g_MagicShockRot, &g_MagicShockWork->mat);
    g_MagicShockWork->mat.t[0] = 0;
    g_MagicShockWork->mat.t[1] = -3536;
    g_MagicShockWork->mat.t[2] = -3536;
    ScaleMatrix(&g_MagicShockWork->mat, &g_MagicShockWork->scale);
    CompMatrix(&g_MagicView, &g_MagicShockWork->mat, &g_MagicShockWork->mat);
    SetRotMatrix(&g_MagicShockWork->mat);
    SetTransMatrix(&g_MagicShockWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShockModel, &g_cDb->ot[0xFF9], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

// The larger shell behind it, added to the picture instead of drawn over it.
void MagicDrawShockGlow(void) {
    Vahamut0ShockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 scale = (((slot->frame << 12) / 40) * 0x2000) >> 12;

    g_MagicShockGlowWork->scale.vx = g_MagicShockGlowWork->scale.vy = g_MagicShockGlowWork->scale.vz = scale;
    RotMatrixYXZ(&g_MagicShockGlowRot, &g_MagicShockGlowWork->mat);
    g_MagicShockGlowWork->mat.t[0] = 0;
    g_MagicShockGlowWork->mat.t[1] = -3536;
    g_MagicShockGlowWork->mat.t[2] = -3536;
    ScaleMatrix(&g_MagicShockGlowWork->mat, &g_MagicShockGlowWork->scale);
    CompMatrix(&g_MagicView, &g_MagicShockGlowWork->mat, &g_MagicShockGlowWork->mat);
    SetRotMatrix(&g_MagicShockGlowWork->mat);
    SetTransMatrix(&g_MagicShockGlowWork->mat);
    SetFarColor(0, 0, 0);
    BattleAddDrawModePrim(&g_cDb->ot[0xFFA], 0x20);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShockGlowModel, &g_cDb->ot[0xFFA], 0, g_BattlePrim);
    BattleAddDrawModePrim(&g_cDb->ot[0xFFA], 0x40);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 40) {
            slot->state = -1;
        }
    }
}
