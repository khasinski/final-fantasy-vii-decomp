//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include "audio.h"
#include "file.h"
#include "movie.h"

// The first pages: the opening, the title with its film, the page about the controls, and two pages of the towns that
// show a film or a picture.

#define TITLE_TIME 3600 // frames without input until the film starts again
#define OPENING_FADE 32
#define OPENING_END 200
#define SEQUENCE_FILM 10 // the only film with its own music

enum { TITLE_START = 1, TITLE_CONTROLS };
enum { CONTROLS_PAD, CONTROLS_MOUSE };

s32 g_TitleTicks;

extern GuideCursor g_TitleCursor;
extern GuideCursorPoint g_TitlePoints[];
extern GuidePage g_TitlePage, g_ControlsPage, g_MainMenuPage, g_TownPage;
extern GuidePageLink g_TitleLink, g_FadeLink;
extern GuideAudioFiles g_MainMenuBank;
extern u16 g_Pad1, g_Input1, g_PageFlags;
extern u8 g_FileOpen, g_GuideMasterVolume;
extern s16 g_GuideAudioState, g_GuideSequence, g_GuideVab;
extern s32 g_CursorTicks;
extern u8 g_AlternateBody[], g_SystemFile[], g_DataAnims[];

void GuideFadePage(s32 level);
void GuideLoadBank(GuideAudioFiles* files, s16 reverb, s16 left, s16 right);

void GuidePlayProgram12(void) { SsUtKeyOn(g_GuideVab, 12, 0, 60, 0, 127, 127); }

// Puts a picture of 512 x 240 pixels in 256 colours to the right of the screen buffers.
#define LOAD_PICTURE(rect, image)                                                                                      \
    OpenTIM((u_long*)g_AlternateBody);                                                                                 \
    ReadTIM(&image);                                                                                                   \
    rect.x = 512;                                                                                                      \
    rect.y = 0;                                                                                                        \
    rect.w = 256;                                                                                                      \
    rect.h = 240;                                                                                                      \
    LoadImage(&rect, image.paddr);                                                                                     \
    DrawSync(0);                                                                                                       \
    rect.x = 0;                                                                                                        \
    rect.y = 480;                                                                                                      \
    rect.w = 256;                                                                                                      \
    rect.h = 1;                                                                                                        \
    LoadImage(&rect, image.caddr);                                                                                     \
    DrawSync(0)

void GuidePrepareTitle(GuidePage* page, s32 state) {
    RECT rect;
    TIM_IMAGE image;

    if (state == -1) {
        GuideOpenArchive("S1G\\TITLE.S1G");
        GuideReadFileSync(0x1E220, g_AlternateBody);
        GuideCloseFile();
        g_FileOpen = 3;
    }
    LOAD_PICTURE(rect, image);
}

void GuideEnterTitle(GuidePage* page, s32 state) {
    GuideInitCursor(&g_TitleCursor, 1, 256, 120, 32, 24, 3, 16);
    GuideSetCursorPoints(&g_TitleCursor, g_TitlePoints, 2);
    GuideSetCursorStep(&g_TitleCursor, 32, 24);
    GuideUpdateCursor(&g_TitleCursor, g_PageFlags - 1);
    if (state != -1) {
        GuidePlaySequence(g_GuideSequence, g_GuideMasterVolume, g_GuideMasterVolume);
        GuideCloseIfOpen();
    }
    g_TitleTicks = 0;
}

