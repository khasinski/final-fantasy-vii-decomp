//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "map.h"
#include "audio.h"
#include "file.h"

// The map of a town. Its areas lead to other maps, pictures, monsters, people and vehicles.

#define PAGE_NONE 100
#define PAGE_NOTE 200
#define FIRST_THUMBNAIL_ENTRY 13
#define FIRST_THUMBNAIL_IMAGE 3
#define AREA_X(area) ((g_MapAreas[area].x0 + g_MapAreas[area].x1) / 2)
#define AREA_Y(area) ((g_MapAreas[area].y0 + g_MapAreas[area].y1) / 2)

s32 g_TownChoiceCount = 23;
s32 g_TownNameOpen = 0;
s32 g_TownNameArea = -1;

s32 g_TownNameSprite;
s32 g_TownImageCount;
s32 g_TownEntryCount;

extern GuideMap g_TownMap;
extern GuideMap g_TownTable[];
extern GuideMapArea g_MapAreas[];
extern GuideTownChoice g_TownChoices[];
extern GuideListEntry g_TownEntries[];
extern GuidePageImage g_TownImages[];
extern u8 g_TownThumbnails[];
extern GuideSpriteSpec g_TownNameSpec;
extern GuideCursor g_TownCursor;
extern GuideList g_RideHelpList;
extern char g_RideText[];
extern GuideWindow g_PrimaryWindow;
extern s32 g_MapTown, g_SelectedTown, g_PreviousTown, g_TownExit;
extern u8 g_MapDelay;
extern s32 g_MonsterClass, g_MonsterIndex;
extern s16 g_Ride;
extern GuidePage g_MakingBookmarkPage, g_TownPage, g_FloorPage, g_TownGalleryPage, g_TownMonsterPage, g_PeoplePage,
    g_RidePage;
extern GuidePageLink g_TownBackLink, g_TownOpenLink, g_TownZoomLink, g_TownDetailLink;
extern RECT g_ZoomRect;
extern s16 g_ZoomX, g_ZoomY, g_ZoomWidth, g_ZoomHeight;
extern u16 g_Input1, g_PageFlags;
extern s32 g_CursorTicks;
extern u8 g_FileOpen;
extern GuideTransitionOps g_ZoomWipe, g_BlendWipe, g_LoadWipe, g_FadeWipe;
extern u8 g_AlternateBody[], g_BankBody[];

void GuideMonsterFile(char* name, s32* offset, s32* size);

void GuideShowTownName(s32 area) {
    char text[304];
    s32 width, length, lineWidth, right, height;
    s32 x, y;

    strcpy(text, g_RideText);
    length = strlen(strtok(text, "\n"));
    height = 2;
    width = length * 8 + 16;
    while (length) {
        length = strlen(strtok(NULL, "\n"));
        lineWidth = length * 8 + 16;
        height += 14;
        if (width < lineWidth) {
            width = lineWidth;
        }
    }
    x = g_MapAreas[area].x1 + 32;
    y = g_MapAreas[area].y0 - 10;
    right = width + 16;
    if (x + right > 512) {
        x = g_MapAreas[area].x1 - (width + 16);
    }
    if (y < 32) {
        y = g_MapAreas[area].y0 + 22;
    }
    g_RideHelpList.x = x + 8;
    g_RideHelpList.y = y + 2;
    GuideOpenWindow(&g_PrimaryWindow, &g_RideHelpList);
    GuideSetSpriteRect(g_TownNameSprite, x, y, width, height);
    GuideShowSprite(g_TownNameSprite);
    g_TownNameArea = area;
    g_TownNameOpen = 1;
}

void GuideHideTownName(void) {
    GuideHideSprite(g_TownNameSprite);
    GuideResetWindow(&g_PrimaryWindow);
    GuideCloseWindow(&g_PrimaryWindow);
    g_TownNameOpen = 0;
}

