//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[6];
    s16 scale;
    s16 pad1A[3];
} Vahamut2RimEffect;

extern Vahamut2RimEffect g_BattleEffectSlots[];

void MagicDrawFlareSmoke(void);
void MagicRandRimPoint(SVECTOR* out);

void MagicSpawnFlareSmoke(void) {
    Vahamut2RimEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut2RimEffect* child;
    s32 frame;
    s32 rate;

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 20) {
            rate = ((((frame << 12) / 20) * 0x80) >> 12) + 0x80;
        } else {
            frame -= 20;
            if (frame < 25) {
                rate = 0x100;
            } else {
                slot->startFrame = -1;
                return;
            }
        }
        rate += (rate * slot->frame) & 0xFF;
        while (rate >= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSmoke)];
            child->startFrame = slot->frame;
            MagicRandRimPoint(&child->pos);
            child->scale = rand() % 0x1000 + 0x3000;
            rate -= 0x100;
        }
        slot->frame++;
    }
}
