//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_private.h"
#undef BOX

// Loads a TIM, its image moved by `pageStep` texture pages and its palette by (clutX, clutY).
void BattleSetLoadTimToVram(u_long* addr, s32 pageStep, s16 clutX, s16 clutY) {
    TIM_IMAGE tim;
    RECT clutRect;
    RECT imageRect;
    s32 page;
    s32 offset;
    s32 newPage;
    s32 step = pageStep;

    OpenTIM(addr);
    ReadTIM(&tim);
    clutRect = *tim.crect;
    imageRect = *tim.prect;
    if (tim.crect && tim.caddr) {
        clutRect.x += clutX & ~15;
        clutRect.y = clutY + clutRect.y;
        LoadImage(&clutRect, tim.caddr);
    }
    if (tim.prect && tim.paddr) {
        page = (tim.prect->y & 0x300) >> 4 | (tim.prect->x & 0x3FF) >> 6;
        newPage = page + step;
        offset = (page & 0x0F) * 0x40;
        imageRect.x = ((newPage & 0x0F) * 0x40 + (imageRect.x - offset)) & 0x3FF;
        offset = (page & 0x30) * 0x10;
        imageRect.y = ((newPage & 0x30) * 0x10 + (imageRect.y - offset)) & 0x1FF;
        LoadImage(&imageRect, tim.paddr);
    }
}

void BattleSetLoadClutToVram(u_long* addr, s32 x, s32 y) {
    TIM_IMAGE tim;
    RECT rect;

    OpenTIM(addr);
    ReadTIM(&tim);
    rect = *tim.crect;
    rect.x += x & ~15;
    rect.y = y + rect.y;
    LoadImage(&rect, tim.caddr);
}

void BattleSetLoadTextureToVram(u_long* addr, s32 pageStep) {
    TIM_IMAGE tim;
    RECT rect;
    s32 page;
    s32 offset;
    s32 newPage;

    OpenTIM(addr);
    ReadTIM(&tim);
    rect = *tim.prect;
    page = (tim.prect->y & 0x300) >> 4 | (tim.prect->x & 0x3FF) >> 6;
    newPage = page + pageStep;
    offset = (page & 0x0F) * 0x40;
    rect.x = ((newPage & 0x0F) * 0x40 + (rect.x - offset)) & 0x3FF;
    offset = (page & 0x30) * 0x10;
    rect.y = ((newPage & 0x30) * 0x10 + (rect.y - offset)) & 0x1FF;
    LoadImage(&rect, tim.paddr);
}
