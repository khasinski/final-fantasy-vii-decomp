//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "map.h"
#include "audio.h"
#include "file.h"

// The map of the world. The Highwind flies over it, and it is an area as well.

#define SPRITE_NO_ROTATION 0x08000000
#define MAP_COLORS 8
#define PAGE_NONE 100
#define ONE 4096 // the scale 1

typedef struct {
    s16 x, y, w, h;
    s16 speed;
} GuideAirship;

s32 g_MapNameOpen = 0;
s32 g_MapNameArea = -1;
RECT g_MapGlowRect = {480, 480, 16, 1};
RECT g_MapSeaRect = {0, 480, 16, 1};
s32 g_MapBack = 0;
s32 g_MapArea = 0;
s32 g_MapWait = 0;

s32 g_MapNameSprite;
u8 g_MapDelay;
s32 g_PictureX0, g_PictureY0;
s32 g_PictureX1, g_PictureY1;

extern GuideMap g_WorldMap, g_TownMap;
extern GuidePageImage g_WorldMapImages[];
extern GuideMapArea g_MapAreas[];
extern GuideCursorPoint g_MapPoints[];
extern GuideAirship g_Airship;
extern GuideAudioFiles g_MapBank;
extern u16 g_MapGlowColors[4][8];
extern GsBG g_MapBackground;
extern GuideSprite g_MapSprites[4];
extern u16 g_MapGlow[], g_MapSea[];
extern GuideSpriteSpec g_MapNameSpec;
extern GuideCursor g_MapCursor;
extern GuideList g_MapNameList;
extern char g_RideText[];
extern GuideWindow g_PrimaryWindow;
extern GuideMap g_TownTable[];
extern s32 g_MapTown;
extern s32 g_SelectedTown, g_PreviousTown, g_TownExit;
extern GuidePage g_TownPage, g_MakingBookmarkPage;
extern GuidePageLink g_MapZoomLink;
extern RECT g_ZoomRect;
extern s16 g_ZoomX, g_ZoomY, g_ZoomWidth, g_ZoomHeight;
extern u16 g_Input1, g_PageFlags, g_MaxDepth;
extern s32 g_CursorTicks;
extern u8 g_FileOpen, g_DeferBodyRead;
extern s16 g_GuideAudioState, g_GuideSequence, g_GuideVab;
extern GuideCallback g_OnMonsterBankReady;
extern GuideTransitionOps g_ZoomWipe, g_BlendWipe, g_FadeWipe;
extern u8 g_AlternateBody[];

void GuideInitMapBackground(void);
void GuideDrawAnimFast(GuideAnim* anim);
AnimPicture* GuideAnimPicture(GuideAnim* anim, s32 index);

void GuidePlayMapProgram15(void) { SsUtKeyOn(g_GuideVab, 15, 0, 60, 0, 127, 127); }

void GuidePlayMapProgram13(void) { SsUtKeyOn(g_GuideVab, 13, 0, 60, 0, 127, 127); }

void GuidePlayMapProgram10(void) { SsUtKeyOn(g_GuideVab, 10, 0, 60, 0, 127, 127); }

void GuidePlayMapProgram11(void) { SsUtKeyOn(g_GuideVab, 11, 0, 60, 0, 127, 127); }

void GuidePlayMapCancel(void) { SsUtKeyOn(g_GuideVab, 13, 0, 60, 0, 127, 127); }

void GuidePlayMapAccept(void) { SsUtKeyOn(g_GuideVab, 14, 0, 60, 0, 127, 127); }

void GuidePlayMapZoom(void) { SsUtKeyOn(g_GuideVab, 15, 0, 60, 0, 127, 127); }

void GuidePlayMapBlend(void) { SsUtKeyOn(g_GuideVab, 16, 0, 60, 0, 127, 127); }

void GuidePlayMapFade(void) { SsUtKeyOn(g_GuideVab, 17, 0, 60, 0, 127, 127); }

