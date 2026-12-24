//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

typedef struct {
    u32 offset; // of the first frame
    u16 size;   // of one frame
    u8 frames;
    u8 duration; // of one frame, in vertical syncs
} WorldTextureAnimation;

typedef struct {
    u32 count;
    WorldTextureAnimation items[1];
} WorldTextureAnimations;

typedef struct {
    u32 size; // in bytes, with this header
    RECT rect;
    u_long data[1];
} WorldImage;

#define SCREEN_CENTER_X 160

extern u8 g_WorldKawaiParam0; // only written
extern OT_TYPE* g_WorldKawaiOt;

void WmSetRenderBuffers(void);

extern WorldTextureAnimations g_WorldTextureAnimations; // the frames follow in the same file
extern DR_MODE g_WorldDrawModes[2];

POLY_G4* WmGetSkyboxOverlayCurrRenderBuffer(void);
DR_MODE* WmGetSkyboxOverlayCurrTextureSettingBuffer(void);

void WorldPrimitivesInit(void) {
    POLY_GT3* triangle;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < MAX_TRIANGLES; j++) {
            triangle = &g_WorldBuffers[i].triangles[j];
            setPolyGT3(triangle);
        }
        SetDrawMode(&g_WorldDrawModes[i], 0, 1, 0, NULL);
    }
    WmCreateSkyboxOverlayRenderBuffers();
}

void WmPrepareForRender(void) {
    s32 x;
    s32 y;

    WmSetRenderBuffers();
    SetGeomScreen(g_WorldScreenDistance);
    if (g_WorldShaking) {
        x = (WmRandom() >> 6) + SCREEN_CENTER_X - 2;
        y = (WmRandom() >> 6) - 2;
        SetGeomOffset(x, y + g_WorldScreenShift);
    } else {
        SetGeomOffset(SCREEN_CENTER_X, g_WorldScreenShift);
    }
    g_WorldKawaiParam0 = 12;
    g_WorldKawaiOt = g_WorldOt;
    ClearOTagR(g_WorldOt, WORLD_OT_SIZE);
}

void WmRenderAll(s16 frames) {
    s32 far = WORLD_OT_FAR;
    u32 i;
    WorldImage* image;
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
        skip = (animation->size >> 2) * (VSync(-1) / animation->duration % animation->frames);
        base = (u32*)&g_WorldTextureAnimations + skip;
        // Offsets are in bytes; adding a word index to the pointer gives another order of instructions
        image = (WorldImage*)((animation->offset >> 2) * 4 + (u32)base);
        animation++;
        LoadImage(&image->rect, image->data);
    }
    DrawSync(0);
    VSync(frames - (frames == 1));
    ResetGraph(1);
    PutDrawEnv(&g_WorldBuffer->draw);
    PutDispEnv(&g_WorldBuffer->display);
    DrawOTag(&g_WorldOt[far]);
}

void WmSetShaking(s32 on) { g_WorldShaking = on; }

// NULL while the sky is hidden
OT_TYPE* WorldGetSkyOt(void) {
    if (!g_WorldSkyVisible) {
        return NULL;
    }
    return &g_WorldOt[WORLD_OT_FAR];
}
