//! PSYQ=3.5 O=1 COMM=true
#include "movie.h"
#include "stream.h"
#include <libetc.h>
#include <libgpu.h>

extern s16 g_StreamDone;

static DRAWENV s_DrawEnv[2];
static DISPENV s_DispEnv[2];

// Shows a film on two screens that swap, and leaves its last picture on both.
void GuideStreamMovie(char* path, s32 start, s32 end, s32 skipButtons, s32 rgb24, u8* buffer, s32 x, s32 y, s32 width,
                      s32 height, s32 offsetX, s32 offsetY, s32 blank, s32 screenWidth) {
    GuideStreamPart part;
    RECT shown;
    s16 page;

    part.x = offsetX;
    part.y = offsetY;
    part.width = width;
    part.height = height;
    part.screenX = x;
    part.screenY = y;
    part.visible = 1;
    SetDefDrawEnv(&s_DrawEnv[0], 0, 0, screenWidth, 240);
    SetDefDrawEnv(&s_DrawEnv[1], 0, 240, screenWidth, 240);
    SetDefDispEnv(&s_DispEnv[0], 0, 240, screenWidth, 240);
    SetDefDispEnv(&s_DispEnv[1], 0, 0, screenWidth, 240);
    s_DispEnv[0].isrgb24 = rgb24;
    s_DispEnv[1].isrgb24 = rgb24;
    if (blank) {
        SetDispMask(0);
    }
    page = 0;
    GuideOpenStream(path, start, end, rgb24, buffer, skipButtons, &part, 1);
    do {
        GuideSetStreamTop(240 - page * 240);
        GuideStepStream();
        GuideStreamBusy(0);
        DrawSync(0);
        VSync(0);
        SetDispMask(1);
        if (g_StreamDone) {
            break;
        }
        PutDispEnv(&s_DispEnv[page]);
        PutDrawEnv(&s_DrawEnv[page]);
        page ^= 1;
    } while (!g_StreamDone);
    DrawSync(0);
    if (rgb24) {
        x = x * 3 / 2;
        width = width * 3 / 2;
    }
    shown.x = x;
    shown.y = y + page * 240;
    shown.w = width;
    shown.h = height;
    MoveImage(&shown, x, y + (1 - page) * 240);
    DrawSync(0);
}