// The airship flies to the left. Each time it leaves the screen it returns at another height and speed.
void GuideMoveAirship(void) {
    s32 left = 0;

    g_Airship.x -= g_Airship.speed;
    if (g_Airship.x + g_Airship.w < 0) {
        left = 1;
        g_Airship.x = 512;
    }
    if (g_Airship.y + g_Airship.h < 0) {
        left = 1;
        g_Airship.y = 240;
    } else if (g_Airship.y > 240) {
        left = 1;
        g_Airship.y = -g_Airship.h;
    }
    if (left) {
        if (g_Airship.speed < 4) {
            g_Airship.speed += 3;
        } else {
            g_Airship.speed -= 2;
        }
        if (g_Airship.y > 120) {
            g_Airship.y -= g_Airship.speed * 17;
        } else {
            g_Airship.y += g_Airship.speed * 29;
        }
    }
    g_MapAreas[0].x0 = g_Airship.x;
    g_MapAreas[0].y0 = g_Airship.y;
    g_MapAreas[0].x1 = g_Airship.x + g_Airship.w;
    g_MapAreas[0].y1 = g_Airship.y + g_Airship.h;
    g_MapPoints[0].x = g_Airship.x + g_Airship.w / 2;
    g_MapPoints[0].y = g_Airship.y + g_Airship.h / 2;
}

