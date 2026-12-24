//! PSYQ=3.3 CC1=2.6.3 COMM=true

#include <game.h>
#include <libetc.h>
#include "unzip.h"

// The battle ROM: a debug screen that picks a battle scene by number.

#define FILE_BUFFER 0x80160000
#define UNZIP_BUFFER 0x80180000
#define UNZIP_BLOCK_SIZE 0x2000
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

void SysBattleSwirlInit(void);
static void ScenePickerMain(void);
static void RawImageConvert(RawImage* img);
static u16 RawImageLoad(RawImage* img, s32 x, s32 y);

RECT text_box = {112, 410, 96, 32};

DRAWENV draw_env;
DISPENV disp_env;
s32 done;

static void ScenePickerInit(void) {
    ResetGraph(0);
    SetGraphDebug(0);
    SetDispMask(1);
    SetDefDispEnv(&disp_env, 0, SCREEN_Y, SCREEN_WIDTH, SCREEN_HEIGHT);
    SetDefDrawEnv(&draw_env, 0, 240, SCREEN_WIDTH, 224);
    disp_env.isrgb24 = 0;
    draw_env.dfe = 1;
    draw_env.dtd = 0;
    draw_env.isbg = 0;
    draw_env.tpage = 0;
    VSync(0);
    PutDispEnv(&disp_env);
    PutDrawEnv(&draw_env);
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

// Called once the file is in FILE_BUFFER.
static void LoadBackground(void) {
    if (Unzip((u8*)FILE_BUFFER, (u8*)UNZIP_BUFFER) > 0) {
        RawImageConvert((RawImage*)UNZIP_BUFFER);
        RawImageLoad((RawImage*)UNZIP_BUFFER, -1, -1);
    }
}

// The same for a pack of several images. Nothing calls it.
static void LoadImagePack(void) {
    u16 type;
    RawImage* img;

    SysGzipSetDataBlock((u8*)FILE_BUFFER);
    while ((type = SysGzipGetType()) != 0xFFFF) {
        img = (RawImage*)(UNZIP_BUFFER + type * UNZIP_BLOCK_SIZE);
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
        SysLoadYamadaFile(5, (void*)FILE_BUFFER, LoadBackground);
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
            if (!(pressed & PADselect)) {
                if (pressed & PADstart) {
                    quit = 1;
                    done = quit;
                    break;
                } else if (!(pressed & PADRright) && !(pressed & PADRup)) {
                    if (pressed & PADLup) {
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
                }
            }
            if (sceneId < -1) {
                sceneId = -1;
            } else if (sceneId > SCENE_ID_MAX) {
                sceneId = SCENE_ID_MAX;
            }
            ClearImage(&text_box, 255, 255, 255);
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
    s32 limit;
    s32 unused[2];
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
