//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Vahamut0GlobeSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} Vahamut0GlobeSlot;

extern Vahamut0GlobeSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicVahamut0GlobeDesc;
extern MATRIX g_MagicVahamut0GlobeMat;

extern s32 MagicEase(s32 t, s32 mode);

void MagicVahamut0GlobeTick(void) {
    Vahamut0GlobeSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;

    if (frame < 45) {
        s32 s = ((MagicEase((frame << 12) / 45, -752) * 992) >> 12) + 16;
        g_MagicVahamut0GlobeMat.m[2][2] = s;
        g_MagicVahamut0GlobeMat.m[1][1] = s;
        g_MagicVahamut0GlobeMat.m[0][0] = s;
    } else {
        slot->state = -1;
        return;
    }

    SetRotMatrix(&g_MagicVahamut0GlobeMat);
    SetTransMatrix(&g_MagicVahamut0GlobeMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicVahamut0GlobeDesc, &g_cDb->ot[4094], 0, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