void GuideUpdateTitle(GuidePage* page) {
    // Only the first film is shown.
    GuideMovie filmA = {"\\STR\\PP07FFA.STR", 1, 960, 320};
    GuideMovie filmB = {"\\STR\\PP07FFB.STR", 1, 7470, 320};
    GuideMovie filmC = {"\\STR\\PP07FFC.STR", 1, 4245, 320};
    GuideMovie filmD = {"\\STR\\PP07FFD.STR", 1, 3435, 320};
    RECT screen = {0, 0, 768, 480};

    if (g_FileOpen == 0 && g_PageFlags == TITLE_START) {
        GuideOpenArchive("NPK_MAIN.NPK");
        GuideSeekFile(0);
        GuideReadFile(0x1C040, g_AlternateBody);
        g_FileOpen = 1;
    }
    if (g_CursorTicks != 0) {
        if (g_CursorTicks >= 8) {
            if (g_PageFlags == TITLE_START) {
                GuideRequestPage(&g_MainMenuPage);
            } else {
                GuideRequestPage(&g_ControlsPage);
            }
            GuideSetPageLink(&g_TitleLink);
        }
        return;
    }
    GuidePollCursor(&g_TitleCursor, 1);
    if (g_TitleTicks > TITLE_TIME || g_Input1 & 0x10) {
        GuideStopSequence(g_GuideSequence);
        GuideCloseIfOpen();
        g_FileOpen = 3;
        ClearImage(&screen, 0, 0, 0);
        DrawSync(0);
        GuidePlayMovie(&filmA, -1, 0, 8, 320, 224, 0, 0, 1, 1);
        ClearImage(&screen, 0, 0, 0);
        DrawSync(0);
        GuidePlaySequence(g_GuideSequence, g_GuideMasterVolume, g_GuideMasterVolume);
        GuideLoadPage(page, -1);
    } else if (g_Input1 & 0x8A0) {
        GuidePlayProgram11();
    } else if (g_Input1 & 0x4000 && g_PageFlags == TITLE_START) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
        g_PageFlags = TITLE_CONTROLS;
    } else if (g_Input1 & 0x1000 && g_PageFlags == TITLE_CONTROLS) {
        GuidePlayProgram10();
        GuideCloseIfOpen();
        g_PageFlags = TITLE_START;
    } else {
        g_TitleTicks++;
    }
    GuideUpdateCursor(&g_TitleCursor, g_PageFlags - 1);
}

void GuidePrepareOpening(void) {
    GuideReadWholeFile("FF_OPN.LPK", g_AlternateBody);
    g_FileOpen = 3;
}

void GuideEnterOpening(GuidePage* page, s32 state) {
    g_PageFlags = 0;
    g_TitleTicks = 0;
    GuideCloseIfOpen();
    GuideFadePage(0);
    GuideInitCursor(&g_TitleCursor, 1, 256, 120, 32, 24, 3, 16);
    GuideBeginWholeFile("FFANM.APK", g_DataAnims);
}

void GuideUpdateOpening(GuidePage* page) {
    GuideMovie film = {"\\STR\\PP07FFA.STR", 1, 960, 320};
    RECT screen = {0, 0, 1023, 511};

    GuidePollCursor(&g_TitleCursor, 1);
    if (g_TitleTicks >= OPENING_FADE && g_Pad1 != 0 && g_TitleTicks < OPENING_END) {
        g_TitleTicks = OPENING_END;
    }
    if (g_TitleTicks == OPENING_END) {
        GuideFinishWholeFile(0);
        GuideBeginWholeFile("FF_SYS.LPK", g_SystemFile);
    }
    if (g_TitleTicks >= OPENING_END + OPENING_FADE) {
        ClearImage(&screen, 0, 0, 0);
        GuideFinishWholeFile(0);
        DrawSync(0);
        GuidePlayMovie(&film, -1, 0, 8, 320, 224, 0, 0, 1, 1);
        ClearImage(&screen, 0, 0, 0);
        DrawSync(0);
        if (g_GuideAudioState != 0) {
            GuideOpenArchive("NPK_MAIN.NPK");
            GuideLoadBank(&g_MainMenuBank, 4, 32, 32);
            g_GuideAudioState = 0;
        }
        GuideRequestPage(&g_TitlePage);
        g_TitleTicks = 0;
    } else {
        if (g_TitleTicks > OPENING_END) {
            GuideFadePage(OPENING_END + OPENING_FADE - 1 - g_TitleTicks);
        } else if (g_TitleTicks < OPENING_FADE) {
            GuideFadePage(g_TitleTicks);
        }
    }
    g_TitleTicks++;
}

void GuideEnterFilmClip(GuidePage* page, s32 state) { g_TitleTicks = 0; }

