//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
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
        anim->advance(anim, ANIM_LOOP);
    } else {
        anim->brightness = 64;
        anim->priority = entry->depth + 1;
        anim->setFrame(anim, 0);
    }
}

void GuideShowSelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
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
        anim->advance(anim, ANIM_ONCE);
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
        anim->advance(anim, ANIM_ONCE_AND_STOP);
    } else {
        anim->brightness = 64;
        anim->priority = 2;
        anim->wait = 0;
        anim->setFrame(anim, 0);
    }
}

void GuideAnimateSelected(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->advance(anim, ANIM_LOOP);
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
        anim->advance(anim, ANIM_LOOP);
        anim->wait = 0;
    } else {
        anim->wait = 1;
    }
}

void GuideShowWhileSpeaking(GuideListEntry* entry, GuideAnim* anim) {
    if (GuideVoiceState()) {
        anim->advance(anim, ANIM_LOOP);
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

// Build the left edge, repeat the first interior column in VRAM, then add the right edge and pointer.
void GuideClearCaption(s32 columns, s32 rows) {
    RECT rect;
    u8 unused[8]; // The original reserves 88 bytes on the stack, 80 without this slot.
    s32 i;
    s32 height;

    DrawSync(0);
    setRECT(&rect, g_FrameX, g_FrameY, 6, 8);
    MoveImage(&rect, g_FontX, g_FontY);
    DrawSync(0);
    setRECT(&rect, g_FrameX, g_FrameY + 8, 6, 8);
    for (i = 0; i < rows * 2; i++) {
        MoveImage(&rect, g_FontX, g_FontY + 8 + i * 8);
        DrawSync(0);
    }
    setRECT(&rect, g_FrameX, g_FrameY + 24, 6, 8);
    MoveImage(&rect, g_FontX, g_FontY + 8 + i * 8);
    DrawSync(0);

    setRECT(&rect, g_FrameX + 6, g_FrameY, 4, 8);
    MoveImage(&rect, g_FontX + 6, g_FontY);
    DrawSync(0);
    setRECT(&rect, g_FrameX + 6, g_FrameY + 8, 4, 8);
    for (i = 0; i < rows * 2; i++) {
        MoveImage(&rect, g_FontX + 6, g_FontY + 8 + i * 8);
        DrawSync(0);
    }
    setRECT(&rect, g_FrameX + 6, g_FrameY + 24, 4, 8);
    MoveImage(&rect, g_FontX + 6, g_FontY + 8 + i * 8);
    DrawSync(0);

    setRECT(&rect, g_FontX + 6, g_FontY, 4, rows * 16 + 16);
    for (i = 0; i < columns - 1; i++) {
        MoveImage(&rect, g_FontX + 10 + i * 4, g_FontY);
        DrawSync(0);
    }

    setRECT(&rect, g_FrameX + 10, g_FrameY, 4, 8);
    MoveImage(&rect, columns * 4 + g_FontX + 6, g_FontY);
    DrawSync(0);
    setRECT(&rect, g_FrameX + 10, g_FrameY + 8, 4, 8);
    for (i = 0; i < rows * 2; i++) {
        MoveImage(&rect, columns * 4 + g_FontX + 6, g_FontY + 8 + i * 8);
        DrawSync(0);
    }
    setRECT(&rect, g_FrameX + 10, g_FrameY + 24, 4, 8);
    MoveImage(&rect, columns * 4 + g_FontX + 6, g_FontY + 8 + i * 8);
    DrawSync(0);

    setRECT(&rect, g_FrameX, g_FrameY + 16, 6, 8);
    // Put the pointer halfway down unless it would extend past the bottom of the screen.
    height = rows * 16 + 16;
    if ((height >> 1) + g_CaptionY > g_Height - 8) {
        MoveImage(&rect, g_FontX, height + g_FontY - (g_Height - g_CaptionY));
    } else {
        height = rows;
        MoveImage(&rect, g_FontX, height * 8 + g_FontY + 8);
    }
    DrawSync(0);
}
