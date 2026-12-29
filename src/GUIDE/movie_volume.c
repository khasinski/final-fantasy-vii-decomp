//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "movie.h"

s16 g_StreamLeft, g_StreamRight;

void GuideSetMovieChannels(s16 right, s16 left) {
    g_StreamRight = right;
    g_StreamLeft = left;
}

void GuideSetMovieVolume(s16 volume) {
    g_StreamLeft = volume;
    g_StreamRight = volume;
}
