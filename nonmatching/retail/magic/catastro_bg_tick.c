//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct CatastroBgSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} CatastroBgSlot;

extern CatastroBgSlot g_BattleEffectSlots[];
extern SVECTOR g_CatastroScroll;
extern s16 g_CatastroBgX;

extern void MagicCatastroInitBg(SVECTOR* pos, RECT* rect);
extern void MagicCatastroDrawBg(SVECTOR* pos);

void MagicCatastroBgTick(void) {
    RECT rect = { 896, 0, 128, 256 };
    CatastroBgSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (slot->frame == 0) {
        g_CatastroScroll.vz = g_CatastroBgX;
        MagicCatastroInitBg(&g_CatastroScroll, &rect);
        g_CatastroScroll.vy = 0;
    }

    MagicCatastroDrawBg(&g_CatastroScroll);

    if (g_BattlePaused == 0) {
        slot->frame++;
        if (slot->frame >= 138) {
            slot->state = -1;
        }
    }
}