void GuidePrepareTown(GuidePage* page, s32 state) {
    RECT rect;
    TIM_IMAGE image;
    s32 i;

    if (state == -1) {
        g_TownImageCount = FIRST_THUMBNAIL_IMAGE;
        g_TownEntryCount = FIRST_THUMBNAIL_ENTRY;
        g_TownMap = g_TownTable[g_SelectedTown];
        g_TownTable[g_SelectedTown].marks &= 0xF;
        switch (g_FileOpen) {
        case 1:
            break;
        case 2:
            break;
        case 0:
        default:
            GuideOpenArchive("TOWN\\FF_TTOWN.NPK");
            GuideSeekFile(g_TownMap.offset + g_TownMap.subOffset);
            GuideBeginPackedRead(g_AlternateBody);
            break;
        }
        GuideCopyMapAreas(&g_TownMap, g_MapAreas);
        GuideSetTriggerMask(0);
        GuideWaitRead(0);
        GuideEndPackedRead(g_AlternateBody);
        g_FileOpen = 3;
    }
    OpenTIM((u_long*)g_AlternateBody);
    ReadTIM(&image);
    rect.x = 512;
    rect.y = 0;
    rect.w = 512;
    rect.h = 240;
    LoadImage(&rect, image.paddr);
    if (state == -1) {
        page->images[1].clutX = -1;
        if (g_TownMap.thumbnailSize) {
            GuideSeekFile(g_TownMap.offset + g_TownMap.thumbnailOffset);
            GuideReadFileSync(g_TownMap.thumbnailSize, g_TownThumbnails);
            GuideSeekFile(g_TownMap.offset + g_TownMap.pictureOffset);
            GuideReadFile(g_TownMap.pictureSize, g_BankBody);
            for (i = 0; i < g_TownMap.count; i++) {
                if (g_MapAreas[i].kind == AREA_THUMBNAIL) {
                    g_TownEntries[g_TownEntryCount].index = g_MapAreas[i].town;
                    g_TownEntries[g_TownEntryCount].selection = g_MapAreas[i].town + 1;
                    g_TownEntries[g_TownEntryCount].x = g_MapAreas[i].x0 + (g_MapAreas[i].x1 - g_MapAreas[i].x0) / 2;
                    g_TownEntries[g_TownEntryCount++].y = g_MapAreas[i].y0 + (g_MapAreas[i].y1 - g_MapAreas[i].y0) / 2;
                    g_TownImages[g_TownImageCount++].index = g_MapAreas[i].town;
                }
            }
            g_TownImageCount = FIRST_THUMBNAIL_IMAGE;
            GuideWaitRead(0);
        }
        page->count = g_TownEntryCount;
        page->imageCount = g_TownImageCount;
        GuideCloseFile();
    }
    DrawSync(0);
}

s32 g_TownArea = 0;
RECT g_TownBounds = {8, 14, 464, 216};

#define CREATE_NAME_SPRITE(kind)                                                                                       \
    g_TownNameSprite = 0;                                                                                              \
    memset(&g_TownNameSpec, 0, sizeof(g_TownNameSpec));                                                                \
    g_TownNameSpec.flags = kind;                                                                                       \
    g_TownNameSpec.style = 4;                                                                                          \
    g_TownNameSprite = GuideCreateSprite(&g_TownNameSpec);                                                             \
    GuideSetSpriteColor(g_TownNameSprite, 0, 0, 255, 8);                                                               \
    GuideSetSpriteSecondaryColor(g_TownNameSprite, 191, 191, 191)

