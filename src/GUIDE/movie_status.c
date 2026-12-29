//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "movie.h"

s32 g_StreamFrame;
s16 g_StreamSkipped;

s32 GuideMovieFrame(void) { return g_StreamFrame; }

s16 GuideMovieSkipped(void) { return g_StreamSkipped; }
