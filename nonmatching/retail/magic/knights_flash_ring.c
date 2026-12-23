//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KnightsRingSlot {
    s16 state;
    s16 frame;
    s16 pad4[4];
    SVECTOR rot;
    s16 pad14[6];
} KnightsRingSlot;

typedef struct KnightsRingWork {
    VECTOR scale;
    MATRIX mat;
} KnightsRingWork;

extern KnightsRingSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern SVECTOR g_MagicKnightsFlashPos;
extern ModelRenderDesc g_MagicKnightsFlashDesc;
extern ModelRenderDesc g_MagicKnightsRingDesc;
extern KnightsRingWork* g_MagicKnightsRingWork;
extern MATRIX g_MagicKnightsCameraMat;

extern s32 MagicEase(s32 t, s32 mode);
extern void MagicKnightsSetBillboard(SVECTOR* pos, s32 scale, s32 zOff);

void MagicKnightsFlashTick(void) {
    KnightsRingSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 scale;

    if (frame < 10) {
        scale = 0x3000 + (((0x100 - 0x3000) * MagicEase((frame << 12) / 10, 0x1FF)) >> 12);
    } else {
        frame -= 10;
        if (frame < 10) {
            scale = 0x100 + ((-0x100 * MagicEase((frame << 12) / 10, 0)) >> 12);
        } else {
            slot->state = -1;
            return;
        }
    }

    MagicKnightsSetBillboard(&g_MagicKnightsFlashPos, (s16)scale, -1000);
    g_BattlePrim = BattleModelAddPrims(&g_MagicKnightsFlashDesc, g_cDb->ot, 12, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}

void MagicKnightsRingTick(void) {
    KnightsRingSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 s;

    if (frame >= 10) {
        frame -= 10;
        if (frame < 10) {
            if (frame == 0) {
                g_MagicKnightsRingDesc.flags |= 8;
            }
            g_MagicKnightsRingDesc.color = (frame << 12) / 10;
        } else {
            slot->state = -1;
            return;
        }
    }

    s = (MagicEase((slot->frame << 12) / 20, 0x2F0) * 0x1400) >> 12;
    g_MagicKnightsRingWork->scale.vz = s;
    g_MagicKnightsRingWork->scale.vy = s;
    g_MagicKnightsRingWork->scale.vx = s;
    RotMatrixYXZ(&slot->rot, &g_MagicKnightsRingWork->mat);

    g_MagicKnightsRingWork->mat.t[2] = 0;
    g_MagicKnightsRingWork->mat.t[1] = 0;
    g_MagicKnightsRingWork->mat.t[0] = 0;
    ScaleMatrix(&g_MagicKnightsRingWork->mat, &g_MagicKnightsRingWork->scale);

    CompMatrix(&g_MagicKnightsCameraMat, &g_MagicKnightsRingWork->mat, &g_MagicKnightsRingWork->mat);
    SetRotMatrix(&g_MagicKnightsRingWork->mat);
    SetTransMatrix(&g_MagicKnightsRingWork->mat);
    SetFarColor(0, 0, 0);

    g_BattlePrim = BattleModelAddPrims(&g_MagicKnightsRingDesc, g_cDb->ot, 12, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->rot.vx += 0;
        slot->rot.vy += 0;
        slot->rot.vz += 0;
        slot->frame++;
    }
}