void GuideEnterTown(GuidePage* page, s32 state) {
    RECT bounds = g_TownBounds;
    s32 i, skip;

    g_PageFlags = PAGE_NONE;
    g_RideText[0] = 0;
    if (state == -1) {
        GuideInitSprites(6);
        CREATE_NAME_SPRITE(16);
        GuideHideSprite(g_TownNameSprite);
        GuideInitCursor(&g_TownCursor, 0, 256, 120, 32, 24, 3, 16);
        GuideSetCursorBounds(&g_TownCursor, bounds);
        skip = g_TownMap.marks >> 4;
        for (i = g_TownArea; i < g_TownMap.count; i++) {
            if (g_MapAreas[i].town == g_PreviousTown && g_MapAreas[i].kind == g_TownExit) {
                if (skip == 0) {
                    GuideSetCursorPos(&g_TownCursor, AREA_X(i), AREA_Y(i));
                    break;
                }
                skip--;
            }
        }
        g_TownExit = 0;
        g_PreviousTown = g_SelectedTown;
    } else {
        g_TownNameArea = -1;
        GuideCloseIfOpen();
        g_BlendWipe.before = GuidePlayMapBlend;
        g_TownArea = 0;
        g_FadeWipe.before = GuidePlayMapFade;
    }
    g_TownNameOpen = 0;
    g_MapDelay = 2;
}

s32 g_MapSelected = 0;
s32 g_TownWait = 0;

// The page that follows returns to the town whose map this is.
#define FIND_THIS_TOWN                                                                                                 \
    for (i = 0; i < g_TownMap.count; i++) {                                                                            \
        if (g_MapAreas[i].kind == AREA_HERE) {                                                                         \
            g_SelectedTown = g_MapAreas[i].town;                                                                       \
        }                                                                                                              \
    }

#define REMEMBER_AREA                                                                                                  \
    g_TownArea = g_MapSelected;                                                                                        \
    g_PreviousTown = g_MapAreas[g_MapSelected].town;                                                                   \
    g_TownExit = g_MapAreas[g_MapSelected].kind

#define OPEN_FLOORS                                                                                                    \
    GuideCloseIfOpen();                                                                                                \
    GuidePlayMapFade();                                                                                                \
    FIND_THIS_TOWN                                                                                                     \
    g_PreviousTown = g_TownChoiceCount = g_MapAreas[g_MapSelected].town;                                                    \
    for (i = 0; i < g_TownChoiceCount; i++) {                                                                               \
        g_TownChoices[i].kind = ((GuideTownChoice*)g_MapAreas[g_MapSelected].name)[i].kind;                                      \
        g_TownChoices[i].list = ((GuideTownChoice*)g_MapAreas[g_MapSelected].name)[i].list;                                            \
        g_TownChoices[i].index = ((GuideTownChoice*)g_MapAreas[g_MapSelected].name)[i].index;                                            \
    }                                                                                                                  \
    g_PageFlags = 1;                                                                                                   \
    GuideRequestPage(&g_FloorPage)

#define SHOW_AREA_NAME                                                                                                 \
    strcpy(g_RideText, g_MapAreas[g_MapSelected].name);                                                                \
    GuideShowTownName(g_MapSelected)

