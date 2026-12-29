//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include "audio.h"
#include "file.h"

// The menu of the data pages: items, monsters, vehicles and pictures. The last two open a second list.

enum { DATA_ITEMS, DATA_MONSTERS, DATA_RIDES, DATA_PICTURES };
enum { DATA_MENU, DATA_LIST, DATA_NONE, DATA_CONFIRM = 99 };

typedef struct {
    s32 count;
    GuideCursorPoint* points;
} CursorPoints;

s32 g_DataState;
s32 g_DataNext;
s32 g_DataKind;
s32 g_DataUnused;
s32 g_DataWait;
s32 g_MonsterMode;

extern CursorPoints g_DataPoints[];
extern GuideCursorPoint g_DataMenuPoints[];
extern GuideAudioFiles g_DataBank;
extern GuidePage g_MakingBookmarkPage, g_ItemPage, g_MonsterListPage, g_RidePage, g_GalleryPage;
extern GuideList g_DataRideList, g_DataPictureList;
extern GuideWindow g_Window0;
extern s16 g_Sprites[];
extern GuideCursor g_Cursor[];
extern GuideHighlightBox g_MenuHighlight;
extern GuidePackedImage g_GalleryImages[][21];
extern s16 g_Ride, g_GallerySet;
extern char g_RandomBgPath[];
extern u16 g_Input1;
extern u8 g_FileOpen, g_DeferBodyRead;
extern s16 g_GuideAudioState, g_GuideSequence, g_GuideVab;
extern GuideCallback g_OnMonsterBankReady;
extern u8 g_AlternateBody[], g_DataAnims[];

s32 rand(void);
void GuideInitSprites(s32 count);
s32 GuideSpriteRollingUp(s16 sprite);

void GuidePlayDataProgram(s16 program) { SsUtKeyOn(g_GuideVab, program, 0, 60, 0, 127, 127); }

void GuideOpenDataList(void) {
    GuideSpriteSpec spec;
    s32 i;

    g_DataState = DATA_LIST;
    memset(&spec, 0, sizeof(spec));
    g_DataKind = g_MonsterMode;
    spec.flags = 400;
    spec.style = 1;
    spec.kind = 5;
    switch (g_DataKind) {
    case DATA_ITEMS:
        GuideRequestPage(&g_ItemPage);
        break;
    case DATA_MONSTERS:
        GuideRequestPage(&g_MonsterListPage);
        break;
    case DATA_RIDES:
        g_Sprites[0] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_Sprites[0], 24, 32, 160, 140);
        GuideSetSpriteColor(g_Sprites[0], 0, 0, 0, 8);
        GuideOpenWindow(&g_Window0, &g_DataRideList);
        g_Cursor[0].points = g_DataPoints[g_DataKind].points;
        g_Cursor[0].pointCount = g_DataPoints[g_DataKind].count;
        g_Ride = 0;
        break;
    case DATA_PICTURES:
        g_Sprites[0] = GuideCreateSprite(&spec);
        GuideSetSpriteRect(g_Sprites[0], 24, 32, 144, 126);
        GuideSetSpriteColor(g_Sprites[0], 0, 0, 0, 8);
        GuideOpenWindow(&g_Window0, &g_DataPictureList);
        g_Cursor[0].points = g_DataPoints[g_DataKind].points;
        g_Cursor[0].pointCount = g_DataPoints[g_DataKind].count;
        g_GallerySet = 0;
        break;
    }
    if (g_MonsterMode < DATA_RIDES) {
        g_RandomBgPath[10] = rand() % 9 + '1';
        GuideBeginWholeFile(g_RandomBgPath, g_AlternateBody);
        g_FileOpen = 1;
        for (i = 0; i < 20; i++) {
            VSync(0);
        }
    }
}

