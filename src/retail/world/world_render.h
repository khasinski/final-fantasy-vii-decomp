#ifndef WORLD_RENDER_H
#define WORLD_RENDER_H

#include "world_private.h"

#ifdef RETAIL_JP
#define SCRIPT_WORDS 0x1E00
#else
#define SCRIPT_WORDS 0x1C00
#endif

extern s32 g_WorldPreloadedTextures;
extern s32 g_WorldScreenShift;
extern s32 g_WorldScreenTargetShift;
extern s32 g_WorldSkyVisible;
extern s32 g_WorldScreenDistance;
extern s32 g_WorldShaking;
extern WorldBuffer g_WorldBuffers[2];
extern POLY_G4 g_WorldSky[2];
extern CVECTOR g_WorldSkyBottom;
extern DR_MODE g_WorldSkyModes[2];
extern CVECTOR g_WorldSkyTop;
extern MATRIX g_WorldViewOffset;
extern MATRIX g_WorldViewRotation;

extern u32 g_WorldPalettes[PALETTE_WORDS];
extern u32 g_WorldScript[SCRIPT_WORDS];
extern s32 g_WorldBufferIndex;
extern POLY_GT3* g_WorldTriangles;
extern POLY_GT3* g_WorldNextTriangle;
extern s32 g_WorldUnusedState; // only cleared

extern u8 g_WorldKawaiParam0; // only written
extern DR_MODE g_WorldDrawModes[2];

extern s32 g_WorldHorizonY;
extern POLY_FT4 g_WorldHorizon[2][3];
extern POLY_FT4 g_WorldMeteor[2];
extern s32 g_WorldMeteorVisible;
extern s32 g_WorldHorizonScroll;
extern s32 g_WorldHorizonAngle;

// world_data.c
void WorldDebugError(s32 code);
void WorldSetRenderBuffers(void);
s32 WorldGetCurrRenderBufferId(void);
POLY_GT3* WorldAllocPrims(s32 count);
void WorldLoadTxzDataAndInit(s32 file);

// world_render.c
void WorldPrimitivesInit(void);
void WorldPrepareForRender(void);
void WorldRenderAll(s16 frames);
void WorldSetShaking(s32 on);
OT_TYPE* WorldGetSkyOt(void);

// world_panorama.c
void WorldCreateSkyboxOverlayRenderBuffers(void);
POLY_G4* WorldGetSkyboxOverlayCurrRenderBuffer(void);
DR_MODE* WorldGetSkyDrawMode(void);
void WorldUpdateSkyboxOverlayVertexes(s16 angle);
void WorldInitOverlayTexturePrims(void);
void WorldHorizonDraw(s16 angle);
void WorldSetMeteorVisible(s32 on);
void WorldLightInit(void);

#endif
