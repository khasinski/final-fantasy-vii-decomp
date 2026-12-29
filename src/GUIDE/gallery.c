//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "monster.h"
#include "audio.h"
#include "file.h"

// The gallery of pictures: a page with five by four thumbnails, and the page of one picture.

// How far the cursor moves in a frame while a direction is held
typedef struct {
    s32 x, y;
} CursorStep;

#define CURSOR_STEPS {{1, 1}, {3, 3}, {6, 5}, {9, 7}, {12, 9}, {15, 11}}

enum { GALLERY_CHOOSE, GALLERY_OPEN };

s32 g_GalleryDelay;
s32 g_GalleryState;
s32 g_GallerySelection;
s32 g_GalleryStep;
s32 g_GalleryColumn;
s32 g_GalleryRow;

extern s16 g_GallerySet;
extern GuidePackedImage g_GalleryImages[];
extern char g_GalleryArchive[];
extern GuideAudioFiles g_GalleryBank;
extern GuidePage g_GalleryPicturePage, g_RideMenuPage;
extern GuidePageLink g_GalleryOpenLink, g_GalleryCloseLink;
extern GuideCallback g_ZoomSound;

// The zoom wipe goes from one rectangle to the other.
typedef struct {
    RECT screen;
    RECT thumbnail;
} ZoomRects;

extern ZoomRects g_ZoomRects;

extern GuideCursor g_Cursor[];
extern u16 g_Pad1, g_Input1, g_PageFlags;
extern u8 g_FileOpen, g_DeferBodyRead;
extern s16 g_GuideAudioState, g_GuideSequence, g_GuideVab;
extern GuideCallback g_OnMonsterBankReady;
extern u8 g_BankBody[], g_AlternateBody[];

GuidePage* GuidePreviousPage(void);
void GuidePlaySequence(s16 seq, u8 left, u8 right);
void GuideFinishBank(GuideAudioFiles* files, s16 reverb, s16 left, s16 right);
void GuideGoBack(void);
void GuideReadBank(GuideAudioFiles* files);
void GuideBeginZoom(ZoomRects* rects);

void GuideReadGalleryPicture(void);
s32 GuideGallerySelection(void);

void GuidePlayZoomSound(void) { SsUtKeyOn(g_GuideVab, 12, 0, 60, 0, 127, 127); }

// Puts a picture of 512 x 240 pixels to the right of the screen buffers.
void GuideLoadPicture(s16 y, u_long* tim) {
    TIM_IMAGE image;
    RECT rect;

    OpenTIM(tim);
    ReadTIM(&image);
    rect.x = 512;
    rect.y = y;
    rect.w = 512;
    rect.h = 240;
    LoadImage(&rect, image.paddr);
    DrawSync(0);
}

void GuideLoadThumbnail(s32 x, s32 y, u_long* tim) {
    TIM_IMAGE image;
    RECT rect;

    OpenTIM(tim);
    ReadTIM(&image);
    rect.x = x + 512;
    rect.y = y;
    rect.w = 128;
    rect.h = 80;
    LoadImage(&rect, image.paddr);
    DrawSync(0);
}

void GuideUpdateGalleryCursor(void) {
    CursorStep steps[] = CURSOR_STEPS;
    u8 unused[64]; // The original reserves 168 bytes on the stack, 104 without this slot.
    s32 selection = g_GallerySelection;

    g_GallerySelection = GuideGallerySelection();
    if (g_GallerySelection != selection) {
        GuideCloseIfOpen();
        GuideReadGalleryPicture();
    }
    if (g_Pad1 & 0x1000 && g_Cursor[0].y) {
        g_Cursor[0].y -= steps[g_GalleryStep].y;
        if (g_Cursor[0].y < 24) {
            g_Cursor[0].y = 24;
        }
    } else if (g_Pad1 & 0x4000 && g_Cursor[0].y < 216) {
        g_Cursor[0].y += steps[g_GalleryStep].y;
        if (g_Cursor[0].y > 216) {
            g_Cursor[0].y = 216;
        }
    }
    if (g_Pad1 & 0x8000 && g_Cursor[0].x) {
        g_Cursor[0].x -= steps[g_GalleryStep].x;
        if (g_Cursor[0].x < 16) {
            g_Cursor[0].x = 16;
        }
    } else if (g_Pad1 & 0x2000 && g_Cursor[0].x < 480) {
        g_Cursor[0].x += steps[g_GalleryStep].x;
        if (g_Cursor[0].x > 480) {
            g_Cursor[0].x = 480;
        }
    }
    if (g_Pad1 & 0xF000) {
        if (g_GalleryStep < 5) {
            g_GalleryStep++;
        }
    } else {
        g_GalleryStep = 0;
    }
    GuideSetCursorPos(g_Cursor, g_Cursor[0].x, g_Cursor[0].y);
    if (g_Input1 & 0x40) {
        GuidePlayProgram13();
    } else if (g_Input1 & 0x8A0) {
        g_GalleryState = GALLERY_OPEN;
        g_PageFlags = 0;
        g_GalleryDelay = 10;
        g_GallerySelection = GuideGallerySelection();
    }
}

