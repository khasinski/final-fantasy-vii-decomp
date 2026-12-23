//! PSYQ=3.3 CC1=2.7.2
#include "../menu_layout.h"

#ifdef MENU_LOCALIZED
#if defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define MANUAL_TEXT_SIZE 40
#define ITEM_LABEL_SIZE 20
#elif defined(RETAIL_PAL_DE)
#define MANUAL_TEXT_SIZE 40
#define ITEM_LABEL_SIZE 18
#elif defined(RETAIL_PAL_FR)
#define MANUAL_TEXT_SIZE 60
#define ITEM_LABEL_SIZE 14
#else
#define MANUAL_TEXT_SIZE 34
#define ITEM_LABEL_SIZE 12
#endif
#endif

#if defined(MENU_LOCALIZED) || defined(RETAIL_JP_INT)
#include "../../PREVIEWS/overlays/itemmenu/itemmenu.c"
#endif
