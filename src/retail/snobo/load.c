//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <common.h>
#include <libgte.h>
#include <libgpu.h>

typedef struct {
    s32 sector;
    s32 size;
} SnowFile;

#define SNOW_SOUND_BUFFER 0x801FC000
#define SNOW_TEXTURE_BUFFER 0x80120000
#define SNOW_MODEL_BUFFER 0x80180000

extern SnowFile g_SnowSoundFile;
extern SnowFile g_SnowTextureFile;
extern SnowFile g_SnowModelFile;
extern s32 g_SnowTextureOffsets[7];

void SysCdromStartLoadLzs(s32 sector, s32 size, u32 dst, void (*callback)(void));
s32 SystemCdromReadChain(void);
void SnowRelocateTmd(u32 tmd);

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
    for (i = 0; i < 7; i++) {
        OpenTIM((u_long*)(g_SnowTextureOffsets[i] + SNOW_TEXTURE_BUFFER));
        ReadTIM(&tim);
        LoadImage(tim.prect, tim.paddr);
        if (tim.crect) {
            LoadImage(tim.crect, tim.caddr);
        }
    }
    DrawSync(0);
    DrawSync(0);
}

void SnowLoadModels(void) {
    SysCdromStartLoadLzs(g_SnowModelFile.sector, g_SnowModelFile.size, SNOW_MODEL_BUFFER, NULL);
    while (SystemCdromReadChain()) {
    }
    SnowRelocateTmd(SNOW_MODEL_BUFFER);
}
