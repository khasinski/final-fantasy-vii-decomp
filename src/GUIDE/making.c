//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "monster.h"
#include "audio.h"
#include "file.h"

// The making-of pages: a menu with the film and the pictures, then one page for each picture.

#define MAKING_PAGES 39

enum { MAKING_CHOOSE, MAKING_OPEN = 99 };
enum { MAKING_FILM, MAKING_PICTURES };

s32 g_MakingState;
s32 g_MakingWait;
s32 g_MakingPage;

s32 g_MakingDelay = 0;

extern GuideCursorPoint g_MakingPoints[];
extern GuidePackedImage g_MakingImages[MAKING_PAGES];
extern GuideAudioFiles g_MakingBank;
extern GuidePage g_MakingFilmPage, g_MakingPicturePage, g_MakingBookmarkPage;

extern GuideCursor g_Cursor[];
extern u16 g_Input1, g_PageFlags;
extern u8 g_FileOpen, g_DeferBodyRead, g_GuideMasterVolume;
extern s16 g_GuideAudioState, g_GuideSequence;
extern s32 g_FilmVolume;
extern GuideCallback g_OnMonsterBankReady;
extern u8 g_AlternateBody[];

GuidePage* GuidePreviousPage(void);
void GuidePlaySequence(s16 seq, u8 left, u8 right);
void GuideFinishBank(GuideAudioFiles* files, s16 reverb, s16 left, s16 right);
void GuideGoBack(void);
void GuideReadBank(GuideAudioFiles* files);
typedef struct {
    const char* name;
    s16 channel;
    s32 unknown08;
} GuideFilm;

extern GuideFilm g_MakingFilm;

void GuidePlayFilm(GuideFilm* film, s32 x, s32 y, s32 frames, s32 width, s32 height, s32 a6, s32 a7, s32 a8, s32 a9);
void GuideBeginFilm(void);
void GuideEndFilm(void);

void GuideTransferMakingBank(void) {
    if (g_GuideAudioState != 4) {
        GuideTransferBank(&g_MakingBank);
    }
}

// Puts a picture of 512 x 240 pixels to the right of the screen buffers.
void GuideLoadMakingPicture(s16 y, u_long* tim) {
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

void GuidePrepareMaking(GuidePage* page, s32 state) {
    if (state == -1) {
        if (g_FileOpen == 1) {
            GuideWaitRead(0);
        } else {
            GuideOpenArchive("NPK_MAKE.NPK");
            GuideSeekFile(0);
            GuideReadFileSync(0x21A1A, g_AlternateBody);
        }
        g_FileOpen = 3;
        if (g_GuideAudioState != 4) {
            g_DeferBodyRead = 1;
            GuideBeginBank(&g_MakingBank);
            g_OnMonsterBankReady = GuideTransferMakingBank;
        } else {
            GuideCloseFile();
        }
    }
}

void GuideEnterMaking(GuidePage* page, s32 state) {
    if (state == -1) {
        if (g_GuideAudioState != 4) {
            GuideReadBank(&g_MakingBank);
        }
    } else {
        if (g_GuideAudioState != 4) {
            GuideFinishBank(&g_MakingBank, 4, 32, 32);
            g_DeferBodyRead = 1;
            g_GuideAudioState = 4;
        }
        GuidePlaySequence(g_GuideSequence, g_GuideMasterVolume, g_GuideMasterVolume);
        GuideCloseIfOpen();
        g_OnMonsterBankReady = NULL;
    }
    GuideInitCursor(g_Cursor, 1, 0, 0, 32, 32, 3, 3);
    g_Cursor[0].points = g_MakingPoints;
    g_Cursor[0].pointCount = 2;
    GuideSetCursorStep(g_Cursor, 16, 24);
    g_MakingState = MAKING_CHOOSE;
    g_MakingWait = 0;
    g_MakingPage = 0;
    if (GuidePreviousPage() == &g_MakingBookmarkPage) {
        g_PageFlags = 0;
    }
    g_MakingDelay = 4;
}

void GuideUpdateMaking(GuidePage* page) {
    u16 selection = g_PageFlags;

    if (g_MakingDelay) {
        g_MakingDelay--;
    } else {
        GuideEnableCursor(g_Cursor, 1);
    }
    switch (g_MakingState) {
    case MAKING_CHOOSE:
        if (g_Input1 & 0x1000 && g_PageFlags) {
            g_PageFlags--;
        } else if (g_Input1 & 0x4000 && !g_PageFlags) {
            g_PageFlags = 1;
        } else if (g_Input1 & 0x8A0) {
            g_MakingState = MAKING_OPEN;
        } else if (g_Input1 & 0x40) {
            GuidePlayProgram13();
        }
        GuideUpdateCursor(g_Cursor, g_PageFlags);
        if (selection != g_PageFlags && !(g_Input1 & 0x40)) {
            GuidePlayProgram10();
        }
        break;
    case MAKING_OPEN:
        if (g_MakingWait == 8) {
            GuidePlayProgram11();
            switch (g_PageFlags) {
            case MAKING_FILM:
                GuideRequestPage(&g_MakingPicturePage);
                break;
            case MAKING_PICTURES:
                GuideRequestPage(&g_MakingFilmPage);
                break;
            }
            g_MakingState = MAKING_CHOOSE;
            g_MakingWait = 0;
        } else {
            g_MakingWait++;
        }
        break;
    }
}

// Only the chosen entry moves.
void GuideDrawMakingEntry(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->wait = 0;
        anim->advance(anim, 1);
    } else {
        anim->wait = 1;
        anim->setFrame(anim, 0);
    }
}

