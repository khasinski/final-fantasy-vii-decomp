//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"
#include <libetc.h>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define DRAW_HEIGHT 224
#define SWIRL_CELL_SIZE 16
#define SWIRL_QUAD_COLS (SCREEN_WIDTH / SWIRL_CELL_SIZE)
#define SWIRL_QUAD_ROWS (DRAW_HEIGHT / SWIRL_CELL_SIZE)
#define SWIRL_VERTEX_COLS (SWIRL_QUAD_COLS + 1)
#define SWIRL_VERTEX_ROWS (SWIRL_QUAD_ROWS + 1)
#define SWIRL_CENTER_X (SCREEN_WIDTH / 2)
#define SWIRL_CENTER_Y (DRAW_HEIGHT / 2)

#define SWIRL_DRAW_Y 240
#define SWIRL_TEXTURE_Y ((SCREEN_HEIGHT - DRAW_HEIGHT) / 2)
#define SWIRL_DISPLAY_Y (SWIRL_DRAW_Y - SWIRL_TEXTURE_Y)
#define SWIRL_PROJECTION_DISTANCE 480
#define SWIRL_TPAGE_X_MASK 0x3F

#define SWIRL_BLEND_INTERVAL 3
#define BLEND_AVERAGE 0
#define BLEND_ADD_QUARTER 3

#define SWIRL_STRIP_HEIGHT 32
#define SWIRL_STRIP_COUNT (DRAW_HEIGHT / SWIRL_STRIP_HEIGHT)
#define SWIRL_STRIP_PIXELS (SCREEN_WIDTH * SWIRL_STRIP_HEIGHT)
#define SWIRL_PIXEL_BUFFER ((u16*)0x80160000)
#define SWIRL_PIXEL_STP 0x8000 // makes the pixel semi-transparent

#define SWIRL_FADE_FRAME_THRESHOLD 42
#define SWIRL_STOP_FRAME_THRESHOLD 70
#define SWIRL_ROTATION_STEP 2
#define SWIRL_INITIAL_SCALE_DELTA 8
#define SWIRL_SCALE_ACCELERATION 6
#define SWIRL_SCALE_ONE 4096
#define SWIRL_INITIAL_INTENSITY 128

RECT g_SwirlRect = {0, SWIRL_DRAW_Y, SCREEN_WIDTH, DRAW_HEIGHT};

static SVECTOR g_SwirlRotation;
static s32 g_SwirlFrame;
static s16 g_SwirlScaleDelta;
static s32 g_SwirlRenderCounter;
static s32 g_SwirlColor;
static OT_TYPE g_SwirlOT[1];
static MATRIX g_SwirlMatrix;
static DRAWENV g_SwirlDrawEnv;
static DISPENV g_SwirlDispEnv;
static POLY_FT4 g_SwirlQuads[SWIRL_QUAD_COLS][SWIRL_QUAD_ROWS];
static SVECTOR g_SwirlVertices[SWIRL_VERTEX_COLS][SWIRL_VERTEX_ROWS];
static DVECTOR g_SwirlPoints[SWIRL_VERTEX_COLS][SWIRL_VERTEX_ROWS];
static VECTOR g_SwirlScale;

static void SysBattleSwirlUpdate(void) {
    CVECTOR color;
    long p, flag;
    s32 i, j;

    MoveImage(&g_SwirlRect, 0, SWIRL_TEXTURE_Y);
    if (g_SwirlFrame++ > SWIRL_FADE_FRAME_THRESHOLD) {
        if (g_SwirlColor) {
            g_SwirlColor--;
        }
        color.cd = g_SwirlQuads[0][0].code;
        color.r = g_SwirlColor;
        color.g = g_SwirlColor;
        color.b = g_SwirlColor;
        for (j = 0; j < SWIRL_QUAD_ROWS; j++) {
            for (i = 0; i < SWIRL_QUAD_COLS; i++) {
                *(CVECTOR*)&g_SwirlQuads[i][j].r0 = color;
            }
        }
        if (g_SwirlFrame > SWIRL_STOP_FRAME_THRESHOLD) {
            g_VSyncRenderMode = VSYNC_RENDER_NONE;
        }
    } else {
        for (j = 0; j < SWIRL_QUAD_ROWS; j++) {
            for (i = 0; i < SWIRL_QUAD_COLS; i++) {
                g_SwirlQuads[i][j].tpage =
                    GetTPage(2, g_SwirlFrame % SWIRL_BLEND_INTERVAL ? BLEND_AVERAGE : BLEND_ADD_QUARTER,
                             (i * SWIRL_CELL_SIZE) & ~SWIRL_TPAGE_X_MASK, 0);
            }
        }
    }

    RotMatrix(&g_SwirlRotation, &g_SwirlMatrix);
    ScaleMatrix(&g_SwirlMatrix, &g_SwirlScale);
    SetRotMatrix(&g_SwirlMatrix);
    SetTransMatrix(&g_SwirlMatrix);

    g_SwirlRotation.vz -= SWIRL_ROTATION_STEP;
    g_SwirlScaleDelta += SWIRL_SCALE_ACCELERATION;
    g_SwirlScale.vx += g_SwirlScaleDelta / 16;
    g_SwirlScale.vy += g_SwirlScaleDelta / 16;

    for (j = 0; j < SWIRL_VERTEX_ROWS; j++) {
        for (i = 0; i < SWIRL_VERTEX_COLS; i++) {
            RotTransPers(&g_SwirlVertices[i][j], (long*)&g_SwirlPoints[i][j], &p, &flag);
        }
    }

    ClearOTag(g_SwirlOT, 1);
    for (j = 0; j < SWIRL_QUAD_ROWS; j++) {
        for (i = 0; i < SWIRL_QUAD_COLS; i++) {
            setXY4(&g_SwirlQuads[i][j], g_SwirlPoints[i][j].vx, g_SwirlPoints[i][j].vy, g_SwirlPoints[i + 1][j].vx,
                   g_SwirlPoints[i + 1][j].vy, g_SwirlPoints[i][j + 1].vx, g_SwirlPoints[i][j + 1].vy,
                   g_SwirlPoints[i + 1][j + 1].vx, g_SwirlPoints[i + 1][j + 1].vy);
            AddPrim(g_SwirlOT, &g_SwirlQuads[i][j]);
        }
    }
}

