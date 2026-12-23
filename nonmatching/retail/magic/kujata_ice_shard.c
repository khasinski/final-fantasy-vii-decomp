//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} KujataIceShardEffect;

extern KujataIceShardEffect g_BattleEffectSlots[];

void MagicDrawIceShard(void) {
    KujataIceShardEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    g_MagicIceShardWork->scale.vy = g_MagicIceShardWork->scale.vz = 0x4000;
    frame = slot->frame;
    if (frame < 3) {
        g_MagicIceShardWork->scale.vx = (((frame << 12) / 3) * 0x4000) >> 12;
        g_MagicIceShardModel.color = 0;
    } else {
        frame -= 3;
        if (frame < 3) {
            g_MagicIceShardWork->scale.vx = 0x4000;
            g_MagicIceShardModel.color = (frame << 12) / 3;
        } else {
            slot->state = -1;
            return;
        }
    }

    RotMatrixYXZ(&slot->rot, &g_MagicIceShardWork->mat);
    g_MagicIceShardWork->mat.t[0] = slot->pos.vx;
    g_MagicIceShardWork->mat.t[1] = slot->pos.vy;
    g_MagicIceShardWork->mat.t[2] = slot->pos.vz;
    ScaleMatrix(&g_MagicIceShardWork->mat, &g_MagicIceShardWork->scale);
    CompMatrix(&g_MagicView, &g_MagicIceShardWork->mat, &g_MagicIceShardWork->mat);
    SetRotMatrix(&g_MagicIceShardWork->mat);
    SetTransMatrix(&g_MagicIceShardWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicIceShardModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
