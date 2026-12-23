//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

typedef struct {
    /* 0x00 */ u32 bnum;
    /* 0x04 */ RECT rect;
    /* 0x0C */ u32 data[1];
} SubTimBlock;

// Sends a TIM file to the video memory and notes where its palette and its picture are.
void SubLoadTim(u8* buf, SubTimInfo* info) {
    u32 mode;
    RECT rect;

    if (*(u16*)buf != 0x10) {
        return;
    }

    mode = *(u32*)(buf + 4) & 7;
    info->mode = mode;

    if (*(u32*)(buf + 4) & 8) {
        buf += 8;
        if (((SubTimBlock*)buf)->bnum >= 5) {
            rect.x = ((SubTimBlock*)buf)->rect.x;
            rect.y = ((SubTimBlock*)buf)->rect.y;
            rect.w = 0x100;
            rect.h = 1;
            LoadImage(&rect, ((SubTimBlock*)buf)->data);
            info->clut = getClut(((SubTimBlock*)buf)->rect.x, ((SubTimBlock*)buf)->rect.y);
            info->prect.x = rect.x;
            info->prect.y = rect.y;
            info->prect.w = rect.w;
            info->prect.h = rect.h;
        }
        buf += ((SubTimBlock*)buf)->bnum;
    } else {
        buf += 8;
    }

    if (((SubTimBlock*)buf)->bnum >= 5) {
        u16* tpage = &info->tpage;
        LoadImage(&((SubTimBlock*)buf)->rect, ((SubTimBlock*)buf)->data);
        *tpage = getTPage(mode & 3, 1, ((SubTimBlock*)buf)->rect.x, ((SubTimBlock*)buf)->rect.y);
        info->crect.x = ((SubTimBlock*)buf)->rect.x;
        info->crect.y = ((SubTimBlock*)buf)->rect.y;
        info->crect.w = ((SubTimBlock*)buf)->rect.w;
        info->crect.h = ((SubTimBlock*)buf)->rect.h;
    }
}
