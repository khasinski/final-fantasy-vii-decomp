#ifndef GUIDE_DISPLAY_H
#define GUIDE_DISPLAY_H

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <libgs.h>

// The mode argument of GuideInitGraphics and GsInitGraph2.
enum { DISPLAY_INTERLACE = 1, DISPLAY_GPU_OFFSET = 4 };

typedef struct {
    s16 x, y;
} DisplayPoint;

// A node of the transformation tree.
typedef struct DisplayNode {
    u32 updated; // g_FrameNumber of the last evaluation, 0 to ask for a new one
    MATRIX local;
    MATRIX world;
    void* param;
    struct DisplayNode* parent;
    struct DisplayNode* child;
} DisplayNode;

typedef struct {
    VECTOR scale;
    SVECTOR rotation;
    VECTOR translation;
} DisplayNodeParam;

extern s32 g_ScreenWidth, g_ScreenHeight;
extern s16 g_ActiveBuffer;
extern u32 g_FrameNumber;
extern s16 g_DisplayX[2], g_DisplayY[2];
extern s16 g_DrawX[2], g_DrawY[2];
extern s16 g_ProjectionOffset;
extern u8* g_PacketCursor;
extern DRAWENV g_DrawEnvironment;
extern DISPENV g_ActiveDisplay;
extern RECT g_ClipArea;
extern BLK_FILL g_ClearPackets[2];
extern DisplayPoint g_ScreenCenter;
extern s16 g_DrawOffsetX, g_DrawOffsetY;
extern s32 g_NearClip, g_FarClip;
extern s32 g_LightMode;

extern MATRIX g_IdentityMatrix;
extern MATRIX g_ScreenMatrix; // identity with the height scaled to 4:3 pixels
extern MATRIX g_ViewMatrix;   // world to screen
extern MATRIX g_ViewMatrixCopy;
extern MATRIX g_LightMatrix;      // one row per light, pointing at it
extern MATRIX g_LightColorMatrix; // one column per light

void GuideSortPrimitive(void* primitive, GsOT* table, u16 depth);
void* GuideLinkPacket(void* packet, GsOT* table, u16 depth, s32 length);
void GuideInitDisplay(u16 width, u16 height, u16 mode, u16 dither, u16 rgb24);
void GuideInitGeometry(void);
void GuideResetDisplayState(u16 width, u16 height);
void GuideSetLightColors(MATRIX* colors);
void GuideGetLightColors(MATRIX* colors);
void GuideSetProjection(s32 distance);

void GsMulCoord2(MATRIX* left, MATRIX* right);

int printf(char* format, ...);

#endif
