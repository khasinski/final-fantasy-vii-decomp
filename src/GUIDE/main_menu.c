//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include "audio.h"
#include "file.h"

// The main menu: the map of the world, the data and the making-of pages.

enum { MENU_MAP, MENU_DATA, MENU_MAKING };

s32 g_MainMenuDelay = 0;
s32 g_MainMenuWait = 0; // counts while the music fades out

extern GuideCursor g_MainMenuCursor;
extern GuideCursorPoint g_MainMenuPoints[];
extern GuidePage g_TitlePage, g_WorldMapPage, g_DataMenuPage, g_MakingMenuPage;
extern GuideAudioFiles g_MainMenuBank;
extern GuideTransitionOps g_ZoomWipe, g_BlendWipe, g_LoadWipe, g_FadeWipe;
extern GuideCallback g_OnMonsterBankReady;
extern u16 g_Input1, g_PageFlags;
extern u8 g_FileOpen, g_DeferBodyRead, g_GuideMasterVolume;
extern s16 g_GuideAudioState, g_GuideSequence;
extern s32 g_CursorTicks;
extern u8 g_AlternateBody[], g_DataAnims[];

void GuideDrawChosenFrame(GuideListEntry* entry, GuideAnim* anim) {
    anim->setFrame(anim, g_PageFlags);
    anim->brightness = 128;
}

void GuideDrawMainMenuEntry(GuideListEntry* entry, GuideAnim* anim) {
    if (g_PageFlags == entry->selection) {
        anim->setFrame(anim, g_PageFlags);
        anim->brightness = 128;
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

void GuideTransferMainMenuBank(void) {
    if (g_GuideAudioState != 0) {
        GuideTransferBank(&g_MainMenuBank);
    }
}

void GuidePrepareMainMenu(GuidePage* page, s32 state) {
    if (state == -1) {
        if (GuidePreviousPage() != &g_TitlePage) {
            g_OnMonsterBankReady = GuideTransferMainMenuBank;
        } else {
            g_PageFlags = MENU_MAP;
        }
        switch (g_FileOpen) {
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        case 0:
        default:
            GuideOpenArchive("NPK_MAIN.NPK");
            GuideSeekFile(0);
            GuideReadFileSync(0x1C040, g_AlternateBody);
            break;
        }
        GuideCloseFile();
        GuideReadWholeFile("FFANM.APK", g_DataAnims);
        g_FadeWipe.before = NULL;
        g_LoadWipe.before = NULL;
        g_FileOpen = 3;
        if (g_GuideAudioState != 0) {
            GuideOpenArchive("NPK_MAIN.NPK");
            g_DeferBodyRead = 1;
            GuideBeginBank(&g_MainMenuBank);
        }
    }
}

void GuideEnterMainMenu(GuidePage* page, s32 state) {
    GuideInitCursor(&g_MainMenuCursor, 1, 256, 120, 32, 24, 3, 16);
    GuideSetCursorPoints(&g_MainMenuCursor, g_MainMenuPoints, 3);
    GuideSetCursorStep(&g_MainMenuCursor, 32, 24);
    GuideUpdateCursor(&g_MainMenuCursor, g_PageFlags);
    if (state == -1) {
        if (g_GuideAudioState != 0) {
            GuideReadBank(&g_MainMenuBank);
        }
    } else {
        if (g_GuideAudioState != 0) {
            GuideFinishBank(&g_MainMenuBank, 4, 32, 32);
            g_DeferBodyRead = 0;
            g_GuideAudioState = 0;
        }
        GuidePlaySequence(g_GuideSequence, g_GuideMasterVolume, g_GuideMasterVolume);
        GuideCloseIfOpen();
        g_ZoomWipe.before = NULL;
        g_BlendWipe.before = NULL;
        g_FadeWipe.before = NULL;
        g_LoadWipe.before = NULL;
        g_OnMonsterBankReady = NULL;
    }
    g_MainMenuDelay = 4;
}

void GuideUpdateMainMenu(GuidePage* page) {
    s16 volume;

    if (g_MainMenuDelay != 0) {
        g_MainMenuDelay--;
    } else {
        GuidePollCursor(&g_MainMenuCursor, 1);
    }
    FntPrint("~c080");
    FntPrint("MOUSE Cx=%d Cy=%d\n", g_MainMenuCursor.x, g_MainMenuCursor.y);
    FntPrint("MOUSE Crx=%d Cry=%d\n", g_MainMenuCursor.bounds.x, g_MainMenuCursor.bounds.y);
    FntPrint("MOUSE Crw=%d Crh=%d\n", g_MainMenuCursor.bounds.w, g_MainMenuCursor.bounds.h);
    FntPrint("TGPAD1=%X\n", g_Input1);
    FntPrint("~c666");
    FntPrint("CWC=%d\n", g_CursorTicks);
    if (g_FileOpen == 0) {
        switch (g_PageFlags) {
        case MENU_MAP:
            GuideOpenArchive("NPK_WM.NPK");
            GuideSeekFile(0);
            GuideReadFile(0xA6BF, g_AlternateBody);
            g_FileOpen = 1;
            break;
        case MENU_DATA:
            GuideOpenArchive("NPK_DF.NPK");
            GuideSeekFile(0);
            GuideReadFile(0x19BB8, g_AlternateBody);
            g_FileOpen = 1;
            break;
        case MENU_MAKING:
            GuideOpenArchive("NPK_MAKE.NPK");
            GuideSeekFile(0);
            GuideReadFile(0x21A1A, g_AlternateBody);
            g_FileOpen = 1;
            break;
        }
    }
    if (g_MainMenuWait != 0) {
        g_MainMenuWait++;
        volume = 64 - g_MainMenuWait * 6;
        SsSeqSetVol(g_GuideSequence, volume, volume);
        if (g_MainMenuWait >= 9) {
            g_MainMenuWait = 0;
            GuidePlayProgram11();
            switch (g_PageFlags) {
            case MENU_MAP:
                SsSeqStop(g_GuideSequence);
                GuideRequestPage(&g_WorldMapPage);
                break;
            case MENU_DATA:
                SsSeqStop(g_GuideSequence);
                GuideRequestPage(&g_DataMenuPage);
                break;
            case MENU_MAKING:
                SsSeqStop(g_GuideSequence);
                GuideRequestPage(&g_MakingMenuPage);
                break;
            }
        }
    } else if (g_Input1 & 0x4000 && g_PageFlags < MENU_MAKING) {
        GuidePlayProgram10();
        g_PageFlags++;
        GuideCloseIfOpen();
    } else if (g_Input1 & 0x1000 && g_PageFlags != MENU_MAP) {
        GuidePlayProgram10();
        g_PageFlags--;
        GuideCloseIfOpen();
    } else if (g_Input1 & 0x40) {
        GuidePlayProgram13();
        GuideRequestPage(&g_TitlePage);
    } else if (g_Input1 & 0x8A0) {
        g_MainMenuWait = 1;
    }
    GuideUpdateCursor(&g_MainMenuCursor, g_PageFlags);
}
