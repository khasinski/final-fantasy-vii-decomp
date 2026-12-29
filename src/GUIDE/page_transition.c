//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "page.h"

s32 g_BackRequest;

void GuideOpenDebugFont(void);
s32 GsGetActiveBuff(void);

// A transition that ends at once. Its table is at 0x800BAA60.
void GuideEmptyStart(void) {}
void GuideEmptyUpdate(void) {}
void GuideEmptyDraw(void) {}
s32 GuideEmptyRunning(void) { return 0; }

void GuideSetPageLink(GuidePageLink* link) {
    g_FrameCounter = 1;
    if (link) {
        g_PageLink = link;
    }
}

// The old page and the new one lie side by side in VRAM while the transition runs.
void GuideRunTransition(void) {
    RECT rect;
    GuideTransition* transition;
    s32 width = g_PreviousPage->width;
    s32 i;
    s32 j;

    DrawSync(0);
    GuideUpdate(0);
    GuideDraw(g_CurrentPage, 1);
    if (g_FrameCounter) {
        g_FrameCounter = 0;
        transition = &g_PageLink->transition;
    } else if (g_PageTimer > g_PageCounter) {
        if (!g_PreviousPage->back.transition.ops) {
            transition = NULL; // a dead store that the original has too
            return;
        }
        transition = &g_PreviousPage->back.transition;
    } else {
        if (!g_PreviousPage->forward || !g_PreviousPage->forward[(s16)g_PreviousPage->selection].transition.ops) {
            transition = NULL;
            return;
        }
        transition = &g_PreviousPage->forward[(s16)g_PreviousPage->selection].transition;
    }
    DrawSync(0);
    VSync(0);
    GuideSwapBuffers();
    GsSortClear(0, 0, 0, &g_OrderingTables[g_Buffer]);
    DrawOTag((OT_TYPE*)g_OrderingTables[g_Buffer].tag);
    DrawSync(0);
    printf("\r\n");
    // Set the mask bit of every pixel of both pictures, half a picture at a time.
    for (i = 0; i < 2; i++) {
        rect.x = 0;
        rect.y = i * 120;
        rect.w = width;
        rect.h = 120;
        VSync(0);
        StoreImage(&rect, g_GuideConfig->buffer);
        DrawSync(0);
        for (j = 0; j < width * 60; j++) {
            ((u32*)g_GuideConfig->buffer)[j] |= 0x80008000;
        }
        rect.x = width;
        rect.y = i * 120;
        rect.w = width;
        rect.h = 120;
        LoadImage(&rect, g_GuideConfig->buffer);
        DrawSync(0);
    }
    for (i = 0; i < 2; i++) {
        rect.x = 0;
        rect.y = i * 120 + 240;
        rect.w = width;
        rect.h = 120;
        VSync(0);
        StoreImage(&rect, g_GuideConfig->buffer);
        DrawSync(0);
        for (j = 0; j < width * 60; j++) {
            ((u32*)g_GuideConfig->buffer)[j] |= 0x80008000;
        }
        rect.x = width;
        rect.y = i * 120 + 256;
        rect.w = width;
        rect.h = 120;
        LoadImage(&rect, g_GuideConfig->buffer);
        DrawSync(0);
    }
    rect.x = width;
    rect.y = 0;
    rect.w = width;
    rect.h = 240;
    MoveImage(&rect, 0, 240);
    DrawSync(0);
    if (transition->ops->before) {
        transition->ops->before();
    }
    transition->ops->start(transition->args[0], transition->args[1], transition->args[2], transition->args[3]);
    GuideFrameLoop(g_PreviousPage->width, g_PreviousPage->height, g_Buffer, transition->ops->update,
                   transition->ops->draw, transition->ops->running);
    if (transition->ops->after) {
        transition->ops->after();
    }
    DrawSync(0);
    rect.x = width;
    rect.y = 256;
    rect.w = width;
    rect.h = 240;
    MoveImage(&rect, 0, 240 - g_Buffer * 240);
    DrawSync(0);
    GuideSetOffsets(0, 0, 0, 240);
    g_Buffer = 1;
    if (GsGetActiveBuff()) {
        GuideSwapBuffers();
    }
    GuideBeginFrame();
    if (width == 512) {
        GuideOpenDebugFont();
    }
}

void GuideSetWipes(GuideWipe* close, GuideWipe* open) {
    g_FrameCounter = 1;
    g_CloseWipe = close;
    g_OpenWipe = open;
}

void GuideSelectWipes(void) {
    if (g_FrameCounter) {
        g_FrameCounter = 0;
        return;
    }
    if (g_PageTimer < g_PageCounter) {
        if (!g_PreviousPage->forward || !g_PreviousPage->forward[(s16)g_PreviousPage->selection].open) {
            g_OpenWipe = NULL;
            g_CloseWipe = NULL;
            return;
        }
        g_OpenWipe = g_PreviousPage->forward[(s16)g_PreviousPage->selection].open;
        g_CloseWipe = g_PreviousPage->forward[(s16)g_PreviousPage->selection].close;
    } else {
        if (!g_PreviousPage->back.open) {
            g_OpenWipe = NULL;
            g_CloseWipe = NULL;
            return;
        }
        g_OpenWipe = g_PreviousPage->back.open;
        g_CloseWipe = g_PreviousPage->back.close;
    }
}

void GuideRunWipes(void) {
    RECT rect; // unused in the original as well
    DISPENV display;

    if (!g_CloseWipe) {
        return;
    }
    if (g_CloseWipe->begin) {
        g_CloseWipe->begin();
    }
    if (g_CloseWipe->run) {
        g_CloseWipe->run();
    }
    if (g_CloseWipe->end) {
        g_CloseWipe->end();
    }
    DrawSync(0);
    VSync(0);
    g_Buffer = 1;
    GuideSetOffsets(0, 0, 0, 240);
    if (GsGetActiveBuff()) {
        GuideSwapBuffers();
    }
    GuideBeginFrame();
    if (g_CloseWipe) {
        GuideLoadPage(g_RequestedPage, -1);
        DrawSync(0);
        GuideUpdate(0);
        GuideDraw(g_CurrentPage, 1);
        DrawSync(0);
    }
    GuideSwapBuffers();
    if (g_CloseWipe) {
        GsSortClear(0, 0, 0, &g_OrderingTables[g_Buffer]);
        DrawOTag((OT_TYPE*)g_OrderingTables[g_Buffer].tag);
        DrawSync(0);
        if (g_OpenWipe->begin) {
            g_OpenWipe->begin();
        }
        if (g_OpenWipe->run) {
            g_OpenWipe->run();
        }
        if (g_OpenWipe->end) {
            g_OpenWipe->end();
        }
    }
    SetDefDispEnv(&display, 0, 240, 640, 240);
    VSync(0);
    PutDispEnv(&display);
    GuideSetOffsets(0, 0, 0, 240);
    g_Buffer = 0;
    if (!GsGetActiveBuff()) {
        GuideSwapBuffers();
    }
    GuideBeginFrame();
    GuideOpenDebugFont();
}

void GuideGoBack(void) { g_BackRequest = 1; }

void GuideGoBackToTarget(void) { g_BackRequest = 2; }
