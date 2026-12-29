#ifndef GUIDE_MOVIE_H
#define GUIDE_MOVIE_H

#include "guide.h"

typedef struct {
    char* path;
    s32 start, end;
    s32 screenWidth;
} GuideMovie;

void GuidePlayMovie(GuideMovie* movie, s32 skipButtons, s32 x, s32 y, s32 width, s32 height, s32 offsetX, s32 offsetY,
                    s32 mode, s32 blank);
void GuideSetMovieVolume(s16 volume);
s32 GuideMovieFrame(void);
void GuideStreamMovie(char* path, s32 start, s32 end, s32 skipButtons, s32 rgb24, u8* buffer, s32 x, s32 y, s32 width,
                      s32 height, s32 offsetX, s32 offsetY, s32 blank, s32 screenWidth);

#endif
