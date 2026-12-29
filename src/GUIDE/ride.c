//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "ride.h"
#include "audio.h"
#include "file.h"

s32 g_ActorCount;
s32 g_ActorObjectCount;

s32 g_RideWindowOpen = 0;
s32 g_RideBrightness = 127;

const char g_RideArchive[] = "R3D\\RIDE_0.NPK";
const char g_RideSoundArchive[] = "NPK_DF2.NPK";

extern GuideCursor g_RideCursor[];
extern GuideSpriteSpec g_RideSpriteSpec;
extern s16 g_Sprites[];
extern char g_RideText[];
extern char* g_RideNames[];
extern char* g_RideHelp;
extern GuideList g_RideHelpList, g_RideNameList;
extern GuideWindow g_PrimaryWindow;
extern GuidePage g_TownPage, g_RideMenuPage;
extern GuidePageLink g_RidePageLink;
extern GuideAudioFiles g_RideBank;
extern DisplayFog g_RideFog;

extern GuideObject g_CameraObject;
extern DisplayModel g_CameraModel;
extern DisplayNode g_CameraNode;
extern GuideActor g_CameraActor;

extern u16 g_Input1, g_PageFlags;
extern s16 g_GuideAudioState, g_GuideSequence;
extern GuideCallback g_OnMonsterBankReady;
extern u8 g_BankBody[], g_AlternateBody[];

GuidePage* GuidePreviousPage(void);
void GuidePlaySequence(s16 seq, u8 left, u8 right);
void GuideLoadBankAlternate(GuideAudioFiles* files, s16 reverb, s16 left, s16 right);
void GuideRefreshWindow(GuideWindow* window);
void SsSeqSetVol(s16 sequence, s16 left, s16 right);
void GsSortObject4J(DisplayModel* model, GsOT* table, s32 shift, DivisionWork* scratch);

void GuideDrawRideModel(DisplayModel* model) {
    MATRIX screen;

    GsGetLs(model->node, &screen);
    GsSetLightMatrix(&screen);
    GsSetLsMatrix(&screen);
    GsSortObject4J(model, &g_OrderingTables[g_Buffer], 0, (DivisionWork*)0x1F800000);
}

// Reads the textures, the model and for most vehicles the motion.
void GuidePrepareRide(GuidePage* page, s32 state) {
    if (state == -1) {
        g_OnMonsterBankReady = NULL;
        page->imageCount = 4;
        GuideOpenArchive(g_RideArchive);
        switch (g_Ride) {
        case 0:
            GuideSeekFile(0);
            GuideReadFileSync(0x1EC98, g_AlternateBody);
            GuideSeekFile(0x1F000);
            GuideReadArchiveSync(g_BankBody, 0x16935);
            GuideSeekFile(0x36000);
            GuideReadArchiveSync(RIDE_MOTION(0x24BE0), 193);
            break;
        case 1:
            GuideSeekFile(0x36800);
            GuideReadFileSync(0x1992B, g_AlternateBody);
            GuideSeekFile(0x50800);
            GuideReadArchiveSync(g_BankBody, 0x11D65);
            GuideSeekFile(0x62800);
            GuideReadArchiveSync(RIDE_MOTION(0x1FB1C), 228);
            break;
        case 2:
            GuideSeekFile(0x63000);
            GuideReadFileSync(0x1E40E, g_AlternateBody);
            GuideSeekFile(0x81800);
            GuideReadArchiveSync(g_BankBody, 0xEE2D);
            GuideSeekFile(0x90800);
            GuideReadArchiveSync(RIDE_MOTION(0x189AC), 188);
            break;
        case 3:
            GuideSeekFile(0x91000);
            GuideReadFileSync(0x2389D, g_AlternateBody);
            GuideSeekFile(0xB5000);
            GuideReadArchiveSync(g_BankBody, 0x14AF5);
            GuideSeekFile(0xCA000);
            GuideReadArchiveSync(RIDE_MOTION(0x25F18), 206);
            break;
        case 4:
            GuideSeekFile(0xCA800);
            GuideReadFileSync(0xFA29, g_AlternateBody);
            GuideSeekFile(0xDA800);
            GuideReadArchiveSync(g_BankBody, 0x9BEE);
            GuideSeekFile(0xE4800);
            GuideReadArchiveSync(RIDE_MOTION(0x11EEC), 434);
            page->imageCount = 3;
            break;
        case 5:
            GuideSeekFile(0xE5000);
            GuideReadFileSync(0x17BFE, g_AlternateBody);
            GuideSeekFile(0xFD000);
            GuideReadArchiveSync(g_BankBody, 0x13354);
            break;
        case 6:
            GuideSeekFile(0x110800);
            GuideReadFileSync(0x251F7, g_AlternateBody);
            GuideSeekFile(0x136000);
            GuideReadArchiveSync(g_BankBody, 0xEEE3);
            GuideSeekFile(0x145000);
            GuideReadArchiveSync(RIDE_MOTION(0x1A470), 129);
            break;
        case 7:
            GuideSeekFile(0x145800);
            GuideReadFileSync(0x15C59, g_AlternateBody);
            GuideSeekFile(0x15B800);
            GuideReadArchiveSync(g_BankBody, 0x12C60);
            break;
        case 8:
            GuideSeekFile(0x16E800);
            GuideReadFileSync(0x1E3BE, g_AlternateBody);
            GuideSeekFile(0x18D000);
            GuideReadArchiveSync(g_BankBody, 0x1609D);
            GuideSeekFile(0x1A3800);
            GuideReadArchiveSync(RIDE_MOTION(0x228B4), 205);
            break;
        case 9:
            GuideSeekFile(0x1A4000);
            GuideReadFileSync(0x147A1, g_AlternateBody);
            GuideSeekFile(0x1B8800);
            GuideReadArchiveSync(g_BankBody, 0xE396);
            GuideSeekFile(0x1C7000);
            GuideReadArchiveSync(RIDE_MOTION(0x17D9C), 168);
            break;
        }
        GuideCloseFile();
    }
}

