//! PSYQ=3.3 CC1=2.7.2
#include "../menu_layout.h"

#ifdef MENU_LOCALIZED
#if defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define EQUIP_LABEL_SIZE 26
#define ARRANGE_WIDTH 100
#define DISCARD_LABEL_SIZE 40
#define EQUIP_OWN_POLYS
#elif defined(RETAIL_PAL_DE)
#define EQUIP_LABEL_SIZE 22
#define ARRANGE_WIDTH 108
#define DISCARD_LABEL_SIZE 36
#define EQUIP_OWN_POLYS
#elif defined(RETAIL_PAL_FR)
#define EQUIP_LABEL_SIZE 20
#define ARRANGE_WIDTH 84
#define DISCARD_LABEL_SIZE 34
#define EQUIP_OWN_POLYS
#else
#define EQUIP_LABEL_SIZE 12
#define ARRANGE_WIDTH 76
#define DISCARD_LABEL_SIZE 36
#endif
#define EQUIP_SLOT_LABEL g_EquipText[17]
#define EQUIP_GROWTH_LABEL g_EquipText[18]
#define EQUIP_ACCESSORY_X 182
// The localized kernel uses two command text entries to label the cast counts.
#define COMMAND_TEXT_QUADRA 14
#define COMMAND_TEXT_ALL 15
#define SPELL_NAME_SHIFT (-3)
#define SPELL_ALL_SHIFT 5
#if defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define MATERIA_ACTION_X 158
#else
#define MATERIA_ACTION_X 162
#endif
#elif defined(RETAIL_JP_INT)
#define ARRANGE_WIDTH 64
#define EQUIP_LABEL_SIZE 14
#define DISCARD_LABEL_SIZE 16
#define MATERIA_LABEL_SIZE 16
#endif

#if defined(MENU_LOCALIZED) || defined(RETAIL_JP_INT)
#define MENU_EXCHANGE
#include "../../PREVIEWS/overlays/eqipmenu/eqipmenu.c"
#endif
