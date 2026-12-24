//! PSYQ=3.3 CC1=2.7.2 COMM=true
// The windows of the battle menu in the translated releases: items and summons are lists of one column.
#include "battle/battle_private.h"

#define BATTLE_WINDOW_LOCALIZED

// Translated texts need wider columns.
#if defined(RETAIL_PAL_DE)
#define STATUS_NAME_SIZE 14
#define HANDICAP_NAME_SIZE 31
#elif defined(RETAIL_PAL_FR)
#define STATUS_NAME_SIZE 20
#define HANDICAP_NAME_SIZE 32
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define STATUS_NAME_SIZE 12
#define HANDICAP_NAME_SIZE 39
#elif defined(RETAIL_JP_INT)
#define STATUS_NAME_SIZE 12
#define HANDICAP_NAME_SIZE 17
#else
#define STATUS_NAME_SIZE 10
#define HANDICAP_NAME_SIZE 32
#endif

#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define COIN_LABEL_X 16
#else
#define COIN_LABEL_X 32
#endif

#if defined(RETAIL_PAL_DE)
#define ARENA_PROMPT_SIZE 35
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define ARENA_PROMPT_SIZE 36
#else
#define ARENA_PROMPT_SIZE 34
#endif

#if defined(RETAIL_PAL_DE)
#define HANDICAP_TEXT_SIZE 26
#elif defined(RETAIL_PAL_FR)
#define HANDICAP_TEXT_SIZE 36
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define HANDICAP_TEXT_SIZE 27
#else
#define HANDICAP_TEXT_SIZE 22
#endif

#ifdef RETAIL_PAL_DE
#define COIN_VALUE_X 92
#define COIN_BACKGROUND_WIDTH 178
#else
#define COIN_VALUE_X 82
#define COIN_BACKGROUND_WIDTH 158
#endif

// The columns of the window with the condition of the party
#ifdef RETAIL_JP_INT
#define TARGET_STATUS_X 91
#define TARGET_CONDITION_X 80
#define TARGET_CONDITION_TITLE_X 80
#else
#define TARGET_STATUS_X 123
#define TARGET_CONDITION_X 102
#define TARGET_CONDITION_TITLE_X 98
#endif

extern u8 g_BattleLongStatusNames[][STATUS_NAME_SIZE];
// The points, "Slot start!" and two titles
extern u8 g_HandicapTexts[][HANDICAP_TEXT_SIZE];
extern u8 g_HandicapLongNames[][HANDICAP_NAME_SIZE];

// The question of the prompt, "yes" and "no"
extern u8 g_ArenaPromptTexts[][ARENA_PROMPT_SIZE];

s32 BattleArenaPromptAnswerWidth(void);
#define STATUS_UNNAMED                                                                                                 \
    (STATUS_DEATH | STATUS_NEAR_DEATH | STATUS_FROG | STATUS_SMALL | STATUS_SLOW_NUMB | STATUS_BARRIER |               \
     STATUS_M_BARRIER | STATUS_D_SENTENCE | STATUS_MANIPULATE)
#define NUM_NAMED_STATUSES 27
#define HANDICAP_SYMBOL(round, row)                                                                                    \
    g_HandicapReels[(round) * 3 + BattleAbsS32(((row) - g_HandicapReelPositions[round] / 8) % 3)]

void BattleMenuDrawItemIcon(/* s16 x, s16 y, s32 itemId, s32 semiTrans */);
void BattleMenuDrawPartyHpMpBars(s16 slot);

#include "../../PREVIEWS/overlays/battle/battle_window.c"
