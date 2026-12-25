//! PSYQ=3.3 CC1=2.6.3 COMM=true
// Tables whose length is not a multiple of four. Every release has other garbage behind them, left by
// the assembler, which the tables of the demos include.
#include "battle/battle_private.h"

u8 g_BattleVsyncMode = 2;

// See BattleResolveCaitSithSlotsResult. 1 is the Bar
u8 g_BattleCaitSithSlotCombos[][3] = {
    {1, 1, 1}, {0}, {0, 0, 1}, {2, 2, 2}, {3, 3, 3}, {4, 4, 4}, {5, 5, 5},
};
u8 g_BattleMultiTargetAnims[][2] = {
    {ANIM_ATTACK, ANIM_ATTACK + 1},         {ANIM_STEAL, ANIM_STEAL + 1}, {ANIM_MUG, ANIM_MUG + 1},
    {ANIM_SENSE, ANIM_SENSE + 1},           {ANIM_MORPH, ANIM_MORPH + 1}, {ANIM_DEATHBLOW, ANIM_DEATHBLOW + 1},
    {ANIM_MANIPULATE, ANIM_MANIPULATE + 1},
};
s16 g_BattleSparkPalettes[] = {2 * CLUT_ROW, 7 * CLUT_ROW, 9 * CLUT_ROW, 13 * CLUT_ROW, 14 * CLUT_ROW};
u8 g_BattleIdleTargetScript[] = {CAM_TARGET_END};
