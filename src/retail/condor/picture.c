//! PSYQ=3.3
#include "tiles.h"

static inline void CondorSetChannel(s32 cmd, s32 param) {
    g_AkaoCmd.opcode = cmd;
    g_CondorSoundParam1 = 0x40;
    g_CondorSoundParam2 = param;
    AkaoExec();
}

// Puts the map away and shows a picture in its place. The map turns dark while its colors are gone.
void CondorShowPicture(void) {
    u16 black[0x100];
    s16 i;

    for (i = 0; i < 0x100; i++) {
        black[i] = 0;
    }
    CondorPlayMenuSound(1);
    CondorSetChannel(0x28, 0);
    CondorSetChannel(0x29, 0);
    CondorSetChannel(0x2A, 0);

    g_CondorUploadRect.x = 0x140;
    g_CondorUploadRect.y = 0;
    g_CondorUploadRect.w = 0xA0;
    g_CondorUploadRect.h = 0xDC;
    g_CondorSavedCamX = g_CondorCamX;
    g_CondorSavedCamY = g_CondorCamY;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + CONDOR_PIXELS));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + CONDOR_CLUT));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)black);
    DrawSync(0);

    CondorSetMapTiles(0x1F8, 0x80);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(0x1F8, 0x80);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(0x1F8, 0x80);
    CondorSwapFrame();
    CondorDrawScene();
    g_CondorSubMode = CONDOR_MODE_PICTURE;
    DrawSync(0);
    VSync(0);
    SetDispMask(0);

    g_CondorCamX = 0;
    g_CondorCamY = 6;
    g_CondorUploadRect.x = 0x140;
    g_CondorUploadRect.y = 0;
    g_CondorUploadRect.w = 0xA0;
    g_CondorUploadRect.h = 0xDC;
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + CONDOR_PIXELS));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + CONDOR_CLUT));
    DrawSync(0);
    CondorSetMapTiles(0x1F0, 0xA0);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(0x1F0, 0xA0);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(0x1F0, 0xA0);
    CondorSwapFrame();
    CondorDrawScene();
    VSync(0);
    SetDispMask(1);
}
