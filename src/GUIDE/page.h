#ifndef GUIDE_PAGE_H
#define GUIDE_PAGE_H

#include "window.h"
#include <libgpu.h>
#include <libgs.h>

enum {
    PAGE_WIDE_BACKGROUND = 0x1, // with PAGE_BACKGROUND: the background lies in the frame buffer
    PAGE_KEEP_INPUT = 0x2,
    PAGE_BACKGROUND = 0x4,
    PAGE_ROOT = 0x8, // forgets the pages before it and has no way back
    PAGE_NOT_IN_HISTORY = 0x10,
    PAGE_OVERLAY = 0x20, // drawn over the pages before it
    PAGE_BACK_TARGET = 0x40,
    PAGE_BACK_TO_TARGET = 0x80,
    PAGE_MARK_OVERLAY = 0x100,
    PAGE_LEAVE_NO_HISTORY = 0x200
};

#define SELECTION_OVERLAY 0x8000 // while the entries update for an overlay that is about to open

// GuideUpdate and GuideDraw address these relative to gp.
GuidePage* g_CurrentPage;
GuidePage* g_RequestedPage;
GuidePage* g_PreviousPage;
GuideConfig* g_GuideConfig;
u16 g_PageFlags;    // the selected entry of the current page
s32 g_PageCounter;  // number of pages in the history
s32 g_PageTimer;    // the same before the last change
s32 g_FrameCounter; // set when a page chose its own transition
s32 g_PageChange;
GuideWipe* g_OpenWipe;
GuideWipe* g_CloseWipe;
GuidePageLink* g_PageLink;

// GuideSavePage copies these pages as g_PageState.
extern GuidePage* g_PageHistory[5];
extern GsOT g_OrderingTables[2];
extern s32 g_Buffer;

void GuideBeginFrame(void);
void GuideSwapBuffers(void);
void GuideSetOffsets(u16 x0, u16 y0, u16 x1, u16 y1);
void GuideLoadPage(GuidePage* page, s32 mode);

void GuideRunTransition(void);
void GuideSelectWipes(void);
void GuideRunWipes(void);

#endif