void GuideUpdateDataList(void) {
    GuideSpriteSpec unused; // The original reserves 168 bytes on the stack, 32 without this slot.
    s32 selection;

    GuideUpdateWindow(&g_Window0);
    selection = GuideWindowResult(&g_Window0);
    switch (g_DataKind) {
    case DATA_ITEMS:
        break;
    case DATA_MONSTERS:
        break;
    case DATA_RIDES:
        if (selection != g_Ride) {
            GuidePlayProgram10();
        }
        g_Ride = selection;
        if (g_Input1 & 0x8A0) {
            g_DataNext = DATA_NONE;
            g_DataState = DATA_CONFIRM;
        }
        break;
    case DATA_PICTURES:
        if (selection != g_GallerySet) {
            GuidePlayProgram10();
            GuideCloseIfOpen();
        }
        g_GallerySet = selection;
        if (g_FileOpen == 0) {
            GuideOpenArchive("CG.FFD");
            GuideSeekFile(g_GalleryImages[g_GallerySet][0].offset);
            GuideReadArchive(g_AlternateBody, g_GalleryImages[g_GallerySet][0].size);
            g_FileOpen = 1;
        }
        if (g_Input1 & 0x8A0) {
            g_DataNext = DATA_NONE;
            g_DataState = DATA_CONFIRM;
        }
        break;
    }
    GuideUpdateCursor(g_Cursor, selection);
    if (GuideSpriteState(g_Sprites[0]) == 0) {
        GuideSetMonsterHighlight(selection);
    }
}

void GuideTransferDataBank(void) {
    if (g_GuideAudioState != 2) {
        GuideTransferBank(&g_DataBank);
    }
}

void GuidePrepareDataMenu(GuidePage* page, s32 state) {
    if (state == -1) {
        if (g_FileOpen == 1) {
            GuideWaitRead(0);
        } else {
            GuideOpenArchive("NPK_DF.NPK");
            GuideSeekFile(0);
            GuideReadFileSync(0x19BB8, g_AlternateBody);
        }
        GuideSeekFile(0x1A000);
        GuideReadFileSync(1680, g_DataAnims);
        g_FileOpen = 3;
        if (g_GuideAudioState != 2) {
            g_DeferBodyRead = 1;
            GuideBeginBank(&g_DataBank);
            g_OnMonsterBankReady = GuideTransferDataBank;
        } else {
            GuideCloseFile();
        }
    }
}

s32 g_DataDelay = 0;

void GuideEnterDataMenu(GuidePage* page, s32 state) {
    if (state == -1) {
        if (g_GuideAudioState != 2) {
            GuideReadBank(&g_DataBank);
        }
        if (GuidePreviousPage() == &g_MakingBookmarkPage) {
            GuideInitCursor(g_Cursor, 1, 0, 0, 32, 32, 3, 3);
            g_Cursor[0].points = g_DataMenuPoints;
            g_Cursor[0].pointCount = 4;
            GuideInitSprites(6);
            memset(g_Sprites, -1, 12);
            g_MonsterMode = DATA_ITEMS;
            g_DataState = DATA_MENU;
            g_DataKind = DATA_ITEMS;
            g_DataUnused = 0;
        } else if (GuidePreviousPage() == &g_MonsterListPage || GuidePreviousPage() == &g_ItemPage) {
            g_Cursor[0].points = g_DataMenuPoints;
            g_Cursor[0].pointCount = 4;
            g_DataState = DATA_MENU;
        }
    } else {
        if (g_GuideAudioState != 2) {
            GuideFinishBank(&g_DataBank, 4, 32, 32);
            g_DeferBodyRead = 0;
            g_GuideAudioState = 2;
        }
        GuidePlaySequence(g_GuideSequence, 106, 106);
        GuideCloseIfOpen();
        g_OnMonsterBankReady = NULL;
    }
    if (GuidePreviousPage() == &g_GalleryPage || GuidePreviousPage() == &g_RidePage) {
        GuideResetWindow(&g_Window0);
        GuideCloseWindow(&g_Window0);
        switch (g_MonsterMode) {
        case DATA_RIDES:
            GuideOpenWindow(&g_Window0, &g_DataRideList);
            break;
        case DATA_PICTURES:
            GuideOpenWindow(&g_Window0, &g_DataPictureList);
            break;
        }
        GuideInitCursor(g_Cursor, 1, 0, 0, 32, 32, 3, 3);
        g_Cursor[0].points = g_DataPoints[g_DataKind].points;
        g_Cursor[0].pointCount = g_DataPoints[g_DataKind].count;
    }
    g_MenuHighlight.active = 0;
    g_DataWait = 0;
    GuideSetCursorStep(g_Cursor, 32, 48);
    GuideSetTriggerMask(0);
    g_DataDelay = 4;
}

