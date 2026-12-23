//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 x;
    s16 y;
    s16 pad08[6];
    s16 size;
    s16 pad16[5];
} KujataFlashEffect;

extern KujataFlashEffect g_BattleEffectSlots[];

void MagicDrawFlashStar(void);

void MagicSpawnFlashStars(void) {
    KujataFlashEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataFlashEffect* child;
    s32 frame;

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame >= 10) {
            frame -= 10;
            if (frame < 62) {
                if ((frame & 1) == 0) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlashStar)];
                    child->x = rand() % 400 - 200;
                    child->y = rand() % 400 - 200;
                    child->size = rand() % 96 + 32;
                }
            } else {
                slot->state = -1;
            }
        }
        slot->frame++;
    }
}
