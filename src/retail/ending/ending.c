//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include <game.h>
#include "retail_files.h"

#define RETAIL_ENDING_FILES
#define DISC_FILE(name) LBA_##name##_BIN, SIZE_##name##_BIN

// JP still has the credits of the demo
#ifndef RETAIL_JP
#define RETAIL_ENDING
#define FILE_BUFFER 0x800D0000
#define MOVIE_BUFFER 0x801A0000
#ifdef RETAIL_JP_INT
#define TIM_BUFFER 0x80180000
#define ROLL_X 32
#define ROLL_TOP -200
#else
#define TIM_BUFFER 0x80120000
#define ROLL_X 24
#define ROLL_TOP -16
#define ROLL_REMOVES_FIRST
#endif
#if !defined(RETAIL_USA) && !defined(RETAIL_JP_INT)
#define ENDING_SCREEN_Y 24
#endif
#endif

#include "../../PREVIEWS/overlays/ending/ending.c"
