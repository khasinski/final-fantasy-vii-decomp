//! PSYQ=3.3 CC1=2.6.3
#include <game.h>

// Disc 1 MOVIE sectors. The sound starts immediately after the compressed image.
#ifdef RETAIL_JP
#define LBA_MOVIE_OVER 127000
#else
#define LBA_MOVIE_OVER 128000
#endif

#if defined(RETAIL_PAL_FR)
#define GAMEOVER_SIZE 0x33800
#elif defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define GAMEOVER_SIZE 0x32800
#endif
#ifdef GAMEOVER_SIZE
#define DSCHANGE_LOCALIZED
#endif
#if defined(DSCHANGE_LOCALIZED) || defined(RETAIL_PAL)
#define DSCHANGE_PAL
#endif
#define LBA_MOVIE_OVER2 (LBA_MOVIE_OVER + GAMEOVER_SIZE / 0x800)
#include "../../PREVIEWS/overlays/dschange/dschange.c"
