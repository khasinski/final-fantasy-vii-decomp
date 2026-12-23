//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

extern KujataEffect g_BattleEffectSlots[];

void MagicDrawKujataBolt(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;
    s32 t;

    g_MagicBoltWork->scale.vy = g_MagicBoltWork->scale.vz = 0x2000;
    frame = slot->frame;
    if (frame < 3) {
        t = (frame << 12) / 3;
        g_MagicBoltWork->scale.vx = (t * 0x2000) >> 12;
        g_MagicBoltModel.color = 0;
    } else {
        frame -= 3;
        if (frame < 5) {
            g_MagicBoltWork->scale.vx = 0x2000;
            t = (frame << 12) / 5;
            g_MagicBoltModel.color = t;
        } else {
            slot->state = -1;
            return;
        }
    }

    RotMatrixYXZ(&slot->rot, &g_MagicBoltWork->mat);
    g_MagicBoltWork->mat.t[0] = (slot->pos.vx * g_MagicBoltSpread) >> 12;
    g_MagicBoltWork->mat.t[1] = 0;
    g_MagicBoltWork->mat.t[2] = ((slot->pos.vz * g_MagicBoltSpread) >> 12) - 5000;
    CompMatrix(&g_MagicView, &g_MagicBoltWork->mat, &g_MagicBoltWork->mat);
    ScaleMatrix(&g_MagicBoltWork->mat, &g_MagicBoltWork->scale);
    SetRotMatrix(&g_MagicBoltWork->mat);
    SetTransMatrix(&g_MagicBoltWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicBoltModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void MagicSpawnKujataBolts(void) {
    KujataEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataEffect* child;
    s32 i;
    s32 angle;

    if (!g_BattlePaused) {
        for (i = 0; i < 1; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawKujataBolt)];
            angle = rand() & 0xFFF;
            child->pos.vx = (rsin(angle) * 4380) >> 12;
            child->pos.vz = (rcos(angle) * 4380) >> 12;
            child->rot.vx = -0x100;
            child->rot.vy = angle;
            child->rot.vz = 0;
        }
        slot->frame++;
        if (slot->frame >= 20) {
            slot->state = -1;
        }
    }
}