void GuideUpdateDataMenu(GuidePage* page) {
    if (g_DataDelay) {
        g_DataDelay--;
    } else {
        GuidePollCursor(g_Cursor, 1);
    }
    switch (g_DataState) {
    case DATA_MENU:
        if (GuideSpriteState(g_Sprites[0]) != 1 && GuideSpriteRollingUp(g_Sprites[0]) != 1) {
            if (g_Input1 & 0x8A0) {
                GuidePlayProgram11();
                g_DataState = DATA_CONFIRM;
                g_DataNext = DATA_LIST;
            } else if (g_Input1 & 0x40) {
                GuideGoBack();
                GuidePlayProgram13();
            }
        }
        break;
    case DATA_LIST:
        if (GuideSpriteState(g_Sprites[0]) != 1 && GuideSpriteRollingUp(g_Sprites[0]) != 1) {
            if (g_Input1 & 0x40) {
                GuideFreeSprite(g_Sprites[0]);
                GuideResetWindow(&g_Window0);
                GuideCloseWindow(&g_Window0);
                g_DataState = DATA_MENU;
                g_MenuHighlight.active = 0;
                g_Cursor[0].points = g_DataMenuPoints;
                g_Cursor[0].pointCount = 4;
                GuidePlayProgram13();
                GuideCloseIfOpen();
            } else {
                GuideUpdateDataList();
            }
        }
        break;
    case DATA_NONE:
        break;
    case DATA_CONFIRM:
        if (g_DataWait == 8) {
            if (g_DataNext == DATA_LIST) {
                GuideOpenDataList();
            }
            if (g_DataNext == DATA_NONE) {
                if (g_DataKind == DATA_RIDES) {
                    GuideRequestPage(&g_RidePage);
                }
                if (g_DataKind == DATA_PICTURES) {
                    GuideRequestPage(&g_GalleryPage);
                }
                g_DataState = DATA_LIST;
                GuidePlayProgram11();
            }
            g_DataWait = 0;
        } else {
            g_DataWait++;
        }
        break;
    }
}

void GuideLeaveDataMenu(GuidePage* page) { GuideSetTriggerMask(0x40); }

void GuideDrawDataMenu(GuidePage* page) {
    if (g_MenuHighlight.active) {
        GuideDrawBorder((GuideBorder*)&g_MenuHighlight.mode, &g_OrderingTables[g_Buffer], 5);
    }
    if (GuideSpriteState(g_Sprites[0]) == 0) {
        GuideDrawWindow(&g_Window0);
    }
    GuideDrawSprites();
}

void GuideUpdateDataCursorEntry(GuideListEntry* entry, GuideAnim* anim) {
    if (g_DataState == DATA_MENU) {
        if (g_Input1 & 0x1000 && g_MonsterMode) {
            GuidePlayProgram10();
            g_MonsterMode--;
        } else if (g_Input1 & 0x4000 && g_MonsterMode < DATA_PICTURES) {
            GuidePlayProgram10();
            g_MonsterMode++;
        }
        GuideUpdateCursor(g_Cursor, g_MonsterMode);
    }
    anim->setFrame(anim, g_MonsterMode);
}

void GuidePlayDataProgram18(void) { GuidePlayDataProgram(18); }

// Darkens the line of help at the top, except for a mouse.
void GuideDrawHelpShade(void) {
    GuideBorder shade;

    if (GuideInputType(0) != 1) {
        shade.attribute = 0x40000000;
        shade.r = 1;
        shade.g = 1;
        shade.b = 1;
        shade.x = -240;
        shade.y = -100;
        shade.width = 332;
        shade.height = 16;
        GuideDrawBorder(&shade, &g_OrderingTables[g_Buffer], 1);
    }
}
