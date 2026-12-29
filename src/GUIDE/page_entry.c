//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "anim.h"
#include "file.h"
#include "voice.h"
#include "window.h"
#include <libsnd.h>

s32 g_FontX, g_FontY;
s32 g_FrameX, g_FrameY;
s32 g_CaptionX, g_CaptionY, g_CaptionCenter;

extern s32 g_Height;

// Update callbacks for the entries of a page. They tell the selected entry from the others.

void GuideLiftSelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->brightness = 128;
        anim->priority = entry->depth;
        anim->advance(anim, 1);
    } else {
        anim->brightness = 64;
        anim->priority = entry->depth + 1;
        anim->setFrame(anim, 0);
    }
}

void GuideShowSelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->brightness = 128;
        anim->advance(anim, 1);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

void GuideHideSelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->wait = 1;
    } else {
        anim->wait = 0;
        anim->brightness = 64;
        anim->setFrame(anim, 0);
    }
}

void GuideBrightenSelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->brightness = 128;
        anim->priority = 0;
        anim->advance(anim, 0);
    } else {
        anim->brightness = 64;
        anim->priority = 1;
        anim->setFrame(anim, 0);
    }
}

void GuidePlaySelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->brightness = 128;
        anim->priority = 1;
        anim->advance(anim, 2);
    } else {
        anim->brightness = 64;
        anim->priority = 2;
        anim->wait = 0;
        anim->setFrame(anim, 0);
    }
}

void GuideAnimateSelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->advance(anim, 1);
    } else {
        anim->setFrame(anim, 0);
    }
}

void GuideSelectSideways(GuidePage* page) {
    if (g_Input1 & 0x8000 && g_PageFlags) {
        g_PageFlags--;
    }
    if (g_Input1 & 0x2000 && g_PageFlags < page->selectionCount - 1) {
        g_PageFlags++;
    }
}

void GuideSelectUpDown(GuidePage* page) {
    if (g_Input1 & 0x1000 && g_PageFlags) {
        g_PageFlags--;
    }
    if (g_Input1 & 0x4000 && g_PageFlags < page->selectionCount - 1) {
        g_PageFlags++;
    }
}

void GuideShowWhileSilent(GuideListEntry* entry, GuideAnim* anim) {
    if (!GuideVoiceState()) {
        anim->advance(anim, 1);
        anim->wait = 0;
    } else {
        anim->wait = 1;
    }
}

void GuideShowWhileSpeaking(GuideListEntry* entry, GuideAnim* anim) {
    if (GuideVoiceState()) {
        anim->advance(anim, 1);
        anim->wait = 0;
    } else {
        anim->wait = 1;
    }
}

// Where the caption is built in video memory, where the pieces of its frame are, and how it appears on the screen.
void GuideSetCaption(s32 fontX, s32 fontY, s32 frameX, s32 frameY, s32 fadeIn, s32 fadeOut, s32 y, s32 center, s32 x) {
    g_FontX = fontX;
    g_FontY = fontY;
    g_FrameX = frameX;
    g_FrameY = frameY;
    g_VoiceFadeIn = fadeIn;
    g_VoiceFadeOut = fadeOut;
    g_CaptionY = y;
    g_CaptionCenter = center;
    g_CaptionX = x;
}

s32 GuidePlayFile(char* name, s16 channel, s32 seek) {
    CdlFILE file;
    u8 param[8];
    u8 result[16];
    CdlLOC position;
    s32 number = 1;

    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    SsSetSerialVol(SS_SERIAL_A, 0x3FFF, 0x3FFF);
    CdSync(0, NULL);
    if (!GuideFindIndexedFile(&file, name)) {
        return -1;
    }
    position.minute = file.pos.minute;
    position.second = file.pos.second;
    position.sector = file.pos.sector;
    if (!seek) {
        CdControlB(CdlReadN, (u8*)&position, NULL);
    } else {
        CdControlB(CdlSeekL, (u8*)&position, NULL);
        CdControlB(CdlReadN, NULL, NULL);
    }
    param[0] = CdlModeSpeed | CdlModeRT | CdlModeSF | CdlModeDA;
    CdControlB(CdlSetmode, param, NULL);
    param[0] = number;
    param[1] = channel;
    CdControlB(CdlSetfilter, param, result);
    return 0;
}

void GuideSeekVoice(char* name) {
    CdlFILE file;
    CdlLOC position;

    if (GuideFindIndexedFile(&file, name)) {
        position.minute = file.pos.minute;
        position.second = file.pos.second;
        position.sector = file.pos.sector;
        CdControl(CdlSeekL, (u8*)&position, NULL);
    }
}
