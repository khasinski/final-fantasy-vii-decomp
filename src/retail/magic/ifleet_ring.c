//! PSYQ=3.5
#include "ifleet.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 scale;
    s16 pad16[5];
} IfleetRingEffect;

extern IfleetRingEffect g_BattleEffectSlots[];

void MagicDrawIfleetRing(void) {
    IfleetRingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 angle;
    s32 s;

    if (frame < 10) {
        g_MagicRingModel.color = (-(frame << 12)) / 10 + 0x1000;
    } else {
        frame -= 10;
        if (frame < 10) {
            g_MagicRingModel.color = (frame << 12) / 10;
        } else {
            slot->state = -1;
            return;
        }
    }

    angle = (slot->frame << 12) / 20;
    s = (slot->scale * (((rsin(angle / 4) * 0x3000) >> 12) + 0x1000)) >> 12;
    g_MagicRingWork->scale.vx = g_MagicRingWork->scale.vz = s;
    g_MagicRingWork->scale.vy = slot->scale;
    RotMatrixYXZ(&slot->rot, &g_MagicRingWork->mat);
    g_MagicRingWork->mat.t[0] = slot->pos.vx;
    g_MagicRingWork->mat.t[1] = slot->pos.vy;
    g_MagicRingWork->mat.t[2] = slot->pos.vz;
    ScaleMatrix(&g_MagicRingWork->mat, &g_MagicRingWork->scale);
    CompMatrix(&g_MagicView, &g_MagicRingWork->mat, &g_MagicRingWork->mat);
    SetRotMatrix(&g_MagicRingWork->mat);
    SetTransMatrix(&g_MagicRingWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        slot->rot.vy += 0x80;
    }
}
