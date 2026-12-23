//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataSlashSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} KujataSlashSlot;

typedef struct KujataSlashWork {
    VECTOR scale;
    MATRIX mat;
} KujataSlashWork;

extern KujataSlashSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicKujataSlashDesc;
extern KujataSlashWork* g_MagicKujataSlashWork;
extern MATRIX g_MagicKujataCameraMat;

void MagicKujataSlashTick(void) {
    KujataSlashSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;

    g_MagicKujataSlashWork->scale.vz = g_MagicKujataSlashWork->scale.vy = 0x4000;

    if (frame < 3) {
        g_MagicKujataSlashWork->scale.vx = (((frame << 12) / 3) * 0x4000) >> 12;
        g_MagicKujataSlashDesc.color = 0;
    } else {
        frame -= 3;
        if (frame < 3) {
            g_MagicKujataSlashWork->scale.vx = 0x4000;
            g_MagicKujataSlashDesc.color = (frame << 12) / 3;
        } else {
            slot->state = -1;
            return;
        }
    }

    RotMatrixYXZ(&slot->rot, &g_MagicKujataSlashWork->mat);
    g_MagicKujataSlashWork->mat.t[0] = slot->pos.vx;
    g_MagicKujataSlashWork->mat.t[1] = slot->pos.vy;
    g_MagicKujataSlashWork->mat.t[2] = slot->pos.vz;
    ScaleMatrix(&g_MagicKujataSlashWork->mat, &g_MagicKujataSlashWork->scale);

    CompMatrix(&g_MagicKujataCameraMat, &g_MagicKujataSlashWork->mat, &g_MagicKujataSlashWork->mat);
    SetRotMatrix(&g_MagicKujataSlashWork->mat);
    SetTransMatrix(&g_MagicKujataSlashWork->mat);
    SetFarColor(0, 0, 0);

    g_BattlePrim = BattleModelAddPrims(&g_MagicKujataSlashDesc, g_cDb->ot, 12, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
