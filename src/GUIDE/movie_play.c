//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "movie.h"
#include "file.h"
#include <libsnd.h>

s32 g_MovieResult;
s32 g_MovieVolume;
extern u8 g_GuideMasterVolume;
extern u8 g_AlternateBody[];

void GuidePlayMovie(GuideMovie* movie, s32 skipButtons, s32 x, s32 y, s32 width, s32 height, s32 offsetX, s32 offsetY,
                    s32 mode, s32 blank) {
    char path[64];
    s32 i;

    // The Guide always selects 24-bit playback, regardless of the mode argument.
    g_MovieResult = 0;
    strcpy(path, movie->path);
    // The Guide appends a version even when the path already ends in ";1".
    strcat(path, ";1");
    GuideSetMovieVolume(g_MovieVolume);
    SsSetMVol(g_MovieVolume, g_MovieVolume);
    GuideSuspendSource();
    GuideStreamMovie(path, movie->start, movie->end, skipButtons, 1, g_AlternateBody, x, y, width, height, offsetX,
                     offsetY, blank, movie->screenWidth);
    g_MovieResult = GuideMovieFrame();
    DrawSync(0);
    SsSetSerialVol(0, 0, 0);
    for (i = 0; i < 10; i++) {
        VSync(0);
    }
    CdSync(0, NULL);
    ResetGraph(1);
    SsSetMVol(g_GuideMasterVolume, g_GuideMasterVolume);
    for (i = 0; i < 10; i++) {
        VSync(0);
    }
    CdSync(0, NULL);
    GuideResumeSource();
}
