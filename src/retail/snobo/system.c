//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "snow.h"
#include <libgte.h>
#include <libgpu.h>
#include <libetc.h>
#include "tmd.h"

typedef struct {
    s32 sector;
    s32 size;
} SnowFile;

#define SNOW_TEXTURE_BUFFER 0x80120000
#ifdef SNOW_SECOND_COURSE
#define SNOW_SOUND_BUFFER 0x801F8000
#ifdef RETAIL_JP
#define SNOW_MODEL_BUFFER 0x80180000
#define SNOW_TEXTURE_COUNT 16
#else
#define SNOW_MODEL_BUFFER 0x80178000
#if defined(RETAIL_JP_INT)
#define SNOW_TEXTURE_COUNT 17
#elif defined(RETAIL_PAL_DE)
#define SNOW_TEXTURE_COUNT 19
#else
#define SNOW_TEXTURE_COUNT 18
#endif
#endif
#else
#define SNOW_SOUND_BUFFER 0x801FC000
#define SNOW_MODEL_BUFFER 0x80180000
#define SNOW_TEXTURE_COUNT 7
#endif

#define SNOW_OT_SIZE 0x1000

extern u32 g_SnowPrevButtons;
extern u32 g_SnowRepeatButtons;
extern s32 g_SnowRepeatTimer;
extern s32 g_SnowFrameIdx;
extern DRAWENV g_SnowDrawEnv[2];
extern DISPENV g_SnowDispEnv[2];
extern u_long g_SnowOtBuffers[2][SNOW_OT_SIZE];
extern u8 g_SnowPrimBuffers[2][0xD000];
extern s16 g_SnowPrimCount;
extern SnowFile g_SnowSoundFile;
extern SnowFile g_SnowTextureFile;
extern SnowFile g_SnowModelFile;
extern s32 g_SnowTextureOffsets[SNOW_TEXTURE_COUNT];

u32 InputReadPadsRaw(s32 id);
void SysCdromStartLoadLzs(s32 sector, s32 size, u32 dst, void (*callback)(void));
s32 SystemCdromReadChain(void);
void SnowRelocateTmd(SnowTmdHeader* model);

void SnowReadPad(void) {
    u32 buttons;
    u32 prev;

    g_SnowPrevButtons = g_SnowButtons;
    buttons = InputReadPadsRaw(0);
    prev = g_SnowPrevButtons;
    g_SnowButtons = buttons;
    g_SnowPressedButtons = (prev ^ buttons) & buttons;
    if (prev != buttons) {
        g_SnowRepeatTimer = 0;
    }
    g_SnowRepeatButtons = (g_SnowRepeatTimer == 0 || g_SnowRepeatTimer >= 16) ? buttons : 0;
    g_SnowRepeatTimer++;
}

void SnowLoadSounds(void) {
    SysCdromStartLoadLzs(g_SnowSoundFile.sector, g_SnowSoundFile.size, SNOW_SOUND_BUFFER, NULL);
    while (SystemCdromReadChain()) {
    }
}

void SnowLoadTextures(void) {
    TIM_IMAGE tim;
    s32 i;

    SysCdromStartLoadLzs(g_SnowTextureFile.sector, g_SnowTextureFile.size, SNOW_TEXTURE_BUFFER, NULL);
    while (SystemCdromReadChain()) {
    }
    for (i = 0; i < SNOW_TEXTURE_COUNT; i++) {
        OpenTIM((u_long*)(g_SnowTextureOffsets[i] + SNOW_TEXTURE_BUFFER));
        ReadTIM(&tim);
        LoadImage(tim.prect, tim.paddr);
#ifdef SNOW_SECOND_COURSE
        LoadImage(tim.crect, tim.caddr);
    }
#else
        if (tim.crect) {
            LoadImage(tim.crect, tim.caddr);
        }
    }
    DrawSync(0);
#endif
    DrawSync(0);
}

void SnowLoadModels(void) {
    SysCdromStartLoadLzs(g_SnowModelFile.sector, g_SnowModelFile.size, SNOW_MODEL_BUFFER, NULL);
    while (SystemCdromReadChain()) {
    }
    SnowRelocateTmd((SnowTmdHeader*)SNOW_MODEL_BUFFER);
}

void SnowSwapDrawBuffers(void) {
    g_SnowFrameIdx ^= 1;
    g_SnowOt = g_SnowOtBuffers[g_SnowFrameIdx];
    ClearOTagR(g_SnowOt, SNOW_OT_SIZE);
    g_SnowPrim = g_SnowPrimBuffers[g_SnowFrameIdx];
}

void SnowSwapBuffers(void) {
    DrawSync(0);
    VSync(g_SnowPaused ? 2 : 0);
    PutDrawEnv(&g_SnowDrawEnv[g_SnowFrameIdx]);
    PutDispEnv(&g_SnowDispEnv[g_SnowFrameIdx]);
    DrawOTag(&g_SnowOtBuffers[g_SnowFrameIdx][SNOW_OT_SIZE - 1]);
    g_SnowPrimCount = 0;
}