void GuideEnterRide(GuidePage* page, s32 state) {
    if (state == -1) {
        GuideSetTriggerMask(0);
        if (g_Ride == 9) {
            GuideSetLightMode(3);
            GsSetFogParam(&g_RideFog);
        } else {
            GuideSetLightMode(2);
        }
        switch (g_Ride) {
        case 0:
        case 6:
            GuideUseUnlitRoutines();
            break;
        case 2:
            GuideUseTexturedRoutines();
            break;
        default:
            GuideUseAllRoutines();
            break;
        }
        GuideCreateObjects(&g_CameraObject, &g_CameraModel, &g_CameraNode, NULL, NULL);
        g_CameraActor.x = 0;
        g_CameraActor.y = 0;
        g_CameraActor.z = -1000;
        g_CameraActor.angleX = 0;
        g_CameraActor.angleY = 0;
        g_CameraActor.angleZ = 0;
        g_CameraActor.speedZ = 0;
        g_CameraActor.speedY = 0;
        g_CameraActor.speedX = 0;
        g_CameraActor.turnZ = 0;
        g_CameraActor.turnY = 0;
        g_CameraActor.turnX = 0;
        g_CameraActor.pad22 = 0;
        g_CameraObject.setPosition(&g_CameraObject, 0, 0, -1000);
        g_CameraObject.setAngles(&g_CameraObject, g_CameraActor.angleX, g_CameraActor.angleY, g_CameraActor.angleZ);
        g_View.eyeX = 0;
        g_View.eyeY = 0;
        g_View.eyeZ = -256;
        g_View.targetX = 0;
        g_View.targetY = 0;
        g_View.targetZ = 0;
        g_View.roll = 0;
        g_View.parent = &g_CameraNode;
        GuideSetView(&g_View);
        g_RideBrightness = 127;
        GuideSetRideLights(g_RideBrightness, g_RideBrightness, g_RideBrightness);
        GuideCreateRide();
        GuideInitCursor(g_RideCursor, 1, 256, 120, 32, 24, 3, 16);
        GuideSetCursorStep(g_RideCursor, 32, 24);
        if (GuidePreviousPage() == &g_RideMenuPage) {
            GuideHideSprite(g_Sprites[0]);
        }
        g_Sprites[1] = 0;
        g_RideText[0] = '\0';
        if (g_GuideAudioState != 3 && GuidePreviousPage() == &g_RideMenuPage) {
            SsSeqSetVol(g_GuideSequence, 0, 0);
        }
    } else {
        if (g_GuideAudioState != 3 && GuidePreviousPage() == &g_RideMenuPage) {
            GuideCloseIfOpen();
            GuideOpenArchive(g_RideSoundArchive);
            GuideLoadBankAlternate(&g_RideBank, 4, 32, 32);
            g_GuideAudioState = 3;
        }
        GuideCloseIfOpen();
        g_OnMonsterBankReady = NULL;
        GuidePlaySequence(g_GuideSequence, 98, 98);
    }
    g_PageFlags = 0;
}

