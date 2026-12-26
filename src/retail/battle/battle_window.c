//! PSYQ=3.3 CC1=2.7.2 COMM=true
// The windows of the battle menu. The translated releases show items and summons in lists of one column.
#include "battle/battle_private.h"
#include "battle_text.h"

#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
#define BATTLE_WINDOW_JP
#else
#define BATTLE_WINDOW_LOCALIZED
#endif
#ifndef RETAIL_JP
#define BATTLE_LONG_STATUS_NAMES
#endif

#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define COIN_LABEL_X 16
#else
#define COIN_LABEL_X 32
#endif

#ifdef RETAIL_PAL_DE
#define COIN_VALUE_X 92
#define COIN_BACKGROUND_WIDTH 178
#else
#define COIN_VALUE_X 82
#define COIN_BACKGROUND_WIDTH 158
#endif

// The columns of the window with the condition of the party
#ifdef BATTLE_WINDOW_LOCALIZED
#define TARGET_STATUS_X 123
#define TARGET_CONDITION_X 102
#define TARGET_CONDITION_TITLE_X 98
#endif

#include "../../PREVIEWS/overlays/battle/battle_window.c"
