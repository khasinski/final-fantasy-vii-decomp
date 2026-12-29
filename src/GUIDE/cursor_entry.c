//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

extern u16 g_PageFlags;
extern u16 g_Input1;
s16 g_CursorDrawX, g_CursorDrawY;
s32 g_CursorTicks;

void GuideLoopCursorEntry(GuideListEntry* entry, GuideAnim* anim) {
    if (entry->selection == 0 || g_PageFlags == entry->selection) {
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
        anim->move(anim, g_CursorDrawX, g_CursorDrawY);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

void GuideClickCursorEntry(GuideListEntry* entry, GuideAnim* anim) {
    if (entry->selection == 0 || g_PageFlags == entry->selection) {
        anim->wait = 0;
        anim->brightness = 128;
        anim->move(anim, g_CursorDrawX, g_CursorDrawY);
        if ((g_Input1 & 0x8A0) && anim->ticks == 0) {
            anim->ticks = 0;
            anim->setFrame(anim, 2);
            anim->advance(anim, ANIM_LOOP);
        } else if (anim->ticks != 0) {
            anim->advance(anim, ANIM_LOOP);
            if (anim->ticks >= 9) {
                anim->ticks = 0;
                anim->setFrame(anim, 0);
            }
        }
    } else {
        anim->wait = 1;
        anim->brightness = 0;
        anim->ticks = 0;
        anim->setFrame(anim, 0);
    }
    g_CursorTicks = anim->ticks;
}
