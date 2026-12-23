// The screens that the western releases show at the start: a warning (PAL only), then the logo of the publisher.

#define LOGO_WIDTH 640
#define LOGO_HEIGHT 480
#define LOGO_FILE_BUFFER 0x80180000
#define LOGO_BUFFER 0x80100000
#define LOGO_LINE_SIZE (LOGO_WIDTH * 2)
#define LOGO_FRAMES 300
#define FADE_STEP 2
#define FADE_BLACK 254
#define BLEND_SUBTRACT 2
#define SECTOR_SIZE 2048

#ifdef ENDING_PAL
#define LOGO_FILE "\\STARTUP\\SCEEP2.LZS;1"
#define LOGO_FIRST_LINE 8
#define LOGO_END_LINE 488
#else
#define LOGO_FILE "\\STARTUP\\SCEAP.LZS;1"
#define LOGO_FIRST_LINE 0
#define LOGO_END_LINE 480
#endif

extern OT_TYPE g_logoFadeOT[];
extern DR_MODE g_logoFadeDrMode[];
extern TILE g_logoFadeTile[];

static const char s_ReadError[] = "scea file read error\n";

// Darkens a part of the screen
#define DRAW_LOGO_FADE(buffer, x, y, width, height, r, g, b)                                                           \
    ClearOTagR(&g_logoFadeOT[buffer], 1);                                                                              \
    SetTile(&g_logoFadeTile[buffer]);                                                                                  \
    SetSemiTrans(&g_logoFadeTile[buffer], 1);                                                                          \
    setXY0(&g_logoFadeTile[buffer], x, y);                                                                             \
    setWH(&g_logoFadeTile[buffer], width, height);                                                                     \
    setRGB0(&g_logoFadeTile[buffer], r, g, b);                                                                         \
    AddPrim(&g_logoFadeOT[buffer], &g_logoFadeTile[buffer]);                                                           \
    tpage = GetTPage(2, BLEND_SUBTRACT, 0, 0);                                                                         \
    SetDrawMode(&g_logoFadeDrMode[buffer], 1, 1, tpage, NULL);                                                         \
    AddPrim(&g_logoFadeOT[buffer], &g_logoFadeDrMode[buffer]);                                                         \
    DrawOTag(&g_logoFadeOT[buffer])

// Copies the lines of the field that is not on the screen: the logo has the full height of an interlaced picture
#define DRAW_LOGO_FIELD()                                                                                              \
    field = GetODE() ^ 1;                                                                                              \
    source = (u8*)(field * LOGO_LINE_SIZE + LOGO_BUFFER);                                                              \
    setRECT(&rect, 0, 0, LOGO_WIDTH, 1);                                                                               \
    rect.y = field + LOGO_FIRST_LINE;                                                                                  \
    while (rect.y < LOGO_END_LINE) {                                                                                   \
        LoadImage(&rect, (u_long*)source);                                                                             \
        DrawSync(0);                                                                                                   \
        rect.y += 2;                                                                                                   \
        source += LOGO_LINE_SIZE * 2;                                                                                  \
    }

#ifdef ENDING_PAL
#define WARNING_HEIGHT 240
#define START_WARNING_FRAME()                                                                                          \
    buffer = buffer == 0;                                                                                              \
    g_CurrentDispEnv->screen.y = PAL_SCREEN_Y;                                                                         \
    StartFrame(0);                                                                                                     \
    LoadImage(&g_CurrentDrawEnv->clip, (u_long*)LOGO_FILE_BUFFER);                                                     \
    DrawSync(0)
#define START_LOGO_FRAME()                                                                                             \
    buffer = buffer == 0;                                                                                              \
    g_CurrentDispEnv->screen.y = PAL_SCREEN_Y;                                                                         \
    StartFrame(0)
#define FADE_AREA 30, 208, 580, 74
#else
#define START_LOGO_FRAME()                                                                                             \
    buffer = buffer == 0;                                                                                              \
    StartFrame(0)
