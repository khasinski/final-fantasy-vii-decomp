//! PSYQ=4.0 CC1=2.7.2 UNROLL=true
//! JP: PSYQ=3.3 CC1=2.7.2 UNROLL=true
//! JP_INT,PAL_FR,PAL_DE,PAL_ES: PSYQ=4.0 CC1=2.7.2 O=0 g=false gcoff=false

#include "chocobo_retail.h"
#include "retail_files.h"

// The first Japanese disc stores raw sectors in FIELD. Later builds compress each resource.
#ifdef RETAIL_JP
#define LoadRaceFile SystemLoadFileBySector
#define RACE_DATA LBA_FIELD_CHOCOBO_DAT
#else
#define LoadRaceFile SysCdromStartLoadLzs
#define RACE_DATA LBA_MINI_CHOCOBO_DAT
#endif

enum ChocoboLba {
#ifdef RETAIL_JP
    LBA_COURSE_B_TEXTURE = RACE_DATA + 526,
    LBA_COURSE_A_TEXTURE = RACE_DATA + 250,
    LBA_COURSE_B_MODELS = RACE_DATA + 651,
    LBA_COURSE_A_MODELS = RACE_DATA + 590,
    LBA_CLASS_C = RACE_DATA + 903,
    LBA_CLASS_B = RACE_DATA + 807,
    LBA_CLASS_A = RACE_DATA + 711,
    LBA_CLASS_S = RACE_DATA + 999,
    LBA_COURSE_B = RACE_DATA + 314,
    LBA_COURSE_A = RACE_DATA,
    LBA_MUSIC_1 = RACE_DATA + 1097,
    LBA_MUSIC_2 = RACE_DATA + 1099,
    LBA_MUSIC_3 = RACE_DATA + 1096,
    LBA_MUSIC_4 = RACE_DATA + 1095,
#elif defined(CHOCOBO_TRANSLATED)
    LBA_COURSE_B_TEXTURE = RACE_DATA + 299,
    LBA_COURSE_A_TEXTURE = RACE_DATA + 153,
    LBA_COURSE_B_MODELS = RACE_DATA + 347,
    LBA_COURSE_A_MODELS = RACE_DATA + 312,
    LBA_CLASS_C = RACE_DATA + 449,
    LBA_CLASS_B = RACE_DATA + 412,
    LBA_CLASS_A = RACE_DATA + 385,
    LBA_CLASS_S = RACE_DATA + 515,
    LBA_COURSE_B = RACE_DATA + 168,
    LBA_COURSE_A = RACE_DATA,
    LBA_MUSIC_1 = RACE_DATA + 559,
    LBA_MUSIC_2 = RACE_DATA + 560,
    LBA_MUSIC_3 = RACE_DATA + 558,
    LBA_MUSIC_4 = RACE_DATA + 557,
#else
    LBA_COURSE_B_TEXTURE = RACE_DATA + 302,
    LBA_COURSE_A_TEXTURE = RACE_DATA + 153,
    LBA_COURSE_B_MODELS = RACE_DATA + 350,
    LBA_COURSE_A_MODELS = RACE_DATA + 315,
    LBA_CLASS_C = RACE_DATA + 454,
    LBA_CLASS_B = RACE_DATA + 416,
    LBA_CLASS_A = RACE_DATA + 388,
    LBA_CLASS_S = RACE_DATA + 521,
    LBA_COURSE_B = RACE_DATA + 171,
    LBA_COURSE_A = RACE_DATA,
    LBA_MUSIC_1 = RACE_DATA + 566,
    LBA_MUSIC_2 = RACE_DATA + 567,
    LBA_MUSIC_3 = RACE_DATA + 565,
    LBA_MUSIC_4 = RACE_DATA + 564,
#endif
};

// Loads the textures and models of the course and the background of the bet screens, then the course itself.
void ChocoboLoadTrackData(s32 course, s32 raceClass) {
    s32 unused; // Only the stack frame of the builds without optimization shows it.
    RECT textureRect;
    RECT backgroundRect;

    textureRect = g_ChocoboTextureRect;
    backgroundRect = g_ChocoboBackgroundRect;

    if (course != 0) {
        LoadRaceFile(LBA_COURSE_B_TEXTURE, 0x20000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
    } else {
        LoadRaceFile(LBA_COURSE_A_TEXTURE, 0x20000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
    }

    while (SystemCdromReadChain()) {
    }

    LoadImage(&textureRect, (u_long*)CHOCOBO_TRACK_ADDRESS);
    DrawSync(0);

    if (course != 0) {
        LoadRaceFile(LBA_COURSE_B_MODELS, COURSE_B_MODELS_SIZE, (u_long*)CHOCOBO_MODEL_ADDRESS, 0);
    } else {
        LoadRaceFile(LBA_COURSE_A_MODELS, COURSE_A_MODELS_SIZE, (u_long*)CHOCOBO_MODEL_ADDRESS, 0);
    }

    while (SystemCdromReadChain()) {
    }

    switch (raceClass) {
    case CHOCOBO_CLASS_C:
        LoadRaceFile(LBA_CLASS_C, 0x30000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
        break;
    case CHOCOBO_CLASS_B:
        LoadRaceFile(LBA_CLASS_B, 0x30000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
        break;
    case CHOCOBO_CLASS_A:
        LoadRaceFile(LBA_CLASS_A, 0x30000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
        break;
    case CHOCOBO_CLASS_S:
        LoadRaceFile(LBA_CLASS_S, 0x30000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
        break;
    }

    while (SystemCdromReadChain()) {
    }

    LoadImage(&backgroundRect, (u_long*)CHOCOBO_TRACK_ADDRESS);
    DrawSync(0);

    if (course) {
        LoadRaceFile(LBA_COURSE_B, 0x6A000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
    } else {
        LoadRaceFile(LBA_COURSE_A, 0x7D000, (u_long*)CHOCOBO_TRACK_ADDRESS, 0);
    }

    while (SystemCdromReadChain()) {
    }
}

void ChocoboLoadMusic(void) {
    LoadRaceFile(LBA_MUSIC_1, 0x1000, (u_long*)&g_ChocoboMusic[0][0x2000], NULL);
    while (SystemCdromReadChain()) {
    }
    LoadRaceFile(LBA_MUSIC_2, 0x1000, (u_long*)&g_ChocoboMusic[0][0x3000], NULL);
    while (SystemCdromReadChain()) {
    }
    LoadRaceFile(LBA_MUSIC_3, 0x800, (u_long*)&g_ChocoboMusic[1][0], NULL);
    while (SystemCdromReadChain()) {
    }
    LoadRaceFile(LBA_MUSIC_4, 0x800, (u_long*)&g_ChocoboMusic[1][0x800], NULL);
    while (SystemCdromReadChain()) {
    }
}