void GuideReadGalleryPicture(void) {
    s32 picture = g_GallerySelection / 8 * 5 + (g_GallerySelection & 7) + g_GallerySet * 21 + 1;

    GuideOpenArchive(g_GalleryArchive);
    GuideSeekFile(g_GalleryImages[picture].offset);
    GuideReadArchive(g_BankBody, g_GalleryImages[picture].size);
    g_FileOpen = 1;
}

s32 GuideGallerySelection(void) {
    g_GalleryColumn = g_Cursor[0].x / 64 - 2;
    g_GalleryRow = g_Cursor[0].y / 40 - 1;
    if (g_GalleryColumn < 0) {
        g_GalleryColumn = 0;
    }
    if (g_GalleryColumn > 4) {
        g_GalleryColumn = 4;
    }
    if (g_GalleryRow < 0) {
        g_GalleryRow = 0;
    }
    if (g_GalleryRow > 3) {
        g_GalleryRow = 3;
    }
    return g_GalleryRow * 8 + g_GalleryColumn;
}

void GuideTransferGalleryBank(void) {
    if (g_GuideAudioState != 3) {
        GuideTransferBank(&g_GalleryBank);
    }
}

void GuidePrepareGallery(GuidePage* page, s32 state) {
    if (state == -1) {
        if (g_FileOpen == 1) {
            GuideWaitRead(0);
        }
        GuideCloseIfOpen();
        if (g_GuideAudioState != 3) {
            GuideOpenArchive("NPK_DF2.NPK");
            g_DeferBodyRead = 1;
            GuideBeginBank(&g_GalleryBank);
            g_OnMonsterBankReady = GuideTransferGalleryBank;
        }
    }
    GuideLoadPicture(0, (u_long*)g_AlternateBody);
}

void GuideEnterGallery(GuidePage* page, s32 state) {
    u8 unused[64]; // The original reserves 104 bytes on the stack, 40 without this slot.

    if (state == -1) {
        if (g_GuideAudioState != 3) {
            GuideReadBank(&g_GalleryBank);
        }
        if (GuidePreviousPage() == &g_RideMenuPage) {
            GuideInitCursor(g_Cursor, 0, 64, 32, 32, 24, 16, 8);
        }
    } else {
        if (g_GuideAudioState != 3) {
            GuideFinishBank(&g_GalleryBank, 4, 32, 32);
            g_DeferBodyRead = 0;
            g_GuideAudioState = 3;
        }
        GuidePlaySequence(g_GuideSequence, 96, 96);
        GuideCloseIfOpen();
        g_OnMonsterBankReady = NULL;
    }
    g_GalleryDelay = 10;
    g_GalleryStep = 0;
    g_PageFlags = 0;
    g_GalleryState = GALLERY_CHOOSE;
    if (GuidePreviousPage() == &g_RideMenuPage) {
        g_GallerySelection = -1;
    }
}

