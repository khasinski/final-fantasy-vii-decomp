//! PSYQ=3.3 CC1=2.6.3 COMM=true
// Where the sound banks, the modules, the menus and the portraits are on the retail discs. retail_files.h of a release
// is written by retail.py.
#include "main/main_private.h"
#include "retail_files.h"

#define DISC_FILE(name) {LBA_##name, SIZE_##name}

// FIELD.BIN and the two snowboard modules were packed once more after this table was made, so some sizes are a few
// bytes off. Only whole sectors are read.
#if defined(RETAIL_JP)
#define FIELD_PACKED_SIZE 84478
#define SNOBO_PACKED_SIZE 74784
#define SNOBO2_PACKED_SIZE 74126
#elif defined(RETAIL_PAL)
#define FIELD_PACKED_SIZE 85487
#define SNOBO_PACKED_SIZE 70482
#elif defined(RETAIL_PAL_FR)
#define SNOBO_PACKED_SIZE 70473
#define SNOBO2_PACKED_SIZE 81469
#elif defined(RETAIL_PAL_DE)
#define FIELD_PACKED_SIZE 85468
#define SNOBO_PACKED_SIZE 70471
#define SNOBO2_PACKED_SIZE 81464
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define FIELD_PACKED_SIZE 85490
#define SNOBO_PACKED_SIZE 70478
#define SNOBO2_PACKED_SIZE 81446
#endif

// The minigames of the first release are in the FIELD directory
#ifdef RETAIL_JP
#define MINIGAME_LBA(name) LBA_FIELD_##name
#define MINIGAME_SIZE(name) SIZE_FIELD_##name
#else
#define MINIGAME_LBA(name) LBA_MINI_##name
#define MINIGAME_SIZE(name) SIZE_MINI_##name
#endif
#define MINIGAME_FILE(name) {MINIGAME_LBA(name), MINIGAME_SIZE(name)}

#ifndef FIELD_PACKED_SIZE
#define FIELD_PACKED_SIZE SIZE_FIELD_FIELD_BIN
#endif
#ifndef SNOBO_PACKED_SIZE
#define SNOBO_PACKED_SIZE MINIGAME_SIZE(SNOBO_BIN)
#endif
#ifndef SNOBO2_PACKED_SIZE
#define SNOBO2_PACKED_SIZE MINIGAME_SIZE(SNOBO2_BIN)
#endif

Yamada yama_sound_instr_all = DISC_FILE(SOUND_INSTR_ALL);
Yamada yama_sound_effect = DISC_FILE(SOUND_EFFECT_ALL);
Yamada yama_sound_instr_dat = DISC_FILE(SOUND_INSTR_DAT);
Yamada yama_sound_instr2_all = DISC_FILE(SOUND_INSTR2_ALL);
Yamada yama_sound_instr2_dat = DISC_FILE(SOUND_INSTR2_DAT);
Yamada yama_field_field = {LBA_FIELD_FIELD_BIN, FIELD_PACKED_SIZE};
Yamada yama_world_world = DISC_FILE(WORLD_WORLD_BIN);
Yamada yama_mini_condor = MINIGAME_FILE(CONDOR_BIN);
Yamada yama_mini_snobo = {MINIGAME_LBA(SNOBO_BIN), SNOBO_PACKED_SIZE};
Yamada yama_mini_snobo2 = {MINIGAME_LBA(SNOBO2_BIN), SNOBO2_PACKED_SIZE};
Yamada yama_field_dschange = DISC_FILE(FIELD_DSCHANGE_X);
Yamada yama_field_ending = DISC_FILE(FIELD_ENDING_X);
Yamada yama_mini_chocobo = MINIGAME_FILE(CHOCOBO_BIN);
Yamada yama_mini_jet = MINIGAME_FILE(JET_BIN);
Yamada yama_mini_submar = MINIGAME_FILE(SUBMAR_BIN);
Yamada yama_mini_highway = MINIGAME_FILE(HIGHWAY_BIN);

// by YamadaOvl
s32 g_MenuFiles[34] = {
    0, 0,
    DISC_FILE_SECTORS(MENU_ITEMMENU_MNU),
    DISC_FILE_SECTORS(MENU_MGICMENU_MNU),
    DISC_FILE_SECTORS(MENU_EQIPMENU_MNU), // Materia
    DISC_FILE_SECTORS(MENU_EQIPMENU_MNU), // Equip
    DISC_FILE_SECTORS(MENU_STATMENU_MNU),
    DISC_FILE_SECTORS(MENU_CHNGMENU_MNU),
    DISC_FILE_SECTORS(MENU_LIMTMENU_MNU),
    DISC_FILE_SECTORS(MENU_CNFGMENU_MNU),
    DISC_FILE_SECTORS(MENU_FORMMENU_MNU),
    DISC_FILE_SECTORS(MENU_SAVEMENU_MNU),
    DISC_FILE_SECTORS(MENU_PATYMENU_MNU),
    DISC_FILE_SECTORS(MENU_BGINMENU_MNU),
    DISC_FILE_SECTORS(MENU_NAMEMENU_MNU),
    DISC_FILE_SECTORS(MENU_FORMMENU_MNU), // opened by an event
    DISC_FILE_SECTORS(MENU_SHOPMENU_MNU),
    DISC_FILE_SECTORS(MENU_SAVEMENU_MNU), // title screen
};
// by character id
s32 g_AvatarFiles[30] = {
    DISC_FILE_SECTORS(MENU_CLOUD_TIM),
    DISC_FILE_SECTORS(MENU_BARRE_TIM),
    DISC_FILE_SECTORS(MENU_TIFA_TIM),
    DISC_FILE_SECTORS(MENU_EARITH_TIM),
    DISC_FILE_SECTORS(MENU_RED_TIM),
    DISC_FILE_SECTORS(MENU_YUFI_TIM),
    DISC_FILE_SECTORS(MENU_KETC_TIM),
    DISC_FILE_SECTORS(MENU_BINS_TIM),
    DISC_FILE_SECTORS(MENU_CIDO_TIM),
    DISC_FILE_SECTORS(MENU_PCLOUD_TIM), // young Cloud
    DISC_FILE_SECTORS(MENU_PCEFI_TIM),  // Sephiroth
    DISC_FILE_SECTORS(MENU_CHOCO_TIM),
    DISC_FILE_SECTORS(MENU_KALI_TIM),
    DISC_FILE_SECTORS(MENU_KALI_TIM),
    DISC_FILE_SECTORS(MENU_KALI_TIM),
};
