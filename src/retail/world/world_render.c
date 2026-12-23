//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

typedef struct {
    u32 offset; // of the first frame
    u16 size;   // of one frame
    u8 frames;
    u8 speed; // vertical syncs per frame
} WorldTextureAnimation;

typedef struct {
    u32 count;
    WorldTextureAnimation items[1];
} WorldTextureAnimations;

extern WorldTextureAnimations g_WorldTextureAnimations; // the frames follow in the same file
extern DR_MODE g_WorldDrawModes[2];
extern s32 g_WorldSkyVisible;

void* WmGetSkyboxOverlayCurrRenderBuffer(void);
void* WmGetSkyboxOverlayCurrTextureSettingBuffer(void);

void WmRenderAll(s16 frames) {
    s32 far = WORLD_OT_FAR;
    u32 i;
    u32* image;
    s32 skip;
    u32* base;
    WorldTextureAnimation* animation;

    addPrim(&g_WorldOt[far], &g_WorldDrawModes[WmGetCurrRenderBufferId()]);
    if (g_WorldSkyVisible) {
        addPrim(&g_WorldOt[far], WmGetSkyboxOverlayCurrRenderBuffer());
        addPrim(&g_WorldOt[far], WmGetSkyboxOverlayCurrTextureSettingBuffer());
    }
    VSync(1);
    animation = g_WorldTextureAnimations.items;
    for (i = 0; i < g_WorldTextureAnimations.count; i++) {
        skip = (animation->size >> 2) * (VSync(-1) / animation->speed % animation->frames);
        base = (u32*)&g_WorldTextureAnimations + skip;
        // Offsets are in bytes; adding a word index to the pointer gives another order of instructions
        image = (u32*)((animation->offset >> 2) * 4 + (u32)base);
        animation++;
        LoadImage((RECT*)(image + 1), (u_long*)(image + 3));
    }
    DrawSync(0);
    VSync(frames - (frames == 1));
    ResetGraph(1);
    PutDrawEnv(&g_WorldBuffer->draw);
    PutDispEnv(&g_WorldBuffer->display);
    DrawOTag(&g_WorldOt[far]);
}
