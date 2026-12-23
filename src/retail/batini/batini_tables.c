//! PSYQ=3.3 CC1=2.7.2
// Two tables of batini.c without the garbage that the assembler left behind them, see battle_tables.c.
#include "battle/battle.h"

const u8 battle_intro_messages[] = {
    0xFF, BATTLE_TEXT_PREEMPTIVE_ATTACK, BATTLE_TEXT_BACK_ATTACK, BATTLE_TEXT_SIDE_ATTACK, BATTLE_TEXT_PINCER_ATTACK,
    0xFF,
}; // by battle type, 0xFF = none
const s8 g_BattleTypeMap[] = {0, 1, 2, 3, 4, 3, 3, 3, 5};
