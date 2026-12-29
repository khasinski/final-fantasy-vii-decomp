//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "detail_movie.h"

s32 g_SublistCursor;
extern GuideMovie g_SummonMovie;
extern GuideArchiveEntry g_SublistEntries[];
extern char g_SublistArchives[][32];

// Each archive holds nine images. Both archives share a single table of movie ranges.
void GuideUpdateSummonDetail(void) {
    RECT screen = g_MovieScreen;
    // Pairs of start and end positions in the STR file.
    s32 clips[] = {1,    165,  180,  315,  570,  840,  330,  555,  855,  1140, 1155, 1380,
                   1395, 1695, 1710, 2145, 2160, 2445, 2460, 2850, 2865, 3240, 3525, 3855,
                   3255, 3510, 3870, 4470, 4485, 4980, 4995, 5430, 5445, 6255, 6270, 7440};
    s32 group;

    g_MonsterPad = g_Input1;
    if (GuideInputType(0) == 1) {
        g_PageFlags = 1;
        GuideEnableCursor(g_Cursor, 1);
    } else {
        g_PageFlags = 0;
        g_Cursor[0].x = 0;
        g_Cursor[0].y = 0;
    }
    switch (g_DetailState) {
    case 0:
        if (g_Input1 & 0x40) {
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
            break;
        }
        if (g_Input1 == 0x800 || ((g_Input1 & 0x8A0) && GuideHitTestHeroToggle())) {
            g_DetailState = 64;
            g_DetailAction = 0;
            break;
        }
        if (g_Input1 == 0x10) {
            g_DetailState = 99;
            g_DetailAction = 0;
        }
        if (g_Input1 & 0x8A0) {
            if ((u16)g_Cursor[0].x >= 466 && (u16)g_Cursor[0].x <= 474 && (u16)g_Cursor[0].y >= 206 &&
                (u16)g_Cursor[0].y <= 216) {
                if (g_DetailHidden != 0) {
                    g_DetailState = 99;
                    g_DetailAction = 2;
                    break;
                }
                if (g_MonsterPad == 0) {
                    g_DetailState = 99;
                    g_DetailAction = 1;
                    break;
                }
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
        }
        break;
    case 64:
        // Stop the sequence for playback, then reload the image and restore the current text page.
        if (g_MonsterDetailWait == 8 || GuideInputType(0) == 4) {
            GuideSuspendSource();
            GuideStopSequence(g_GuideSequence);
            g_SummonMovie.start = clips[g_SublistCursor * 2];
            g_SummonMovie.end = clips[g_SublistCursor * 2 + 1];
            ClearImage(&screen, 0, 0, 0);
            DrawSync(0);
            GuidePlayMovie(&g_SummonMovie, 64, 0, 8, 320, 224, 0, 0, 1, 1);
            ClearImage(&screen, 0, 0, 0);
            DrawSync(0);
            GuidePlaySequence(g_GuideSequence, 98, 98);
            GuideResumeSource();
            group = g_SublistCursor / 9;
            GuideReadWholeFile(g_RandomBgPath, g_AlternateBody);
            GuideOpenArchive(g_SublistArchives[group]);
            GuideSeekFile(g_SublistEntries[g_SublistCursor].offset);
            GuideReadArchiveSync(g_PreviewBuf, g_SublistEntries[g_SublistCursor].size);
            GuideCloseFile();
            GuideLoadTimSync((u_long*)g_PreviewBuf, 512, 0, 0, 480);
            GuideFormatSummonDetail(g_DetailPage);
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
                GuideFormatSummonDetail(g_DetailPage);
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
