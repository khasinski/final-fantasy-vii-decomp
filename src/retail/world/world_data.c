//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define WORLD_TEXTURES 0x80117000 // unpacked from the copy which the field loaded in advance
#define WORLD_DATA 0x8013A7CC     // the packed file goes to the same place, after its size
#define WORLD_REST_DATA 0x80190000
#define WORLD_REST_TARGET 0x8013A800
#define FIRST_MAP_WITHOUT_PRELOAD 11
#define PALETTE_WORDS 0x200
#define ANIMATION_WORDS 0x3800
#ifdef RETAIL_JP
#define SCRIPT_WORDS 0x1E00
#else
#define SCRIPT_WORDS 0x1C00
#endif
#define NUM_WATER_PALETTES 16
#define MAX_TRIANGLES 0xD00 // of one frame
#define LOAD_TRIES 10000

#if defined(RETAIL_PAL) || defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) ||               \
    defined(RETAIL_PAL_ES_REV1)
#define WORLD_PAL
#endif

extern WorldBuffer g_WorldBuffers[2];
extern u32 g_WorldPalettes[PALETTE_WORDS];
extern u32 g_WorldTextureAnimations[ANIMATION_WORDS];
extern u32 g_WorldScript[SCRIPT_WORDS];
extern s32 g_WorldCameraHeight;
extern s32 g_WorldRiseSpeed;
extern s32 g_WorldRise;
extern struct WorldTriangle* g_WorldTrackLastTriangle;
extern s32 g_WorldCameraTiltSpeed;
extern s32 g_WorldCameraZoomSpeed;
extern s32 g_WorldCameraTurnSpeed;
extern s32 g_WorldDanceSteps;
extern s32 g_WorldChocoboKind;
extern s32 g_WorldFogDistance;
extern s32 g_WorldBufferIndex;
extern u8 g_WorldSecondBuffer; // the same for the functions which draw models
extern POLY_GT3* g_WorldTriangles;
extern POLY_GT3* g_WorldNextTriangle;
extern s32 g_WorldUnusedState; // only cleared

void WmLzsDecompress(s32* source, u8* target);
void WmInitMusicData(WorldDataHeader* file);
void WmInitModelVariablesAndArray(void);
void WorldModelsLoad(s16 file);
void WmLoadTexturesToVram(u32* textures);
void WorldPaletteInit(void);
void WorldPaletteUpdate(s32 row);

// The code of the error went to the screen of the developers
void WmDebugError(s32 code) {}

void WmSetRenderBuffers(void) {
    s32 index;
    POLY_GT3* triangles;

    index = g_WorldBufferIndex == 0;
    g_WorldBufferIndex = index;
    g_WorldOt = g_WorldBuffers[index].ot;
    triangles = g_WorldBuffers[index].triangles;
    g_WorldBuffer = &g_WorldBuffers[index];
    g_WorldTriangles = triangles;
    g_WorldNextTriangle = triangles;
    g_WorldSecondBuffer = g_WorldBufferIndex;
}

s32 WmGetCurrRenderBufferId(void) { return g_WorldBufferIndex; }

POLY_GT3* WorldAllocPrims(s32 count) {
    POLY_GT3* first;
    POLY_GT3* next;
    POLY_GT3* result;

    first = g_WorldNextTriangle;
    next = (POLY_GT3*)(count * sizeof(POLY_GT3) + (u32)first); // an index gives the sum in the other order
    if (next < g_WorldTriangles + MAX_TRIANGLES) {
        g_WorldNextTriangle = next;
        result = first;
    } else {
        WmDebugError(1);
    }
    return result;
}

// Loads a file and starts over when the drive does not answer
void WmLoadTxzFile(s32 sector, s32 size, u_long* target, s32 compressed) {
    s32 (*load)(s32 sector, size_t size, u_long* target, void (*done)());
    s32 i;

    while (1) {
        load = SystemLoadFileBySector;
        if (compressed) {
            load = SysCdromStartLoadLzs;
        }
        if (load(sector, size, target, NULL) != 0) {
            i = LOAD_TRIES;
        } else {
            for (i = 0; i < LOAD_TRIES; i++) {
                if (SystemCdromReadChain() == 0) {
                    break;
                }
                VSync(0);
            }
        }
        if (i < LOAD_TRIES) {
            break;
        }
        SysCdromInit();
    }
}

void WorldClearUnusedState(void) { g_WorldUnusedState = 0; }

