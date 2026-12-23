//! PSYQ=3.3 CC1=2.7.2
#include "../menu_layout.h"

#ifdef MENU_LOCALIZED
#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define SHOP_TITLE_SIZE 40
#else
#define SHOP_TITLE_SIZE 20
#endif
#include "../../PREVIEWS/overlays/shopmenu/shopmenu.c"
#endif
