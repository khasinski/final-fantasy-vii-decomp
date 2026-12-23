//! PSYQ=3.3
#include "condor.h"

#define CONDOR_SAVED_PICTURE 0x80150000
#define CONDOR_HELP_PICTURE 0x80168000

// The tiles take their colors from another line, so that this one can change.
static inline void CondorHideMapTiles(void) {
    CondorBuffer* buf;
    SPRT_16* tile;
    u16 clut;
    s32 y;
    s32 x;

    buf = g_CondorDrawBuf;
    clut = GetClut(0, 0x1F8);
    tile = buf->tiles;
    for (y = 0; y < CONDOR_TILE_ROWS; y++) {
        for (x = 0; x < CONDOR_TILES_IN_ROW; x++) {
            tile->clut = clut;
            tile->b0 = 0x80;
            tile->g0 = 0x80;
            tile->r0 = 0x80;
            tile++;
        }
    }
}

// The colors of the picture, a little lighter.
static inline void CondorShowPictureTiles(void) {
    CondorBuffer* buf;
    SPRT_16* tile;
    u16 clut;
    s32 y;
    s32 x;

    buf = g_CondorDrawBuf;
    clut = GetClut(0, 0x1F0);
    tile = buf->tiles;
    for (y = 0; y < CONDOR_TILE_ROWS; y++) {
        for (x = 0; x < CONDOR_TILES_IN_ROW; x++) {
            tile->clut = clut;
            tile->b0 = 0xA0;
            tile->g0 = 0xA0;
            tile->r0 = 0xA0;
            tile++;
        }
    }
}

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
    g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL4;
    g_CondorSoundParam1 = 0x40;
    g_CondorSoundParam2 = 1;
    AkaoExec();
    CondorSetChannel(0x28, 0);
    CondorSetChannel(0x29, 0);
    CondorSetChannel(0x2A, 0);

    g_CondorUploadRect.x = 0x140;
    g_CondorUploadRect.y = 0;
    g_CondorUploadRect.w = 0xA0;
    g_CondorUploadRect.h = 0xDC;
    g_CondorSavedCamX = g_CondorCamX;
    g_CondorSavedCamY = g_CondorCamY;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + 0x220));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + 0x14));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)black);
    DrawSync(0);

    CondorHideMapTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorHideMapTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorHideMapTiles();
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
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + 0x220));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + 0x14));
    DrawSync(0);
    CondorShowPictureTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorShowPictureTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorShowPictureTiles();
    CondorSwapFrame();
    CondorDrawScene();
    VSync(0);
    SetDispMask(1);
}