void WmLoadTxzDataAndInit(s32 fileIndex) {
    s16 index = fileIndex;
    RECT rect;
    WorldDataHeader* file;
    u32* source;
    u32* end;
    u32* target;
    s32 i;

    g_WorldBuffers[0].triangles = (POLY_GT3*)0x801BD800;
    g_WorldBuffers[1].triangles = (POLY_GT3*)0x801DE000;
    SetDefDrawEnv(&g_WorldBuffers[0].draw, 0, 8, 320, 224);
    SetDefDrawEnv(&g_WorldBuffers[1].draw, 0, 240, 320, 224);
    g_WorldBuffers[1].draw.isbg = 1;
    g_WorldBuffers[0].draw.isbg = 1;
    g_WorldBuffers[0].draw.r0 = 0;
    g_WorldBuffers[0].draw.g0 = 0;
    g_WorldBuffers[0].draw.b0 = 0;
    g_WorldBuffers[1].draw.r0 = 0;
    g_WorldBuffers[1].draw.g0 = 0;
    g_WorldBuffers[1].draw.b0 = 0;
#ifdef WORLD_PAL
    SetDefDispEnv(&g_WorldBuffers[0].display, 0, 232, 320, 240);
    SetDefDispEnv(&g_WorldBuffers[1].display, 0, 0, 320, 240);
    g_WorldBuffers[1].display.screen.y = 24;
    g_WorldBuffers[0].display.screen.y = 24;
#else
    SetDefDispEnv(&g_WorldBuffers[0].display, 0, 240, 320, 224);
    SetDefDispEnv(&g_WorldBuffers[1].display, 0, 8, 320, 224);
    g_WorldBuffers[1].display.screen.y = 8;
    g_WorldBuffers[0].display.screen.y = 8;
    g_WorldBuffers[1].display.screen.h = 224;
    g_WorldBuffers[0].display.screen.h = 224;
#endif
    if (index >= FIRST_MAP_WITHOUT_PRELOAD) {
        g_WorldPreloadedModule = 0;
    }
    if (g_WorldPreloadedModule) {
        WmLzsDecompress((s32*)g_WorldPreloadedModule, (u8*)WORLD_TEXTURES);
        WmLoadTxzFile(g_WorldRestFiles[index * 2 + FILE_SECTOR], g_WorldRestFiles[index * 2 + FILE_SIZE],
                      (u_long*)WORLD_REST_DATA, 1);
        while (g_VSyncRenderMode) {
        }
        for (source = (u32*)WORLD_TEXTURES; *source; source += *source >> 2) {
            LoadImage((RECT*)(source + 1), source + 3);
        }
        file = (WorldDataHeader*)(WORLD_REST_DATA + 4);
        g_WorldPreloadedModule = 0;
        DrawSync(0);
        source = SECTION(file, file->rest);
        end = SECTION(source, file->textures);
        for (target = (u32*)WORLD_REST_TARGET; source < end;) {
            *target++ = *source++;
        }
    } else {
        WmLoadTxzFile(g_WorldDataFiles[index * 2 + FILE_SECTOR], g_WorldDataFiles[index * 2 + FILE_SIZE],
                      (u_long*)WORLD_DATA, 1);
        while (g_VSyncRenderMode) {
        }
        file = (WorldDataHeader*)(WORLD_DATA + 4);
    }
    source = SECTION(file, file->palettes);
    for (i = 0; source < SECTION(file, file->palettes) + PALETTE_WORDS; i++) {
        g_WorldPalettes[i] = *source++;
    }
    source = (u32*)file + ((file->palettes >> 2) + PALETTE_WORDS);
    while (*source) {
        LoadImage((RECT*)(source + 1), source + 3);
        source += *source >> 2;
    }
    source = SECTION(file, file->animations);
    for (i = 0; i < ANIMATION_WORDS; i++) {
        g_WorldTextureAnimations[i] = *source++;
    }
    if (g_WorldMapId >= WORLD_MAP_UNDERWATER) {
        g_WorldTextureAnimations[0] = 0;
    }
    source = SECTION(file, file->scripts);
    for (i = 0; i < SCRIPT_WORDS; i++) {
        g_WorldScript[i] = *source++;
    }
    WmInitMusicData(file);
    WmInitModelVariablesAndArray();
    WorldModelsLoad(index);
    WmLoadTexturesToVram(SECTION(file, file->textures));
    setRECT(&rect, 0, 0, 320, 480);
    ClearImage(&rect, 0, 0, 0);
    if (g_WorldMapId == WORLD_MAP_UNDERWATER) {
        WorldPaletteInit();
        for (i = 1; i < NUM_WATER_PALETTES; i++) {
            WorldPaletteUpdate(i);
            DrawSync(0);
        }
    }
    g_WorldFrameSteps = 2;
    g_WorldInputOn = 1;
    g_WorldScreenTargetShift = 160;
    g_WorldScreenShift = 160;
    g_WorldCameraHeight = 1500;
    g_WorldCameraDistance = 10000;
    g_WorldInputReason = 0;
    g_WorldSkyVisible = 0;
    g_WorldCanRise = 0;
    g_WorldInputDelay = 0;
    g_WorldCameraTransition = 0;
    g_WorldBoarding = 0;
    g_WorldRiseSpeed = 0;
    g_WorldRise = 0;
    g_WorldCameraRoll = 0;
    g_WorldCameraRotation = 0;
    g_WorldCameraAngle = 0;
    g_WorldCameraTargetAngle = 0;
    g_WorldGroundHeight = 0;
    g_WorldCameraTilt = 0;
    g_WorldTrackLastTriangle = NULL;
    g_WorldCameraTiltSpeed = 0;
    g_WorldCameraZoomSpeed = 0;
    g_WorldCameraTurnSpeed = 0;
    g_WorldPlayerDirection = 0;
    g_WorldDanceSteps = 0;
    g_WorldChocoboKind = 0;
    g_WorldFogDistance = 5000;
    g_WorldShaking = 0;
    g_WorldBufferIndex = 0;
    g_WorldControlMode = 0;
}
