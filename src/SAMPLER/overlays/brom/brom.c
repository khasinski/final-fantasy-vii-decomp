//! PSYQ=3.3 CC1=2.6.3 COMM=true

#include "main/main_private.h"
#include <libetc.h>

// The battle ROM: a debug screen that picks a battle scene by number.

#define PACK_IMAGE_SIZE 0x2000 // room for each image of a pack
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define SCREEN_Y 232 // of the displayed page in VRAM
#define SCENE_ID_MAX 999
#define KEY_REPEAT_DELAY 16

#define SWAP16(x) (((x) << 8) | ((x) >> 8))

// A big-endian 15 bit image.
typedef struct {
    u16 magic[4]; // "RAW RGB "
    u16 width;
    u16 height;
    u16 pixels[1];
} RawImage;

static void ScenePickerMain(void);
static void RawImageConvert(RawImage* img);
static u16 RawImageLoad(RawImage* img, s32 x, s32 y);

RECT g_BromTextBox = {112, 410, 96, 32};

DRAWENV g_BromDrawEnv;
DISPENV g_BromDispEnv;
s32 g_BromDone; // written, but never read

static void ScenePickerInit(void) {
    ResetGraph(0);
    SetGraphDebug(0);
    SetDispMask(1);
    SetDefDispEnv(&g_BromDispEnv, 0, SCREEN_Y, SCREEN_WIDTH, SCREEN_HEIGHT);
    SetDefDrawEnv(&g_BromDrawEnv, 0, 240, SCREEN_WIDTH, 224);
    g_BromDispEnv.isrgb24 = 0;
    g_BromDrawEnv.dfe = 1;
    g_BromDrawEnv.dtd = 0;
    g_BromDrawEnv.isbg = 0;
    g_BromDrawEnv.tpage = 0;
    VSync(0);
    PutDispEnv(&g_BromDispEnv);
    PutDrawEnv(&g_BromDrawEnv);
}

void BROM_Main(void) {
    while (g_VSyncRenderMode) {
    }
    g_RenderBufferIndex = 1;
    ScenePickerInit();
    ScenePickerMain();
    SysBattleSwirlInit();
    g_GameState = GAMESTATE_BATTLE;
}

// Called once the file is at PACK_ADDR.
static void LoadBackground(void) {
    if (Unzip(PACK_ADDR, IMAGE_ADDR) > 0) {
        RawImageConvert((RawImage*)IMAGE_ADDR);
        RawImageLoad((RawImage*)IMAGE_ADDR, -1, -1);
    }
}

// Unpacks and converts a pack of several images, but shows none. Nothing calls it.
static void LoadImagePack(void) {
    u16 type;
    RawImage* img;

    SysGzipSetDataBlock(PACK_ADDR);
    while ((type = SysGzipGetType()) != 0xFFFF) {
        img = (RawImage*)(IMAGE_ADDR + type * PACK_IMAGE_SIZE);
        SysGzipPackDecompressNextBlock((u8*)img);
        RawImageConvert(img);
    }
}

static void ScenePickerMain(void) {
    char text[40];
    s32 sceneId;
    u32 prev;
    u32 pad;
    u32 pressed;
    s32 repeat;
    s32 quit;

    sceneId = g_BattleSceneId;
    DebugTextInit();
    do {
        repeat = 0;
        prev = 0;
        SysLoadYamadaFile(BATTLE_TITLE, PACK_ADDR, LoadBackground);
        SystemCdWait();
        while (1) {
            pad = PadRead(0);
            pressed = (prev ^ pad) & pad;
            if (prev == pad) {
                if (repeat++ > KEY_REPEAT_DELAY) {
                    pressed = prev;
                }
            } else {
                repeat = 0;
            }
            prev = pad;
            if (pressed & PADselect) {
            } else if (pressed & PADstart) {
                quit = 1;
                g_BromDone = quit;
                break;
            } else if (pressed & PADRright) {
            } else if (pressed & PADRup) {
            } else if (pressed & PADLup) {
                sceneId++;
            } else if (pressed & PADLdown) {
                sceneId--;
            } else if (pressed & PADLleft) {
                if (sceneId < 0) {
                    sceneId = 0;
                } else {
                    sceneId += 10;
                }
            } else if (pressed & PADLright) {
                sceneId -= 10;
            }
            if (sceneId < -1) {
                sceneId = -1;
            } else if (sceneId > SCENE_ID_MAX) {
                sceneId = SCENE_ID_MAX;
            }
            ClearImage(&g_BromTextBox, 255, 255, 255);
            DebugSetTextPos(120, 178);
            sprintf(text, "SCENE  %3d\n", sceneId);
            DebugDrawString(text, 0);
            DebugTextDraw();
            DrawSync(0);
            VSync(0);
        }
    } while (!quit);
    g_BattleSceneId = sceneId;
}

static s32 SwapRGB(u16 color) {
    u32 g = color & 0x3E0;
    u32 r = color & 0x1F;
    u32 b = (color & 0x7C00) >> 10;
    return (r << 10) | (b | g);
}

// Big-endian RGB to the console's BGR, in place.
static void RawImageConvert(RawImage* img) {
    s32 size;
    s32 i;
    s32 limit;     // a copy of size, a plain loop gives other code
    s32 unused[2]; // the original reserves this room
    u16 w, h;

    w = SWAP16(img->width);
    h = SWAP16(img->height);
    size = w * h;
    if (size > 0) {
        i = 0;
        limit = size;
        do {
            img->pixels[i] = SwapRGB(SWAP16(img->pixels[i]));
            i++;
        } while (i < limit);
    }
}

// An x or y of -1 centres the image. Returns 0, or the word of the magic that is wrong.
static u16 RawImageLoad(RawImage* img, s32 x, s32 y) {
    RECT rect;
    s32 w, h;
    u16 magic;

    if ((magic = img->magic[0]) != 0x4152) { // "RA"
        return magic;
    }
    if ((magic = img->magic[1]) != 0x2057) { // "W "
        return magic;
    }
    if ((magic = img->magic[2]) != 0x4752) { // "RG"
        return magic;
    }
    if ((magic = img->magic[3]) != 0x2042) { // "B "
        return magic;
    }

    w = SWAP16(img->width);
    h = SWAP16(img->height);
    if (x == -1) {
        x = (SCREEN_WIDTH - (w & 0xFFFF)) / 2;
    }
    rect.w = w;
    if (y == -1) {
        y = (SCREEN_HEIGHT - (h & 0xFFFF)) / 2;
    }
    rect.x = x;
    rect.y = y + SCREEN_Y;
    rect.h = h;
    LoadImage(&rect, (u_long*)img->pixels);
    return 0;
}
