//! PSYQ=3.3 CC1=2.7.2
// Two tables of batini.c without the garbage that the assembler left behind them, see battle_tables.c.
#include "battle/battle.h"

const u8 battle_intro_messages[] = {
    0xFF, BATTLE_TEXT_PREEMPTIVE_ATTACK, BATTLE_TEXT_BACK_ATTACK, BATTLE_TEXT_SIDE_ATTACK, BATTLE_TEXT_PINCER_ATTACK,
    0xFF,
}; // by g_BattleWork.encounterType, 0xFF = none

// g_BattleWork.encounterType for each type of the scene file. The rules of the battle go by it, and four types are the
// same side attack to them; the models, the camera and the menus go by the type of the file.
const u8 g_BattleTypeMap[NUM_SETUP] = {
    SETUP_DEFAULT,
    SETUP_PREEMPTIVE,
    SETUP_BACK_ATTACK,
    SETUP_SIDE_ATTACK,
    SETUP_PINCER,
    SETUP_SIDE_ATTACK, // SETUP_PINCER_2
    SETUP_SIDE_ATTACK, // SETUP_SIDE_ATTACK_2
    SETUP_SIDE_ATTACK, // SETUP_SIDE_ATTACK_3
    SETUP_PINCER_2,    // SETUP_FRONT_ROW_ONLY, which has the number of SETUP_PINCER_2 from here on
};
