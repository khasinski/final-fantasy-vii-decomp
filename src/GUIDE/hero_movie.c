//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "detail_movie.h"

RECT g_MovieScreen = {0, 0, 960, 480};
s32 g_HeroCursor;
extern GuideMovie g_HeroMovie;
extern GuideArchiveEntry g_HeroEntries[];
extern char g_HeroArchiveName[];

// Only the first nine entries have a movie. Entry 9 still allows the user to turn the page.
void GuideUpdateHeroDetail(void) {
    RECT screen = g_MovieScreen;
    // Pairs of start and end positions in the STR file.
    s32 clips[] = {1, 375, 705, 1200, 390, 690, 1500, 1830, 1215, 1485, 2470, 2725, 1845, 2115, 2130, 2445, 2710, 3430};

    g_MonsterPad = g_Input1;
    if (GuideInputType(0) == 1) {
        g_PageFlags = 1;
        GuideEnableCursor(g_Cursor, 1);
    } else {
        g_PageFlags = 0;
    }
    switch (g_DetailState) {
    case 0:
        if (g_Input1 == 0x10) {
            g_DetailState = 99;
            g_DetailAction = 0;
        }
        if ((g_Input1 == 0x800 || ((g_Input1 & 0x8A0) && GuideHitTestHeroToggle())) && g_HeroCursor != 9) {
            g_DetailState = 64;
            g_DetailAction = 0;
            break;
        }
        if (g_Input1 & 0x8A0) {
            if (g_Cursor[0].x >= 466 && ((g_Cursor[0].x <= 474) & (g_Cursor[0].y >= 206)) &&
                ((g_Cursor[0].y <= 216) & !g_DetailHidden) && !g_MonsterPad) {
                g_DetailState = 99;
                g_DetailAction = 1;
                break;
            }
            if (g_DetailHidden != 0) {
                g_DetailState = 99;
                g_DetailAction = 2;
            } else {
                if (g_DetailPage < 1) {
                    g_DetailPage++;
                } else {
                    g_DetailPage = 0;
                }
                g_DetailState = 99;
                g_DetailAction = 3;
            }
        } else if (g_Input1 & 0x40) {
            GuideCloseWindow(&g_Window3);
            GuideCloseWindow(&g_Window4);
            GuideFreeSprite(g_Sprites[3]);
            GuideShowSprite(g_Sprites[0]);
            GuideShowSprite(g_Sprites[1]);
            GuideShowSprite(g_Sprites[2]);
            GuideShowSprite(g_Sprites[4]);
            GuidePlayProgram13();
            g_Cursor[0].x = g_PrevCursorX;
            g_Cursor[0].y = g_PrevCursorY;
            GuideCloseIfOpen();
            GuideGoBack();
            GuideSetTriggerMask(0x40);
        }
        break;
    case 64:
        // Stop the sequence for playback, then reload the image and restore the current text page.
        if (g_MonsterDetailWait == 8 || GuideInputType(0) == 4) {
            GuideSuspendSource();
            GuideStopSequence(g_GuideSequence);
            g_HeroMovie.start = clips[g_HeroCursor * 2];
            g_HeroMovie.end = clips[g_HeroCursor * 2 + 1];
            ClearImage(&screen, 0, 0, 0);
            DrawSync(0);
            GuidePlayMovie(&g_HeroMovie, 64, 0, 8, 320, 224, 0, 0, 1, 1);
            ClearImage(&screen, 0, 0, 0);
            DrawSync(0);
            GuidePlaySequence(g_GuideSequence, 98, 98);
            GuideResumeSource();
            GuideReadWholeFile(g_RandomBgPath, g_AlternateBody);
            GuideOpenArchive(g_HeroArchiveName);
            GuideSeekFile(g_HeroEntries[g_HeroCursor].offset);
            GuideReadArchiveSync(g_PreviewBuf, g_HeroEntries[g_HeroCursor].size);
            GuideCloseFile();
            GuideLoadTimSync((u_long*)g_PreviewBuf, 512, 0, 0, 480);
            GuideFormatHeroDetail(g_DetailPage);
            g_DetailState = g_DetailAction;
            g_MonsterDetailWait = 0;
        } else {
            g_MonsterDetailWait++;
        }
        break;
    case 99:
        if (g_MonsterDetailWait == 8 || GuideInputType(0) == 4) {
            switch (g_DetailAction) {
            case 0:
                g_DetailHidden ^= 1;
                break;
            case 1:
                g_DetailHidden = 1;
                break;
            case 2:
                g_DetailHidden = 0;
                break;
            case 3:
                GuideFormatHeroDetail(g_DetailPage);
                break;
            }
            g_DetailState = 0;
            g_MonsterDetailWait = 0;
            GuidePlayProgram11();
        } else {
            g_MonsterDetailWait++;
        }
        break;
    }
    GuideUpdateWindow(&g_Window3);
    GuideUpdateWindow(&g_Window4);
}
