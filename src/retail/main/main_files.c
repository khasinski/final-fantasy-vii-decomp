//! PSYQ=3.3 G=0 COMM=true
// Where the modules and the menus are on the disc, and the places of the kernel data.
#include "main/main_private.h"
#include "retail_files.h"

// The table was made before the last build of these modules
#if defined(RETAIL_JP)
#undef SIZE_FIELD_FIELD_BIN
#define SIZE_FIELD_FIELD_BIN 84478
#undef SIZE_FIELD_SNOBO_BIN
#define SIZE_FIELD_SNOBO_BIN 74784
#undef SIZE_FIELD_SNOBO2_BIN
#define SIZE_FIELD_SNOBO2_BIN 74126
#elif defined(RETAIL_PAL)
#undef SIZE_FIELD_FIELD_BIN
#define SIZE_FIELD_FIELD_BIN 85487
#undef SIZE_MINI_SNOBO_BIN
#define SIZE_MINI_SNOBO_BIN 70482
#elif defined(RETAIL_PAL_DE)
#undef SIZE_FIELD_FIELD_BIN
#define SIZE_FIELD_FIELD_BIN 85468
#undef SIZE_MINI_SNOBO_BIN
#define SIZE_MINI_SNOBO_BIN 70471
#undef SIZE_MINI_SNOBO2_BIN
#define SIZE_MINI_SNOBO2_BIN 81464
#elif defined(RETAIL_PAL_FR)
#undef SIZE_MINI_SNOBO_BIN
#define SIZE_MINI_SNOBO_BIN 70473
#undef SIZE_MINI_SNOBO2_BIN
#define SIZE_MINI_SNOBO2_BIN 81469
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#undef SIZE_FIELD_FIELD_BIN
#define SIZE_FIELD_FIELD_BIN 85490
#undef SIZE_MINI_SNOBO_BIN
#define SIZE_MINI_SNOBO_BIN 70478
#undef SIZE_MINI_SNOBO2_BIN
#define SIZE_MINI_SNOBO2_BIN 81446
#endif

#ifdef RETAIL_JP
#define MINIGAME(name) {LBA_FIELD_##name##_BIN, SIZE_FIELD_##name##_BIN}
#else
#define MINIGAME(name) {LBA_MINI_##name##_BIN, SIZE_MINI_##name##_BIN}
#endif
#define DISC_FILE(name) {LBA_##name, SIZE_##name}
#define SECTOR_SIZE 2048
#define WHOLE_SECTORS(name) LBA_MENU_##name, (SIZE_MENU_##name + SECTOR_SIZE - 1) / SECTOR_SIZE * SECTOR_SIZE

Yamada yama_sound_instr_all = DISC_FILE(SOUND_INSTR_ALL);
Yamada yama_sound_effect = DISC_FILE(SOUND_EFFECT_ALL);
Yamada yama_sound_instr_dat = DISC_FILE(SOUND_INSTR_DAT);
Yamada yama_sound_instr2_all = DISC_FILE(SOUND_INSTR2_ALL);
Yamada yama_sound_instr2_dat = DISC_FILE(SOUND_INSTR2_DAT);
Yamada yama_field_field = DISC_FILE(FIELD_FIELD_BIN);
Yamada yama_world_world = DISC_FILE(WORLD_WORLD_BIN);
Yamada yama_mini_condor = MINIGAME(CONDOR);
Yamada yama_mini_snobo = MINIGAME(SNOBO);
Yamada yama_mini_snobo2 = MINIGAME(SNOBO2);
Yamada yama_field_dschange = DISC_FILE(FIELD_DSCHANGE_X);
Yamada yama_field_ending = DISC_FILE(FIELD_ENDING_X);
Yamada yama_mini_chocobo = MINIGAME(CHOCOBO);
Yamada yama_mini_jet = MINIGAME(JET);
Yamada yama_mini_submar = MINIGAME(SUBMAR);
Yamada yama_mini_highway = MINIGAME(HIGHWAY);

// by menu id; three pairs with the same file share a module (EQIPMENU, FORMMENU, SAVEMENU)
s32 g_MenuFiles[34] = {
    0, 0,
    WHOLE_SECTORS(ITEMMENU_MNU),
    WHOLE_SECTORS(MGICMENU_MNU),
    WHOLE_SECTORS(EQIPMENU_MNU),
    WHOLE_SECTORS(EQIPMENU_MNU),
    WHOLE_SECTORS(STATMENU_MNU),
    WHOLE_SECTORS(CHNGMENU_MNU),
    WHOLE_SECTORS(LIMTMENU_MNU),
    WHOLE_SECTORS(CNFGMENU_MNU),
    WHOLE_SECTORS(FORMMENU_MNU),
    WHOLE_SECTORS(SAVEMENU_MNU),
    WHOLE_SECTORS(PATYMENU_MNU),
    WHOLE_SECTORS(BGINMENU_MNU),
    WHOLE_SECTORS(NAMEMENU_MNU),
    WHOLE_SECTORS(FORMMENU_MNU),
    WHOLE_SECTORS(SHOPMENU_MNU),
    WHOLE_SECTORS(SAVEMENU_MNU),
};
s32 g_AvatarFiles[30] = {
    WHOLE_SECTORS(CLOUD_TIM),
    WHOLE_SECTORS(BARRE_TIM),
    WHOLE_SECTORS(TIFA_TIM),
    WHOLE_SECTORS(EARITH_TIM),
    WHOLE_SECTORS(RED_TIM),
    WHOLE_SECTORS(YUFI_TIM),
    WHOLE_SECTORS(KETC_TIM),
    WHOLE_SECTORS(BINS_TIM),
    WHOLE_SECTORS(CIDO_TIM),
    WHOLE_SECTORS(PCLOUD_TIM),
    WHOLE_SECTORS(PCEFI_TIM),
    WHOLE_SECTORS(CHOCO_TIM),
    WHOLE_SECTORS(KALI_TIM),
    WHOLE_SECTORS(KALI_TIM),
    WHOLE_SECTORS(KALI_TIM),
};
