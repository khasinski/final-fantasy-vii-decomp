//! PSYQ=3.3 CC1=2.6.3 COMM=true
// Tables whose length is not a multiple of four. Every release has other garbage behind them, left by
// the assembler, which the tables of the demos include.
#include "battle/battle_private.h"

u8 g_BattleVsyncMode = 2;

// how the reels of Cait Sith's Slots have to stop
u8 g_BattleCaitSithSlotCombos[][3] = {
    {1, 1, 1}, {0}, {0, 0, 1}, {2, 2, 2}, {3, 3, 3}, {4, 4, 4}, {5, 5, 5},
};
u8 g_BattleMultiTargetAnims[][2] = {
    {20, 21}, {34, 35}, {36, 37}, {38, 39}, {40, 41}, {42, 43}, {44, 45},
};
s16 g_BattleSparkPalettes[] = {128, 448, 576, 832, 896};
u8 g_BattleIdleTargetScript[] = {255};