void GuideUpdateGallery(GuidePage* page) {
    if (g_GalleryDelay) {
        g_GalleryDelay--;
        return;
    }
    g_PageFlags = 1;
    GuideEnableCursor(g_Cursor, 1);
    switch (g_GalleryState) {
    case GALLERY_CHOOSE:
        GuideUpdateGalleryCursor();
        break;
    case GALLERY_OPEN:
        g_PageFlags = 0;
        g_ZoomRects.screen.x = 0;
        g_ZoomRects.screen.y = 0;
        g_ZoomRects.screen.w = 512;
        g_ZoomRects.screen.h = 240;
        g_ZoomRects.thumbnail.x = g_GalleryColumn * 128;
        g_ZoomRects.thumbnail.y = g_GalleryRow * 80;
        g_ZoomRects.thumbnail.w = 256;
        g_ZoomRects.thumbnail.h = 120;
        GuideRequestPage(&g_GalleryPicturePage);
        GuideBeginZoom(&g_ZoomRects);
        g_ZoomSound = GuidePlayZoomSound;
        GuideSetPageLink(&g_GalleryOpenLink);
        break;
    }
}

s32 GuideCancelGallery(GuidePage* page, s32 selection) {
    switch (g_GalleryState) {
    case GALLERY_CHOOSE:
        GuideCloseIfOpen();
        return 1;
    default:
        return 0;
    }
}

void GuideDrawGallery(GuidePage* page) { u8 unused[16]; }

void GuidePreparePicture(GuidePage* page, s32 state) {
    if (state == -1) {
        GuideWaitRead(0);
    }
    GuideLoadPicture(0, (u_long*)g_BankBody);
}

void GuideEnterPicture(GuidePage* page, s32 state) {
    u8 unused[64]; // The original reserves 88 bytes on the stack, 24 without this slot.

    if (state != -1) {
        GuideCloseIfOpen();
    }
    g_GalleryDelay = 10;
    g_GalleryStep = 0;
    g_PageFlags = 0;
    g_GalleryState = GALLERY_CHOOSE;
    GuideSetTriggerMask(0);
}

void GuideUpdatePicture(GuidePage* page) {
    CursorStep steps[] = CURSOR_STEPS;

    if (g_GalleryDelay) {
        g_GalleryDelay--;
        return;
    }
    g_PageFlags = 2;
    GuideEnableCursor(g_Cursor, 1);
    switch (g_GalleryState) {
    case GALLERY_CHOOSE:
        if (g_Input1 & 0x40) {
            g_GalleryDelay = 10;
            g_GalleryState = GALLERY_OPEN;
            g_PageFlags = 0;
            GuidePlayProgram13();
            return;
        }
        if (g_Pad1 & 0x1000 && g_Cursor[0].y) {
            g_Cursor[0].y -= steps[g_GalleryStep].y;
            if (g_Cursor[0].y < 24) {
                g_Cursor[0].y = 24;
            }
        } else if (g_Pad1 & 0x4000 && g_Cursor[0].y < 216) {
            g_Cursor[0].y += steps[g_GalleryStep].y;
            if (g_Cursor[0].y > 216) {
                g_Cursor[0].y = 216;
            }
        }
        if (g_Pad1 & 0x8000 && g_Cursor[0].x) {
            g_Cursor[0].x -= steps[g_GalleryStep].x;
            if (g_Cursor[0].x < 16) {
                g_Cursor[0].x = 16;
            }
        } else if (g_Pad1 & 0x2000 && g_Cursor[0].x < 480) {
            g_Cursor[0].x += steps[g_GalleryStep].x;
            if (g_Cursor[0].x > 480) {
                g_Cursor[0].x = 480;
            }
        }
        if (g_Pad1 & 0xF000) {
            if (g_GalleryStep < 5) {
                g_GalleryStep++;
            }
        } else {
            g_GalleryStep = 0;
        }
        GuideSetCursorPos(g_Cursor, g_Cursor[0].x, g_Cursor[0].y);
        break;
    case GALLERY_OPEN:
        g_PageFlags = 0;
        g_ZoomRects.screen.x = 0;
        g_ZoomRects.screen.y = 0;
        g_ZoomRects.screen.w = 512;
        g_ZoomRects.screen.h = 240;
        g_ZoomRects.thumbnail.x = g_GalleryColumn * 128;
        g_ZoomRects.thumbnail.y = g_GalleryRow * 80;
        g_ZoomRects.thumbnail.w = 256;
        g_ZoomRects.thumbnail.h = 120;
        GuideBeginZoom(&g_ZoomRects);
        g_ZoomSound = NULL;
        GuideSetPageLink(&g_GalleryCloseLink);
        GuideGoBack();
        GuideSetTriggerMask(0x40);
        break;
    }
}
