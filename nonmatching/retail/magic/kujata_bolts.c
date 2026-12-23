//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} KujataBoltEffect;

extern KujataBoltEffect g_BattleEffectSlots[];

void MagicDrawKujataBolt(void) {
    KujataBoltEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    g_MagicBoltWork->scale.vy = g_MagicBoltWork->scale.vz = 0x2000;
    frame = slot->frame;
    if (frame < 3) {
        g_MagicBoltWork->scale.vx = (((frame << 12) / 3) * 0x2000) >> 12;
        g_MagicBoltModel.color = 0;
    } else {
        frame -= 3;
        if (frame < 5) {
            g_MagicBoltWork->scale.vx = 0x2000;
            g_MagicBoltModel.color = (frame << 12) / 5;
        } else {
            slot->state = -1;
            return;
        }
    }

    RotMatrixYXZ(&slot->rot, &g_MagicBoltWork->mat);
    g_MagicBoltWork->mat.t[1] = 0;
    g_MagicBoltWork->mat.t[0] = (slot->pos.vx * g_MagicBoltSpread) >> 12;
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
    KujataBoltEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataBoltEffect* child;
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
