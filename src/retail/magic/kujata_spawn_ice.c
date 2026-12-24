//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicUpdateIceShard(void) {
    KujataEffect* slot = CURRENT_EFFECT;
    s32 frame;
    s32 t;

    g_MagicIceShardWork->scale.vy = g_MagicIceShardWork->scale.vz = 0x4000;
    frame = slot->frame;
    if (frame < 3) {
        t = (frame << 12) / 3;
        g_MagicIceShardWork->scale.vx = (t * 0x4000) >> 12;
        g_MagicIceShardModel.color = 0;
    } else {
        frame -= 3;
        if (frame < 3) {
            g_MagicIceShardWork->scale.vx = 0x4000;
            t = (frame << 12) / 3;
            g_MagicIceShardModel.color = t;
        } else {
            slot->state = EFFECT_DONE;
            return;
        }
    }

    RotMatrixYXZ(&slot->rot, &g_MagicIceShardWork->matrix);
    g_MagicIceShardWork->matrix.t[0] = slot->pos.vx;
    g_MagicIceShardWork->matrix.t[1] = slot->pos.vy;
    g_MagicIceShardWork->matrix.t[2] = slot->pos.vz;
    ScaleMatrix(&g_MagicIceShardWork->matrix, &g_MagicIceShardWork->scale);
    CompMatrix(&g_MagicView, &g_MagicIceShardWork->matrix, &g_MagicIceShardWork->matrix);
    SetRotMatrix(&g_MagicIceShardWork->matrix);
    SetTransMatrix(&g_MagicIceShardWork->matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicIceShardModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void MagicSpawnIceShards(void) {
    KujataEffect* slot = CURRENT_EFFECT;
    KujataEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateIceShard)];
            child->pos.vx = 0;
            child->pos.vy = -1000;
            child->pos.vz = 0;
            child->rot.vx = rand() % 1024 + 256;
            child->rot.vy = rand() & 0xFFF;
            child->rot.vz = 0;
        }
        slot->frame++;
        if (slot->frame >= 5) {
            slot->state = EFFECT_DONE;
        }
    }
}