// Plays the part of the film that belongs to a place of a town map.
void GuideUpdateFilmClip(GuidePage* page) {
    RECT screen = {0, 0, 768, 480};
    GuideMovie clips[] = {
        {"\\STR\\PP07FFC.STR", 1, 135, 320},     {"\\STR\\PP07FFC.STR", 165, 480, 320},
        {"\\STR\\PP07FFC.STR", 510, 720, 320},   {"\\STR\\PP07FFC.STR", 750, 1290, 320},
        {"\\STR\\PP07FFC.STR", 1320, 1560, 320}, {"\\STR\\PP07FFC.STR", 1590, 1815, 320},
        {"\\STR\\PP07FFC.STR", 1845, 2160, 320}, {"\\STR\\PP07FFC.STR", 2190, 2370, 320},
        {"\\STR\\PP07FFC.STR", 2400, 2745, 320}, {"\\STR\\PP07FFC.STR", 2775, 3120, 320},
        {"\\STR\\PP07FFC.STR", 3150, 4215, 320},
    };

    if (g_TitleTicks != 0) {
        ClearImage(&screen, 0, 0, 0);
        if (g_PageFlags == SEQUENCE_FILM) {
            SsSeqSetVol(g_GuideSequence, 0, 0);
            SsSeqPause(g_GuideSequence);
        }
        DrawSync(0);
        GuidePlayMovie(&clips[g_PageFlags], 64, 0, 8, 320, 224, 0, 0, 1, 1);
        ClearImage(&screen, 0, 0, 0);
        if (g_PageFlags == SEQUENCE_FILM) {
            SsSeqReplay(g_GuideSequence);
            SsSeqSetVol(g_GuideSequence, g_GuideMasterVolume, g_GuideMasterVolume);
        }
        DrawSync(0);
        GuideRequestPage(&g_TownPage);
        GuideSetPageLink(&g_FadeLink);
    } else {
        g_TitleTicks = 1;
    }
}

void GuidePrepareControls(GuidePage* page, s32 state) {
    RECT rect;
    TIM_IMAGE image;

    if (state == -1) {
        if (g_PageFlags != CONTROLS_PAD) {
            GuideOpenArchive("S1G\\INST_M.S1G");
        } else {
            GuideOpenArchive("S1G\\INST_P.S1G");
        }
        GuideReadFileSync(0x1E220, g_AlternateBody);
        GuideCloseFile();
        g_FileOpen = 3;
    }
    LOAD_PICTURE(rect, image);
    g_TitleTicks = 0;
    GuideInitCursor(&g_TitleCursor, 1, 256, 120, 32, 24, 3, 16);
}

void GuideUpdateControls(GuidePage* page) {
    GuidePollCursor(&g_TitleCursor, 1);
    if (g_TitleTicks != 0) {
        if (g_Input1 & 0x20) {
            GuidePlayProgram11();
            if (g_PageFlags == CONTROLS_PAD) {
                g_PageFlags = CONTROLS_MOUSE;
                GuideRequestPage(&g_ControlsPage);
            } else {
                g_PageFlags = CONTROLS_PAD;
                GuideRequestPage(&g_TitlePage);
            }
            GuideSetPageLink(&g_FadeLink);
        } else if (g_Input1 & 0x40) {
            GuidePlayProgram11();
            g_PageFlags = CONTROLS_PAD;
            GuideRequestPage(&g_TitlePage);
            GuideSetPageLink(&g_FadeLink);
        }
    } else {
        g_TitleTicks = 1;
    }
}

void GuidePrepareTownPicture(GuidePage* page, s32 state) {
    RECT rect;
    TIM_IMAGE image;

    if (state == -1) {
        GuideSetTriggerMask(0);
        GuideWaitRead(0);
        GuideEndPackedRead(g_AlternateBody);
        g_FileOpen = 3;
    }
    LOAD_PICTURE(rect, image);
    GuideInitCursor(&g_TitleCursor, 1, 256, 120, 32, 24, 3, 16);
}

void GuideUpdateTownPicture(GuidePage* page) {
    GuidePollCursor(&g_TitleCursor, 1);
    if (g_Input1 & 0x8E0) {
        GuideRequestPage(&g_TownPage);
        GuideSetPageLink(&g_FadeLink);
    }
}