void GuideUpdateTown(GuidePage* page) {
    GuideMap town;
    char file[64];
    s32 offset, size;
    s32 i, number, first, width, height;

    if (g_TownWait && g_PageFlags == PAGE_NONE) {
        g_TownWait++;
        if (g_TownWait <= 8) {
            return;
        }
        g_TownWait = 0;
        switch (g_MapAreas[g_MapSelected].kind) {
        case AREA_BACK:
            g_LoadWipe.before = GuidePlayMapCancel;
            g_MapTown = g_MapAreas[g_MapSelected].town;
            GuidePlayMapCancel();
            GuideRequestPage(&g_MakingBookmarkPage);
            GuideSetPageLink(&g_TownBackLink);
            return;
        case AREA_WORLD:
            g_FadeWipe.before = GuidePlayMapCancel;
            g_MapTown = g_MapAreas[g_MapSelected].town;
            GuideGoBack();
            return;
        case AREA_HERE:
        case AREA_NOTE:
            if (g_TownNameOpen) {
                GuideHideTownName();
                return;
            }
            strcpy(g_RideText, g_MapAreas[g_MapSelected].name);
            g_RideHelpList.x = 68;
            g_RideHelpList.y = 30;
            width = g_RideHelpList.columns * 8 + 16;
            GuideOpenWindow(&g_PrimaryWindow, &g_RideHelpList);
            GuideUpdateWindow(&g_PrimaryWindow);
            height = (g_RideHelpList.cursor.lastRow + 1) * 14 + 4;
            GuideFreeSprite(g_TownNameSprite);
            CREATE_NAME_SPRITE(400);
            GuideSetSpriteRect(g_TownNameSprite, 60, 28, width, height);
            g_TownNameOpen = 1;
            g_TownNameArea = g_MapSelected;
            g_PageFlags = PAGE_NOTE;
            break;
        case AREA_THUMBNAIL:
            GuidePlayMapProgram11();
            g_PageFlags = g_MapAreas[g_MapSelected].town + 1;
            for (i = 0; i < 12; i++) {
                if (g_TownImages[i + g_TownImageCount].index == g_MapAreas[g_MapSelected].town) {
                    GuideLoadPageImage(&page->images[i + g_TownImageCount]);
                    i = 12;
                }
            }
            return;
        case AREA_FLOORS_BEHIND:
            g_MapSelected++;
            g_TownArea = g_MapSelected;
            g_TownExit = g_MapAreas[g_MapSelected].kind;
        case AREA_FLOORS:
            OPEN_FLOORS;
            return;
        case AREA_LIFT_OUTSIDE:
        case AREA_LIFT:
            OPEN_FLOORS;
            return;
        }
        if (g_TownNameOpen && g_TownNameArea != g_MapSelected) {
            GuideHideTownName();
        }
        if (g_TownNameOpen) {
            switch (g_MapAreas[g_MapSelected].kind) {
            case AREA_LEAVE:
                g_MapTown = g_MapAreas[g_MapSelected].town;
                GuideGoBack();
                break;
            case AREA_PART:
                g_SelectedTown = g_MapAreas[g_MapSelected].town;
                number = 0;
                for (i = 0; i < g_TownMap.count; i++) {
                    if (g_MapAreas[i].kind == AREA_PART) {
                        if (i == g_MapSelected) {
                            break;
                        }
                        number++;
                    }
                }
                g_TownTable[g_SelectedTown].marks |= number << 4;
            case AREA_TOWN:
                g_SelectedTown = g_MapAreas[g_MapSelected].town;
                GuideRequestPage(&g_TownPage);
                GuideSetPageLink(&g_TownOpenLink);
                break;
            case AREA_GALLERY:
                FIND_THIS_TOWN
                REMEMBER_AREA;
                g_ZoomWipe.before = GuidePlayMapZoom;
                g_ZoomX = AREA_X(g_MapSelected);
                g_ZoomY = AREA_Y(g_MapSelected);
                g_ZoomWidth = 0;
                g_ZoomHeight = 0;
                g_ZoomRect.x = 0;
                g_ZoomRect.y = 0;
                g_ZoomRect.w = 512;
                g_ZoomRect.h = 240;
                GuideSetPageLink(&g_TownZoomLink);
                GuideRequestPage(&g_TownGalleryPage);
                break;
            case 0x70:
            case 0x71:
            case 0x72:
            case 0x73:
            case 0x74:
            case 0x170:
            case 0x171:
            case 0x172:
            case 0x173:
            case 0x174:
                FIND_THIS_TOWN
                REMEMBER_AREA;
                GuideRequestPage(&g_TownMonsterPage);
                GuideSetPageLink(&g_TownDetailLink);
                break;
            case 0x60:
            case 0x61:
            case 0x62:
            case 0x64:
            case 0x160:
            case 0x161:
            case 0x162:
            case 0x164:
                FIND_THIS_TOWN
                REMEMBER_AREA;
                GuideRequestPage(&g_TownMonsterPage);
                GuideSetPageLink(&g_TownDetailLink);
                break;
            case AREA_PEOPLE:
                FIND_THIS_TOWN
                REMEMBER_AREA;
                g_PeoplePage.selection = g_MapAreas[g_MapSelected].town;
                GuideCloseIfOpen();
                GuideRequestPage(&g_PeoplePage);
                GuideSetPageLink(&g_TownDetailLink);
                break;
            case AREA_RIDE:
                FIND_THIS_TOWN
                REMEMBER_AREA;
                g_Ride = g_MapAreas[g_MapSelected].town;
                GuideCloseIfOpen();
                GuideRequestPage(&g_RidePage);
                GuideSetPageLink(&g_TownDetailLink);
                break;
            case AREA_FLOORS:
            case AREA_FLOORS_BEHIND:
            case AREA_LIFT_OUTSIDE:
            case AREA_LIFT:
                break;
            }
        } else {
            SHOW_AREA_NAME;
        }
        return;
    }
    if (g_MapDelay == 0) {
        GuidePollCursor(&g_TownCursor, 1);
    } else {
        g_MapDelay--;
    }
    if (g_PageFlags != PAGE_NONE) {
        if (g_Input1 & 0x60) {
            GuidePlayMapCancel();
            if (g_TownNameOpen) {
                if (g_PageFlags == PAGE_NOTE) {
                    GuideFreeSprite(g_TownNameSprite);
                    CREATE_NAME_SPRITE(16);
                }
                GuideHideTownName();
            }
            g_PageFlags = PAGE_NONE;
            GuideSetCursorPos(&g_TownCursor, AREA_X(g_SelectedTown), AREA_Y(g_SelectedTown));
        }
        return;
    }
    for (g_MapSelected = 0; g_MapSelected < g_TownMap.count; g_MapSelected++) {
        if (g_MapAreas[g_MapSelected].x0 <= g_TownCursor.x && g_MapAreas[g_MapSelected].x1 >= g_TownCursor.x &&
            g_MapAreas[g_MapSelected].y0 <= g_TownCursor.y && g_MapAreas[g_MapSelected].y1 >= g_TownCursor.y) {
            g_SelectedTown = g_MapSelected;
            g_TownExit = g_MapAreas[g_MapSelected].kind;
            break;
        }
    }
    if (g_MapSelected < g_TownMap.count) {
        if (g_Input1 & 0x8A0) {
            GuidePlayMapAccept();
            g_TownWait = 1;
            if (g_FileOpen != 3) {
                switch (g_MapAreas[g_MapSelected].kind) {
                case AREA_BACK:
                    GuideCloseIfOpen();
                    GuideOpenArchive("NPK_MAIN.NPK");
                    GuideSeekFile(0);
                    GuideReadFileSync(0x1C040, g_AlternateBody);
                    g_FileOpen = 1;
                    break;
                case AREA_WORLD:
                    GuideCloseIfOpen();
                    GuideOpenArchive("NPK_WM.NPK");
                    GuideSeekFile(0);
                    GuideReadFile(0xA6BF, g_AlternateBody);
                    g_FileOpen = 1;
                    break;
                }
            }
        } else {
            if (g_TownNameOpen && g_TownNameArea != g_MapSelected) {
                GuideHideTownName();
                GuideCloseIfOpen();
            }
            first = 0;
            switch (g_MapAreas[g_MapSelected].kind) {
            case AREA_LEAVE:
                if (!g_TownNameOpen) {
                    SHOW_AREA_NAME;
                    if (g_FileOpen != 3) {
                        GuideCloseIfOpen();
                        GuideOpenArchive("NPK_WM.NPK");
                        GuideSeekFile(0);
                        GuideReadFile(0xA6BF, g_AlternateBody);
                        g_FileOpen = 1;
                    }
                }
                break;
            case AREA_TOWN:
            case AREA_PART:
            case AREA_GALLERY:
                if (!g_TownNameOpen) {
                    SHOW_AREA_NAME;
                    if (g_FileOpen != 3) {
                        GuideCloseIfOpen();
                        town = g_TownTable[g_MapAreas[g_MapSelected].town];
                        GuideOpenArchive("TOWN\\FF_TTOWN.NPK");
                        GuideSeekFile(town.offset + town.subOffset);
                        GuideBeginPackedRead(g_AlternateBody);
                        g_FileOpen = 1;
                    }
                }
                break;
            case AREA_LIFT_OUTSIDE:
                if (!g_TownNameOpen) {
                    strcpy(g_RideText, "外観エレベーター");
                    GuideShowTownName(g_MapSelected);
                }
                break;
            case AREA_LIFT:
                if (!g_TownNameOpen) {
                    strcpy(g_RideText, "エレベーター");
                    GuideShowTownName(g_MapSelected);
                }
                break;
            // The monsters of a class are numbered after those of the kinds before it.
            case 0x60:
            case 0x61:
            case 0x62:
            case 0x64:
            case 0x74:
            case 0x160:
            case 0x161:
            case 0x162:
            case 0x164:
            case 0x174:
                first += 16;
            case 0x73:
            case 0x173:
                first += 14;
            case 0x72:
            case 0x172:
                first += 13;
            case 0x71:
            case 0x171:
                first += 22;
            case 0x70:
            case 0x170:
                if (!g_TownNameOpen) {
                    SHOW_AREA_NAME;
                    if (g_FileOpen != 3) {
                        GuideCloseIfOpen();
                        if ((g_MapAreas[g_MapSelected].kind & 0xF0) == 0x60) {
                            g_MonsterClass = g_MapAreas[g_MapSelected].kind & 0xF;
                            g_MonsterIndex = g_MapAreas[g_MapSelected].town;
                        } else {
                            g_MonsterClass = 3;
                            g_MonsterIndex = g_MapAreas[g_MapSelected].town + first;
                        }
                        GuideMonsterFile(file, &offset, &size);
                        GuideOpenArchive(file);
                        GuideSeekFile(offset);
                        GuideReadArchive(g_AlternateBody, size);
                        g_FileOpen = 1;
                    }
                }
                break;
            case AREA_FLOORS_BEHIND:
                if (!g_TownNameOpen) {
                    SHOW_AREA_NAME;
                }
                break;
            case AREA_PEOPLE:
                if (!g_TownNameOpen) {
                    SHOW_AREA_NAME;
                }
                break;
            case AREA_RIDE:
                if (!g_TownNameOpen) {
                    SHOW_AREA_NAME;
                }
                break;
            case AREA_SAVE_POINT:
                if (!g_TownNameOpen) {
                    strcpy(g_RideText, "セーブポイント");
                    GuideShowTownName(g_MapSelected);
                }
                break;
            }
        }
    } else {
        if (g_Input1 & 0x8A0 && g_CursorTicks == 0) {
            GuidePlayMapAccept();
        }
        if (g_TownNameOpen == 1) {
            GuideHideTownName();
            GuideCloseIfOpen();
        }
    }
    GuideUpdateWindow(&g_PrimaryWindow);
}

void GuideDrawTown(GuidePage* page) {
    if (!(g_TownNameSpec.flags & 0x100) || GuideSpriteState(g_TownNameSprite) != 1) {
        GuideDrawWindow(&g_PrimaryWindow);
    }
    GuideDrawSprites();
}

void GuideLeaveTown(GuidePage* page) {
    if (g_TownNameOpen) {
        GuideFreeAllSprites();
        GuideResetWindow(&g_PrimaryWindow);
        GuideCloseWindow(&g_PrimaryWindow);
        g_TownNameSprite = 0;
        g_TownNameOpen = 0;
        g_TownNameArea = -1;
    }
    g_TownEntryCount = FIRST_THUMBNAIL_ENTRY;
    g_TownImageCount = FIRST_THUMBNAIL_IMAGE;
    page->count = g_TownEntryCount;
    page->imageCount = g_TownImageCount;
    GuideSetTriggerMask(0x40);
}
