//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ u32 mode;
    /* 0x04 */ RECT crect;
    /* 0x0C */ RECT prect;
    /* 0x14 */ u16 tpage;
    /* 0x16 */ u16 clut;
} SubmarTimInfo;

typedef struct {
    /* 0x00 */ u32 bnum;
    /* 0x04 */ RECT rect;
    /* 0x0C */ u32 data[1];
} SubmarTimBlock;

void SubmarLoadTim(u8* buf, SubmarTimInfo* info) {
    u32 mode;
    RECT rect;

    if (*(u16*)buf != 0x10) {
        return;
    }

    mode = *(u32*)(buf + 4) & 7;
    info->mode = mode;

    if (*(u32*)(buf + 4) & 8) {
        buf += 8;
        if (((SubmarTimBlock*)buf)->bnum >= 5) {
            rect.x = ((SubmarTimBlock*)buf)->rect.x;
            rect.y = ((SubmarTimBlock*)buf)->rect.y;
            rect.w = 0x100;
            rect.h = 1;
            LoadImage(&rect, ((SubmarTimBlock*)buf)->data);
            info->clut = getClut(((SubmarTimBlock*)buf)->rect.x, ((SubmarTimBlock*)buf)->rect.y);
            info->prect.x = rect.x;
            info->prect.y = rect.y;
            info->prect.w = rect.w;
            info->prect.h = rect.h;
        }
        buf += ((SubmarTimBlock*)buf)->bnum;
    } else {
        buf += 8;
    }

    if (((SubmarTimBlock*)buf)->bnum >= 5) {
        u16* tpage = &info->tpage;
        LoadImage(&((SubmarTimBlock*)buf)->rect, ((SubmarTimBlock*)buf)->data);
        *tpage = getTPage(mode & 3, 1, ((SubmarTimBlock*)buf)->rect.x, ((SubmarTimBlock*)buf)->rect.y);
        info->crect.x = ((SubmarTimBlock*)buf)->rect.x;
        info->crect.y = ((SubmarTimBlock*)buf)->rect.y;
        info->crect.w = ((SubmarTimBlock*)buf)->rect.w;
        info->crect.h = ((SubmarTimBlock*)buf)->rect.h;
    }
}
