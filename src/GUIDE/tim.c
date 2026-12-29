//! PSYQ=4.0
#include "guide.h"
#include <libetc.h>
#include <libgpu.h>

#define TIM_PLACE (-1) // use the place that the file names

// GuideLoadTim with a wait for the drawing to finish.
void GuideLoadTimSync(u_long* tim, s32 x, s32 y, s32 clutX, s32 clutY) {
    TIM_IMAGE image;
    RECT rect;

    OpenTIM(tim);
    ReadTIM(&image);
    if (clutX == TIM_PLACE) {
        rect = *image.crect;
    } else {
        rect.x = clutX;
        rect.y = clutY;
        rect.w = image.crect->w;
        rect.h = image.crect->h;
    }
    LoadImage(&rect, image.caddr);
    if (x == TIM_PLACE) {
        rect = *image.prect;
    } else {
        rect.x = x;
        rect.y = y;
        rect.w = image.prect->w;
        rect.h = image.prect->h;
    }
    LoadImage(&rect, image.paddr);
    DrawSync(0);
}
