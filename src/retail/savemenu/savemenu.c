//! PSYQ=3.3 CC1=2.7.2
#include "../menu_layout.h"

#ifdef MENU_LOCALIZED
#if defined(RETAIL_PAL_DE)
#define SAVE_LABEL_SIZE 40
#define SAVE_MESSAGE_SIZE 66
#define SAVE_FIT_SLOTS
#define SAVE_FIT_CONFIRM
#elif defined(RETAIL_PAL_FR)
#define SAVE_LABEL_SIZE 50
#define SAVE_MESSAGE_SIZE 64
#define SAVE_FIT_SLOTS
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define SAVE_LABEL_SIZE 36
#define SAVE_MESSAGE_SIZE 68
#define SAVE_FIT_SLOTS
#define SAVE_FIT_CONFIRM
#else
#define SAVE_LABEL_SIZE 36
#define SAVE_MESSAGE_SIZE 48
#endif
#include "../../PREVIEWS/overlays/savemenu/savemenu.c"
#endif