void GuideUpdateAirshipEntry(GuideListEntry* entry, GuideAnim* anim) {
    if (entry->selection == 0 || g_PageFlags == entry->selection) {
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
        anim->move(anim, g_Airship.x, g_Airship.y);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

void GuideInitAirshipEntry(GuideListEntry* entry, GuideAnim* anim) { anim->draw = GuideDrawAnimFast; }

void GuideTransferMapBank(void) {
    if (g_GuideAudioState != 1) {
        GuideTransferBank(&g_MapBank);
    }
}

void GuidePrepareWorldMap(GuidePage* page, s32 state) {
    if (state == -1) {
        g_OnMonsterBankReady = GuideTransferMapBank;
        switch (g_FileOpen) {
        case 1:
            GuideWaitRead(0);
            break;
        case 2:
            break;
        case 0:
        default:
            GuideOpenArchive("NPK_WM.NPK");
            GuideSeekFile(0);
            GuideReadFileSync(0xA6BF, g_AlternateBody);
            break;
        }
        g_FileOpen = 3;
        g_WorldMapImages[0].index = g_WorldMap.subOffset;
        if (g_GuideAudioState != 1) {
            g_DeferBodyRead = 1;
            GuideBeginBank(&g_MapBank);
        } else {
            GuideCloseFile();
        }
    }
    GuideSetTriggerMask(0);
}

void GuideEnterWorldMap(GuidePage* page, s32 state) {
    RECT glow = g_MapGlowRect;
    RECT sea = g_MapSeaRect;
    s32 i;

    if (state == -1) {
        GuideInitSprites(6);
        memset(&g_MapNameSpec, 0, sizeof(g_MapNameSpec));
        g_MapNameSpec.flags = 16;
        g_MapNameSpec.style = 4;
        g_MapNameSprite = GuideCreateSprite(&g_MapNameSpec);
        GuideSetSpriteColor(g_MapNameSprite, 0, 0, 255, 8);
        GuideSetSpriteSecondaryColor(g_MapNameSprite, 191, 191, 191);
        GuideHideSprite(g_MapNameSprite);
        g_MapNameSprite = 0;
        g_RideText[0] = 0;
        GuideInitCursor(&g_MapCursor, 0, 256, 120, 32, 24, 3, 16);
        GuideCopyMapAreas(&g_WorldMap, g_MapAreas);
        if (GuidePreviousPage() == &g_MakingBookmarkPage) {
            g_MapTown = -1;
        }
        if (g_MapTown >= 0) {
            for (i = 0; i < g_WorldMap.count; i++) {
                if (g_MapAreas[i].town == g_MapTown) {
                    GuideSetCursorPos(&g_MapCursor, g_MapPoints[i].x, g_MapPoints[i].y);
                    break;
                }
            }
        }
        GuideInitMapBackground();
        for (i = 0; i < (page->width + 127) / 128; i++) {
            g_MapSprites[i].attribute = 0x71000040;
            g_MapSprites[i].x = i * 128 - page->width / 2;
            g_MapSprites[i].y = -page->height / 2;
            g_MapSprites[i].width = 128;
            g_MapSprites[i].height = 240;
            g_MapSprites[i].u = 0;
            g_MapSprites[i].v = 0;
            g_MapSprites[i].clutX = 256;
            g_MapSprites[i].clutY = 480;
            g_MapSprites[i].r = g_MapSprites[i].g = g_MapSprites[i].b = 128;
            g_MapSprites[i].tpage = page->width / 64 + i;
        }
        StoreImage(&sea, (u_long*)g_MapSea);
        StoreImage(&glow, (u_long*)g_MapGlow);
        if (g_GuideAudioState != 1) {
            GuideReadBank(&g_MapBank);
        }
        DrawSync(0);
        for (i = 0; i < MAP_COLORS; i++) {
            g_MapGlow[i] |= 0x8000;
        }
    } else {
        if (g_GuideAudioState != 1) {
            GuideFinishBank(&g_MapBank, 4, 32, 32);
            g_DeferBodyRead = 0;
            g_GuideAudioState = 1;
        }
        GuidePlaySequence(g_GuideSequence, 98, 98);
        GuideCloseIfOpen();
        g_ZoomWipe.before = GuidePlayMapZoom;
        g_BlendWipe.before = GuidePlayMapBlend;
        g_FadeWipe.before = GuidePlayMapFade;
        g_OnMonsterBankReady = NULL;
    }
    LoadImage(&glow, (u_long*)g_MapGlow);
    g_MapNameArea = -1;
    g_SelectedTown = -1;
    g_MapNameOpen = 0;
    g_MapDelay = 2;
    DrawSync(0);
}

#define CLOSE_NAME                                                                                                     \
    GuideHideSprite(g_MapNameSprite);                                                                                  \
    GuideResetWindow(&g_PrimaryWindow);                                                                                \
    GuideCloseWindow(&g_PrimaryWindow);                                                                                \
    g_MapNameOpen = 0

void GuideUpdateWorldMap(GuidePage* page) {
    char text[304];
    GuideMap entry;
    s32 width, length, right;
    s32 x, y;

    if (g_MapWait != 0) {
        g_MapWait++;
        if (g_MapWait > 8) {
            g_MapWait = 0;
            if (g_MapBack) {
                g_FadeWipe.before = GuidePlayMapCancel;
                g_MapBack = 0;
                GuideGoBack();
                return;
            }
            switch (g_MapAreas[g_MapArea].kind) {
            case AREA_BACK:
                g_FadeWipe.before = GuidePlayMapCancel;
                GuideGoBack();
                break;
            case AREA_TOWN:
            case AREA_CLOSED_TOWN:
                if (g_MapNameOpen) {
                    g_TownExit = 18;
                    g_PreviousTown = g_SelectedTown = g_MapTown;
                    g_ZoomX = g_MapPoints[g_PageFlags].x;
                    g_ZoomY = g_MapPoints[g_PageFlags].y;
                    g_ZoomRect.x = 0;
                    g_ZoomRect.y = 0;
                    g_ZoomRect.w = 512;
                    g_ZoomRect.h = 240;
                    g_ZoomWidth = 0;
                    g_ZoomHeight = 0;
                    GuideSetPageLink(&g_MapZoomLink);
                    GuideRequestPage(&g_TownPage);
                }
                break;
            }
        }
        return;
    }
    if (g_MapDelay == 0) {
        GuidePollCursor(&g_MapCursor, 1);
    } else {
        g_MapDelay--;
    }
    if (g_Input1 & 0x40) {
        g_MapBack = 1;
        g_MapWait = 1;
        return;
    }
    GuideMoveAirship();
    for (g_MapArea = 0; g_MapArea < g_WorldMap.count; g_MapArea++) {
        if (g_MapAreas[g_MapArea].x0 <= g_MapCursor.x && g_MapAreas[g_MapArea].x1 >= g_MapCursor.x &&
            g_MapAreas[g_MapArea].y0 <= g_MapCursor.y && g_MapAreas[g_MapArea].y1 >= g_MapCursor.y) {
            g_MapTown = g_MapAreas[g_MapArea].town;
            g_PageFlags = g_MapArea;
            break;
        }
    }
    if (g_MapArea < g_WorldMap.count) {
        if (g_Input1 & 0x8A0) {
            GuidePlayMapAccept();
            g_MapWait = 1;
        } else if (g_MapAreas[g_MapArea].kind == AREA_LABEL || g_MapAreas[g_MapArea].kind == AREA_CLOSED_TOWN) {
            if (g_MapNameArea != g_MapArea && g_MapNameOpen) {
                CLOSE_NAME;
            }
            g_MapTown = -1;
            GuideUpdateWindow(&g_PrimaryWindow);
            return;
        }
        if (g_MapNameArea != g_MapArea && g_MapNameOpen) {
            CLOSE_NAME;
        }
        if (!g_MapNameOpen) {
            strcpy(g_RideText, g_MapAreas[g_MapArea].data.name);
            strcpy(text, g_MapAreas[g_MapArea].data.name);
            width = strlen(strtok(text, "\n"));
            for (length = width; length;) {
                length = strlen(strtok(NULL, "\n"));
                if (width < length) {
                    width = length;
                }
            }
            width = width * 8 + 16;
            x = g_MapAreas[g_MapArea].x1 + 32;
            y = g_MapAreas[g_MapArea].y0 - 10;
            right = width + 16;
            if (x + right > 512) {
                x = g_MapAreas[g_MapArea].x1 - (width + 16);
            }
            if (y < 16) {
                y = g_MapAreas[g_MapArea].y0 + 6;
            }
            g_MapNameList.x = x + 8;
            g_MapNameList.y = y + 2;
            GuideOpenWindow(&g_PrimaryWindow, &g_MapNameList);
            GuidePrintNow(&g_PrimaryWindow, (u8*)g_RideText);
            GuideShowSprite(g_MapNameSprite);
            GuideSetSpriteRect(g_MapNameSprite, x, y, width, 16);
            g_MapNameOpen = 1;
            g_MapNameArea = g_MapArea;
            if (g_FileOpen != 3) {
                GuideCloseIfOpen();
                entry = g_TownTable[g_MapTown];
                GuideOpenArchive("TOWN\\FF_TTOWN.NPK");
                GuideSeekFile(entry.offset + entry.subOffset);
                GuideBeginPackedRead(g_AlternateBody);
                g_FileOpen = 1;
            }
        }
    } else {
        if (g_Input1 & 0x8A0 && g_CursorTicks == 0) {
            GuidePlayMapAccept();
        }
        if (g_MapNameOpen == 1) {
            CLOSE_NAME;
        }
    }
    GuideUpdateWindow(&g_PrimaryWindow);
}

s32 g_MapGlowStep = 0;
s8 g_MapGlowDelay = 12;

void GuideDrawWorldMap(GuidePage* page) {
    RECT sea = g_MapSeaRect;
    RECT glow = g_MapGlowRect;
    s32 i;
    u16 last;

    GsSortBg(&g_MapBackground, &g_OrderingTables[g_Buffer], g_MaxDepth);
    for (i = 0; i < 4; i++) {
        GsSortFastSprite(&g_MapSprites[i], &g_OrderingTables[g_Buffer], g_MaxDepth - 1);
    }
    if (g_MapGlowDelay != 0) {
        if (g_MapGlowDelay % 4 == 0) {
            LoadImage(&sea, (u_long*)g_MapSea);
            last = g_MapSea[MAP_COLORS - 1];
            for (i = MAP_COLORS - 1; i > 0; i--) {
                g_MapSea[i] = g_MapSea[i - 1];
            }
            g_MapSea[0] = last;
        }
        g_MapGlowDelay--;
    } else {
        for (i = 0; i < 4; i++) {
            g_MapGlow[i] = g_MapGlowColors[i][g_MapGlowStep];
        }
        LoadImage(&glow, (u_long*)g_MapGlow);
        g_MapGlowDelay = 12;
        g_MapGlowStep++;
        if (g_MapGlowStep > 7) {
            g_MapGlowStep = 0;
        }
    }
    GuideDrawWindow(&g_PrimaryWindow);
    GuideDrawSprites();
}

void GuideCancelWorldMap(GuidePage* page, s32 selection) {
    GuidePlayMapCancel();
    GuideCloseIfOpen();
    GuideOpenArchive("NPK_MAIN.NPK");
    GuideSeekFile(0);
    GuideReadFileSync(0x1C040, g_AlternateBody);
    g_FileOpen = 1;
    GuideSetTriggerMask(0x40);
}

void GuideLeaveWorldMap(GuidePage* page) {
    if (g_MapNameOpen) {
        GuideFreeAllSprites();
        GuideResetWindow(&g_PrimaryWindow);
        GuideCloseWindow(&g_PrimaryWindow);
        g_MapNameSprite = 0;
        g_MapNameOpen = 0;
        g_MapNameArea = -1;
    }
}

void GuideShowUpExit(GuideListEntry* entry, GuideAnim* anim) {
    if (g_TownMap.marks & 1) {
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

void GuideShowDownExit(GuideListEntry* entry, GuideAnim* anim) {
    if (g_TownMap.marks & 2) {
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
    }
}

#define FIND_SPRITES                                                                                                   \
    picture = GuideAnimPicture(anim, anim->picture);                                                                   \
    count = picture->count;                                                                                            \
    sprites = picture->sprites

#define SCALE_SPRITES(scale)                                                                                           \
    for (i = count - 1; i >= 0; i--) {                                                                                 \
        sprites[i].sprite.attribute &= ~SPRITE_NO_ROTATION;                                                            \
        sprites[i].sprite.centerX = sprites[i].sprite.width / 2;                                                       \
        sprites[i].sprite.centerY = sprites[i].sprite.height / 2;                                                      \
        sprites[i].sprite.scaleX = scale;                                                                              \
        sprites[i].sprite.scaleY = scale;                                                                              \
    }

// The selected picture grows from its entry to the middle of the screen in 16 frames, and shrinks again afterwards.
void GuideZoomPictureEntry(GuideListEntry* entry, GuideAnim* anim) {
    AnimPicture* picture;
    AnimSprite* sprites;
    s32 i, count;

    if (g_PageFlags == entry->selection) {
        if (anim->ticks == 0) {
            FIND_SPRITES;
            SCALE_SPRITES(1)
            g_PictureX1 = entry->x - sprites[0].sprite.width / 2;
            g_PictureX0 = 256 - sprites[0].sprite.width / 2;
            g_PictureY0 = 120 - sprites[0].sprite.height / 2;
            g_PictureY1 = entry->y - sprites[0].sprite.height / 2;
            anim->move(anim, g_PictureX1, g_PictureY1);
        } else if (anim->ticks < 17) {
            FIND_SPRITES;
            SCALE_SPRITES(anim->ticks * ONE >> 4)
            anim->move(anim, g_PictureX1 - (g_PictureX1 - g_PictureX0) * anim->ticks / 16,
                       g_PictureY1 - (g_PictureY1 - g_PictureY0) * anim->ticks / 16);
        } else {
            anim->ticks = 16;
            anim->move(anim, g_PictureX0, g_PictureY0);
        }
        anim->brightness = 128;
        anim->advance(anim, ANIM_LOOP);
    } else if (g_PageFlags == PAGE_NONE && anim->ticks) {
        FIND_SPRITES;
        anim->ticks--;
        SCALE_SPRITES(anim->ticks * ONE >> 4)
        anim->move(anim, g_PictureX1 - (g_PictureX1 - g_PictureX0) * anim->ticks / 16,
                   g_PictureY1 - (g_PictureY1 - g_PictureY0) * anim->ticks / 16);
    } else {
        anim->wait = 1;
        anim->brightness = 0;
        anim->ticks = 0;
    }
}

// Each kind of mark has its own animation, which is drawn at the middle of all the areas of that kind.
#define DRAW_MARKS(condition, offsetX, offsetY)                                                                        \
    s32 i;                                                                                                             \
                                                                                                                       \
    for (i = 0; i < g_TownMap.count; i++) {                                                                            \
        if (condition) {                                                                                               \
            anim->x = (g_MapAreas[i].x0 + g_MapAreas[i].x1) / 2 - offsetX;                                             \
            anim->y = (g_MapAreas[i].y0 + g_MapAreas[i].y1) / 2 - offsetY;                                             \
            anim->draw(anim);                                                                                          \
        }                                                                                                              \
    }

void GuideDrawMarks74(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x74, 8, 5) }

void GuideDrawMarks72(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x72, 8, 5) }

void GuideDrawMarks71(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x71, 8, 5) }

void GuideDrawMarks70(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x70, 8, 5) }

void GuideDrawMarks80(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x80, 16, 12) }

void GuideDrawMarks60(GuideListEntry* entry, GuideAnim* anim) {
    DRAW_MARKS((g_MapAreas[i].kind & 0xFF0) == 0x60, 16, 12)
}

void GuideDrawMarks90(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x90, 16, 12) }

void GuideDrawMarks73(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x73, 8, 5) }

void GuideDrawMarks50(GuideListEntry* entry, GuideAnim* anim) { DRAW_MARKS(g_MapAreas[i].kind == 0x50, 16, 12) }

void GuideInitMapEntry(GuideListEntry* entry, GuideAnim* anim) { anim->draw = GuideDrawAnimFast; }
