//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[2];
    s16 scale;
    s16 growth;
    s16 height;
    s16 fall;
    s16 pad18;
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern s32 g_MagicPillarCount;
extern u8 g_MagicTim[];
extern MagicIceEffect* g_MagicPageTask;

void MagicSelectPage(void);
void MagicBeginAttack(void);

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTim, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
    g_MagicPillarCount = 0;
}
