//! PSYQ=3.3 G=0 COMM=true
// The labels of the main menu.

#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
#define LABELS_FILE "labels/ja.inc"
#define MENU_LABEL_SIZE 12
#elif defined(RETAIL_PAL_DE)
#define LABELS_FILE "labels/de.inc"
#define MENU_LABEL_SIZE 18
#elif defined(RETAIL_PAL_FR)
#define LABELS_FILE "labels/fr.inc"
#define MENU_LABEL_SIZE 20
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define LABELS_FILE "labels/es.inc"
#define MENU_LABEL_SIZE 20
#else
#define LABELS_FILE "labels/en.inc"
#define MENU_LABEL_SIZE 12
#endif
#include <game.h>

u8 g_UnusedLabel[] = _S("うんこ");
u8 g_MenuLabels[][MENU_LABEL_SIZE] = {
#include LABELS_FILE
};
