//! PSYQ=3.5
#include "antlion.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} AntlionPitEffect;

extern AntlionPitEffect g_BattleEffectSlots[];

void MagicUpdatePit(void) {
    AntlionPitEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 ease;

    if (frame == 0) {
        MagicInitPitAlloc();
        MagicInitPitMesh();
    } else {
        if (frame < 30) {
            g_MagicPitScale = (frame << 12) / 30;
            ease = MagicEaseZero(g_MagicPitScale, 0x3FF);
            MagicDeformPitMesh((ease * 1000) >> 12, ((-ease * 80) >> 12) + 0x80, 0x80);
        } else if (frame - 30 < 60) {
            g_MagicPitScale = 0x1000;
        } else if (frame - 90 < 30) {
            g_MagicPitScale = ((30 - (frame - 90)) << 12) / 30;
            ease = MagicEaseZero(g_MagicPitScale, 0);
            MagicDeformPitMesh((ease * 1000) >> 12, ((-ease * 80) >> 12) + 0x80, 0x80);
        } else {
            slot->state = -1;
            return;
        }
        if (g_BattlePaused) {
            return;
        }
    }
    slot->frame++;
}

void MagicDrawPitEffect(void) {
    AntlionPitEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (slot->frame < 120) {
        MagicDrawPit(&g_MagicView);
    } else {
        slot->state = -1;
        return;
    }

    if (!g_BattlePaused) {
        slot->frame++;
    }
}
