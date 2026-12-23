//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataPillarSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} KujataPillarSlot;

typedef struct KujataPillarWork {
    VECTOR scale;
    MATRIX mat;
} KujataPillarWork;

extern KujataPillarSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicKujataPillarDesc;
extern KujataPillarWork* g_MagicKujataPillarWork;
extern MATRIX g_MagicKujataCameraMat;
extern s32 g_MagicKujataScale;

void MagicKujataPillarTick(void) {
    KujataPillarSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;

    g_MagicKujataPillarWork->scale.vz = 0x2000;
    g_MagicKujataPillarWork->scale.vy = 0x2000;

    if (frame < 3) {
        g_MagicKujataPillarWork->scale.vx = (((frame << 12) / 3) * 0x2000) >> 12;
        g_MagicKujataPillarDesc.color = 0;
    } else {
        frame -= 3;
        if (frame < 5) {
            g_MagicKujataPillarWork->scale.vx = 0x2000;
            g_MagicKujataPillarDesc.color = (frame << 12) / 5;
        } else {
            slot->state = -1;
            return;
        }
    }

    RotMatrixYXZ(&slot->rot, &g_MagicKujataPillarWork->mat);
    g_MagicKujataPillarWork->mat.t[1] = 0;
    g_MagicKujataPillarWork->mat.t[0] = (slot->pos.vx * g_MagicKujataScale) >> 12;
    g_MagicKujataPillarWork->mat.t[2] = ((slot->pos.vz * g_MagicKujataScale) >> 12) - 5000;
    CompMatrix(&g_MagicKujataCameraMat, &g_MagicKujataPillarWork->mat, &g_MagicKujataPillarWork->mat);
    ScaleMatrix(&g_MagicKujataPillarWork->mat, &g_MagicKujataPillarWork->scale);

    SetRotMatrix(&g_MagicKujataPillarWork->mat);
    SetTransMatrix(&g_MagicKujataPillarWork->mat);
    SetFarColor(0, 0, 0);

    g_BattlePrim = BattleModelAddPrims(&g_MagicKujataPillarDesc, g_cDb->ot, 12, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