void SysBattleSwirlRender(void) {
    if (!(g_SwirlRenderCounter++ & 1)) {
        DrawOTag(g_SwirlOT);
        SysBattleSwirlUpdate();
    }
}

static void SwirlInitDisplay(void) {
    g_VSyncRenderMode = VSYNC_RENDER_NONE;
    VSync(0);
    SetDefDispEnv(&g_SwirlDispEnv, 0, SWIRL_DISPLAY_Y, SCREEN_WIDTH, SCREEN_HEIGHT);
    SetDefDrawEnv(&g_SwirlDrawEnv, 0, SWIRL_DRAW_Y, SCREEN_WIDTH, DRAW_HEIGHT);
    g_SwirlDispEnv.isrgb24 = 0;
    g_SwirlDrawEnv.dfe = 1;
    g_SwirlDrawEnv.dtd = 0;
    g_SwirlDrawEnv.isbg = 0;
    g_SwirlDrawEnv.tpage = 0;
    PutDispEnv(&g_SwirlDispEnv);
    PutDrawEnv(&g_SwirlDrawEnv);
}

void SysBattleSwirlInit(void) {
    RECT rect;
    u16* pixels;
    s32 i, j;

    SwirlInitDisplay();
    InitGeom();
    SetGeomOffset(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    SetGeomScreen(SWIRL_PROJECTION_DISTANCE);
    g_SwirlRenderCounter = 0;
    if (!g_RenderBufferIndex) {
        setRECT(&rect, 0, SWIRL_TEXTURE_Y, SCREEN_WIDTH, DRAW_HEIGHT);
        MoveImage(&rect, 0, SWIRL_DRAW_Y);
    }

    for (i = 0; i < SWIRL_STRIP_COUNT; i++) {
        setRECT(&rect, 0, i * SWIRL_STRIP_HEIGHT + SWIRL_DRAW_Y, SCREEN_WIDTH, SWIRL_STRIP_HEIGHT);
        StoreImage(&rect, (u_long*)SWIRL_PIXEL_BUFFER);
        DrawSync(0);
        pixels = SWIRL_PIXEL_BUFFER;
        for (j = 0; j < SWIRL_STRIP_PIXELS * 2; j++) { // @bug twice as many as there are
            pixels[j] |= SWIRL_PIXEL_STP;
        }
        LoadImage(&rect, (u_long*)pixels);
        DrawSync(0);
    }

    setVector(&g_SwirlRotation, 0, 0, 0);
    setVector(&g_SwirlScale, 2160, 2160, SWIRL_SCALE_ONE); // overwritten by the next line
    setVector(&g_SwirlScale, 2120, 2120, SWIRL_SCALE_ONE);
    g_SwirlScaleDelta = SWIRL_INITIAL_SCALE_DELTA;
    g_SwirlFrame = 0;
    g_SwirlColor = SWIRL_INITIAL_INTENSITY;

    for (j = 0; j < SWIRL_VERTEX_ROWS; j++) {
        for (i = 0; i < SWIRL_VERTEX_COLS; i++) {
            setVector(&g_SwirlVertices[i][j], i * SWIRL_CELL_SIZE - SWIRL_CENTER_X,
                      j * SWIRL_CELL_SIZE - SWIRL_CENTER_Y, 0);
        }
    }

    for (j = 0; j < SWIRL_QUAD_ROWS; j++) {
        for (i = 0; i < SWIRL_QUAD_COLS; i++) {
            SetPolyFT4(&g_SwirlQuads[i][j]);
            SetSemiTrans(&g_SwirlQuads[i][j], 1);
            setRGB0(&g_SwirlQuads[i][j], g_SwirlColor, g_SwirlColor, g_SwirlColor);
            setUVWH(&g_SwirlQuads[i][j], (i * SWIRL_CELL_SIZE) & SWIRL_TPAGE_X_MASK,
                    j * SWIRL_CELL_SIZE + SWIRL_TEXTURE_Y, SWIRL_CELL_SIZE, SWIRL_CELL_SIZE);
            g_SwirlQuads[i][j].tpage = GetTPage(2, BLEND_AVERAGE, (i * SWIRL_CELL_SIZE) & ~SWIRL_TPAGE_X_MASK, 0);
        }
    }

    SysBattleSwirlUpdate();
    g_VSyncRenderMode = VSYNC_RENDER_SWIRL;
}