#define FADE_AREA 30, 200, 580, 74
#endif
#define DRAW_FADE(area) DRAW_LOGO_FADE area

void ENDING_SceaLoop(void) {
    RECT rect;
    CdlFILE file;
    s32 buffer;
    s32 r;
    s32 g;
    s32 b;
    s32 i;
    s32 result;
    s32 field;
    s32 tpage;
    u8* source;

#ifdef ENDING_PAL
    SetGameResolution(LOGO_WIDTH, WARNING_HEIGHT, 512, 0, 0, 0);
    setRECT(&rect, 0, 0, 1024, 512);
    ClearImage(&rect, 0, 0, 0);
    StartFrame(0);
    SetDispMask(1);
    do {
        result = (s32)CdSearchFile(&file, "\\STARTUP\\WARNING.TIM;1");
        if (result <= 0) {
            if (result >= -1) {
                printf(s_ReadError);
                return;
            }
        }
        CdControlB(CdlSetloc, (u_char*)&file, NULL);
        CdRead((file.size + SECTOR_SIZE - 1) / SECTOR_SIZE, (u_long*)LOGO_FILE_BUFFER, CdlModeSpeed);
        do {
            result = CdReadSync(1, NULL);
        } while (result > 0);
    } while (result != 0);

    b = FADE_BLACK;
    g = FADE_BLACK;
    r = FADE_BLACK;
    while (r > 0) {
        START_WARNING_FRAME();
        DRAW_FADE((buffer, 0, 0, LOGO_WIDTH, WARNING_HEIGHT, r, g, b));
        r -= FADE_STEP;
        g -= FADE_STEP;
        b -= FADE_STEP;
    }
    for (i = 0; i < LOGO_FRAMES; i++) {
        START_WARNING_FRAME();
    }
    while (r < FADE_BLACK) {
        START_WARNING_FRAME();
        DRAW_FADE((buffer, 0, 0, LOGO_WIDTH, WARNING_HEIGHT, r, g, b));
        r += FADE_STEP;
        g += FADE_STEP;
        b += FADE_STEP;
    }
#endif

    SetGameResolution(LOGO_WIDTH, LOGO_HEIGHT, 512, 0, 0, 0);
#ifdef ENDING_PAL
    setRECT(&rect, 0, 0, 1024, 512);
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
#endif
    do {
        result = (s32)CdSearchFile(&file, LOGO_FILE);
        if (result <= 0) {
            if (result >= -1) {
                printf(s_ReadError);
                return;
            }
        }
        CdControlB(CdlSetloc, (u_char*)&file, NULL);
        CdRead((file.size + SECTOR_SIZE - 1) / SECTOR_SIZE, (u_long*)LOGO_FILE_BUFFER, CdlModeSpeed);
        do {
            result = CdReadSync(1, NULL);
        } while (result > 0);
    } while (result != 0);
    SystemLzsDecompress((u8*)LOGO_FILE_BUFFER, (u8*)LOGO_BUFFER);
#ifdef ENDING_PAL
    StartFrame(0);
#endif
    SetDispMask(1);

    b = FADE_BLACK;
    g = FADE_BLACK;
    r = FADE_BLACK;
    while (r > 0) {
        START_LOGO_FRAME();
        DRAW_LOGO_FIELD();
        DRAW_FADE((buffer, FADE_AREA, r, g, b));
        r -= FADE_STEP;
        g -= FADE_STEP;
        b -= FADE_STEP;
    }
    for (i = 0; i < LOGO_FRAMES; i++) {
        START_LOGO_FRAME();
        DRAW_LOGO_FIELD();
    }
    while (r < FADE_BLACK) {
        START_LOGO_FRAME();
        DRAW_LOGO_FIELD();
        DRAW_FADE((buffer, FADE_AREA, r, g, b));
        r += FADE_STEP;
        g += FADE_STEP;
        b += FADE_STEP;
    }
    SetDispMask(0);
}
