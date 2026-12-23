//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicDrawWhirl(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 t;
    s32 scale;

    if (frame < 10) {
        t = (frame << 12) / 10;
        g_MagicWhirlModel.color = 0x1000 - t;
    } else {
        frame -= 10;
        if (frame < 20) {
            g_MagicWhirlModel.color = 0;
        } else {
            frame -= 20;
            if (frame < 10) {
                t = (frame << 12) / 10;
                g_MagicWhirlModel.color = t;
            } else {
                slot->state = -1;
                return;
            }
        }
    }

    frame = slot->frame;
    if (frame < 10) {
        t = (frame << 12) / 10;
        scale = (t * 0x1200) >> 12;
    } else {
        frame -= 10;
        if (frame < 30) {
            scale = 0x1200;
        } else {
            frame -= 30;
            if (frame < 0) {
                // A phase of no frames: the original has the division by zero.
                t = (frame << 12) / 0;
                scale = 0x1200 + ((t * -0x1200) >> 12);
            }
        }
    }

    RotMatrixYXZ(&slot->rot, &g_MagicWhirlWork->mat);
    g_MagicWhirlWork->mat.t[0] = slot->pos.vx;
    g_MagicWhirlWork->mat.t[1] = slot->pos.vy;
    g_MagicWhirlWork->mat.t[2] = slot->pos.vz;
    g_MagicWhirlWork->scale.vx = g_MagicWhirlWork->scale.vy = g_MagicWhirlWork->scale.vz = scale;
    ScaleMatrix(&g_MagicWhirlWork->mat, &g_MagicWhirlWork->scale);
    CompMatrix(&g_MagicView, &g_MagicWhirlWork->mat, &g_MagicWhirlWork->mat);
    SetRotMatrix(&g_MagicWhirlWork->mat);
    SetTransMatrix(&g_MagicWhirlWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicWhirlModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->rot.vy += 0x50;
        slot->frame++;
    }
}