void GuideUpdateRide(void) {
    s32 i;
    s16 w;
    s32 h;

    GuideEnableCursor(g_RideCursor, 1);
    if (g_RideWindowOpen) {
        if (g_Input1 & 0x150) {
            GuideFreeSprite(g_Sprites[1]);
            GuideSetSpriteStyle(g_Sprites[1], 0);
            GuideResetWindow(&g_PrimaryWindow);
            GuideCloseWindow(&g_PrimaryWindow);
            g_Sprites[1] = 0;
            g_RideWindowOpen = 0;
        }
    } else if (g_Input1 & 0x40) {
        GuidePage* page;

        GuidePlayProgram13();
        page = GuidePreviousPage();
        if (page == &g_RideMenuPage) {
            GuideShowSprite(g_Sprites[0]);
            GuideRequestPage(page);
            GuideSetTriggerMask(0x40);
        } else {
            GuideRequestPage(&g_TownPage);
        }
        GuideSetPageLink(&g_RidePageLink);
        return;
    } else if (g_Input1 & 0x100) {
        g_RideWindowOpen = 1;
        strcpy(g_RideText, g_RideHelp);
        g_RideHelpList.x = 68;
        g_RideHelpList.y = 30;
        w = g_RideHelpList.columns * 8 + 16;
        GuideOpenWindow(&g_PrimaryWindow, &g_RideHelpList);
        GuideRefreshWindow(&g_PrimaryWindow);
        GuideUpdateWindow(&g_PrimaryWindow);
        h = (g_RideHelpList.cursor.lastRow + 1) * 14 + 4;
        memset(&g_RideSpriteSpec, 0, sizeof(GuideSpriteSpec));
        g_RideSpriteSpec.flags = 16;
        g_RideSpriteSpec.style = 4;
        g_Sprites[1] = GuideCreateSprite(&g_RideSpriteSpec);
        GuideSetSpriteRect(g_Sprites[1], 60, 28, w, h);
        GuideSetSpriteColor(g_Sprites[1], 0, 0, 255, 8);
        GuideSetSpriteSecondaryColor(g_Sprites[1], 191, 191, 191);
    } else if (g_Input1 & 0x10) {
        g_RideWindowOpen = 1;
        strcpy(g_RideText, g_RideNames[g_Ride]);
        g_RideNameList.x = 218;
        g_RideNameList.y = 20;
        GuideOpenWindow(&g_PrimaryWindow, &g_RideNameList);
        GuideRefreshWindow(&g_PrimaryWindow);
        GuideUpdateWindow(&g_PrimaryWindow);
        h = (g_RideNameList.cursor.lastRow + 1) * 14 + 4;
        memset(&g_RideSpriteSpec, 0, sizeof(GuideSpriteSpec));
        g_RideSpriteSpec.flags = 16;
        g_RideSpriteSpec.style = 4;
        g_Sprites[1] = GuideCreateSprite(&g_RideSpriteSpec);
        GuideSetSpriteRect(g_Sprites[1], 210, 18, 272, h);
        GuideSetSpriteColor(g_Sprites[1], 0, 255, 0, 4);
        GuideSetSpriteSecondaryColor(g_Sprites[1], 191, 191, 191);
        GuideSetSpriteStyle(g_Sprites[1], 1);
    }
    for (i = 0; i < g_ActorCount; i++) {
        switch (g_Actors[i].flags & ACTOR_STATE) {
        case ACTOR_IDLE:
            break;
        case ACTOR_START:
            g_Actors[i].start(&g_Actors[i], 0);
            break;
        case ACTOR_RUN:
            g_Actors[i].update(&g_Actors[i], 0);
            break;
        case ACTOR_END:
            g_Actors[i].end(&g_Actors[i], 0);
            break;
        }
    }
}

void GuideDrawRide(void) {
    s32 i, j, end;

    if (!(g_RideSpriteSpec.flags & 0x100) || GuideSpriteState(g_Sprites[1]) != 1) {
        GuideDrawWindow(&g_PrimaryWindow);
    }
    GuideDrawSprites();
    for (i = 0; i < g_ActorCount; i++) {
        if (g_Actors[i].flags & ACTOR_VISIBLE) {
            if (g_Actors[i].draw) {
                g_Actors[i].draw(&g_Actors[i], 0);
            }
            j = g_Actors[i].firstObject;
            end = j + g_Actors[i].objects->count;
            for (; j < end; j++) {
                if (g_ActorModels[j].tmd) {
                    GuideDrawRideModel(&g_ActorModels[j]);
                }
            }
        }
    }
}