const char g_MakingFilmName[] = "\\STR\\PP07FFE.STR;1";

void GuideEnterFilm(GuidePage* page, s32 state) { g_MakingWait = 0; }

void GuideUpdateFilm(GuidePage* page) {
    RECT screen = {0, 0, 960, 480};

    if (g_MakingWait < 10) {
        g_MakingWait++;
        return;
    }
    GuideBeginFilm();
    GuideStopSequence(g_GuideSequence);
    ClearImage(&screen, 0, 0, 0);
    DrawSync(0);
    g_FilmVolume = 80;
    GuidePlayFilm(&g_MakingFilm, 64, 0, 8, 320, 224, 0, 0, 1, 1);
    g_FilmVolume = 127;
    ClearImage(&screen, 0, 0, 0);
    DrawSync(0);
    GuidePlaySequence(g_GuideSequence, g_GuideMasterVolume, g_GuideMasterVolume);
    GuideEndFilm();
    GuideGoBack();
}

void GuidePrepareMakingPicture(GuidePage* page, s32 state) {
    if (state == -1) {
        switch (g_FileOpen) {
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        case 0:
        default:
            GuideOpenArchive("MAKINGCG\\MAKINGCG.NPK");
            GuideSeekFile(g_MakingImages[g_MakingPage].offset);
            GuideReadArchiveSync(g_AlternateBody, g_MakingImages[g_MakingPage].size);
            break;
        }
        GuideCloseFile();
        g_FileOpen = 3;
    }
}

void GuideEnterMakingPicture(GuidePage* page, s32 state) {
    if (state != -1) {
        GuideCloseIfOpen();
    }
    GuideLoadMakingPicture(0, (u_long*)g_AlternateBody);
    GuideInitCursor(g_Cursor, 0, 0, 0, 32, 32, 3, 3);
    GuideSetTriggerMask(0);
}

void GuideUpdateMakingPicture(GuidePage* page) {
    s32 confirm = 0x8A0;
    s32 arrows = 0xA00C;
    s32 next = confirm | 0x2008;

    // The next picture is read while this one is on the screen.
    if (!g_FileOpen && g_MakingPage + 1 < MAKING_PAGES) {
        GuideOpenArchive("MAKINGCG\\MAKINGCG.NPK");
        GuideSeekFile(g_MakingImages[g_MakingPage + 1].offset);
        GuideReadArchive(g_AlternateBody, g_MakingImages[g_MakingPage + 1].size);
        g_FileOpen = 1;
    }
    GuideEnableCursor(g_Cursor, 1);
    if (g_Input1 & (confirm | arrows)) {
        if (g_MakingPage < MAKING_PAGES && g_Input1 & next) {
            GuidePlayProgram11();
            g_MakingPage++;
            GuideRequestPage(&g_MakingPicturePage);
        } else {
            if (g_Input1 & 0x8004 && g_MakingPage) {
                GuidePlayProgram11();
                GuideCloseIfOpen();
                g_FileOpen = 0;
                g_MakingPage--;
                GuideRequestPage(&g_MakingPicturePage);
            }
            if (g_MakingPage >= MAKING_PAGES && g_Input1 & next) {
                GuideCloseIfOpen();
                GuideGoBack();
                GuidePlayProgram13();
            }
        }
    } else if (g_Input1 & 0x40) {
        GuideCloseIfOpen();
        GuidePlayProgram13();
        GuideSetTriggerMask(0x40);
    }
}
