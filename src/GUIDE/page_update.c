//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "page.h"

enum { BACK_ONE = 1, BACK_TO_TARGET = 2 };

#define ACCEPT_BUTTONS 0x8A0
#define SETTLE_FRAMES 3 // a new page ignores the buttons that opened it

s32 g_BackRequest;
s32 g_SettleFrames;
s32 g_ButtonChord;
s32 g_TriggerMask;
static RECT g_PageRect;

extern u16 g_Input1;
extern s32 g_FrameDebug;
extern s16 g_Sync;

void GuideApplyBuffers(void);
void GuideStopVoice(void);
void GuidePlayVoice(GuideVoice* voice, s32 automatic);
void GuideResetVoice(void);
void GuidePrepareVoice(GuideVoice* voice);
void GuideUpdateVoice(GuidePage* page);

void GuideUpdate(s32 active) {
    s32 i;
    s32 keepBelow = 0;
    s32 back = 0;
    s32 selection;
    s32 overlay;
    s32 hadPage;
    s32 loaded;

    if (!active) {
        g_Input1 = 0;
    }
    if (g_CurrentPage) {
        if (g_SettleFrames < SETTLE_FRAMES) {
            g_SettleFrames++;
            if (g_SettleFrames < SETTLE_FRAMES) {
                g_Input1 = 0;
            }
        }
        selection = g_PageFlags;
        if (active) {
            g_PageTimer = g_PageCounter;
        }
        if (g_GuideConfig->onFrame) {
            g_GuideConfig->onFrame();
        }
        if (!active) {
            g_Input1 = 0;
        }
        if (g_CurrentPage->update) {
            g_CurrentPage->update(g_CurrentPage);
        }
        if (g_Input1 == g_ButtonChord && g_CurrentPage->chord) {
            g_CurrentPage->chord(g_CurrentPage);
            if (!(g_CurrentPage->flags & PAGE_KEEP_INPUT)) {
                g_Input1 = 0;
            }
        }
        GuideUpdateVoice(g_CurrentPage);
        if (g_Input1 & ACCEPT_BUTTONS) {
            if (g_CurrentPage->accept) {
                if (g_CurrentPage->accept(g_RequestedPage, g_PageFlags)) {
                    GuideLoadPage(g_CurrentPage, 1);
                }
                if (!(g_CurrentPage->flags & PAGE_KEEP_INPUT)) {
                    g_Input1 = 0;
                }
            }
            if (g_CurrentPage->links && g_CurrentPage->links[g_PageFlags]) {
                GuideStopVoice();
                GuideRequestPage(g_CurrentPage->links[g_PageFlags]);
                if (!(g_CurrentPage->flags & PAGE_KEEP_INPUT)) {
                    g_Input1 = 0;
                }
            }
        }
        if ((g_Input1 & g_TriggerMask) || g_BackRequest) {
            back = BACK_ONE;
            if (g_CurrentPage->cancel) {
                back = g_CurrentPage->cancel(g_CurrentPage, g_PageFlags);
            }
            if (!(g_CurrentPage->flags & PAGE_ROOT) && back) {
                back = BACK_TO_TARGET;
                if ((g_CurrentPage->flags & PAGE_BACK_TO_TARGET) || g_BackRequest == BACK_TO_TARGET) {
                    g_PageCounter--;
                    while (!(g_PageHistory[g_PageCounter]->flags & PAGE_BACK_TARGET)) {
                        g_PageCounter--;
                    }
                    GuideRequestPage(g_PageHistory[g_PageCounter]);
                    keepBelow = (g_CurrentPage->flags & PAGE_OVERLAY) &&
                                !(g_PageHistory[g_PageCounter + 1]->flags & PAGE_OVERLAY);
                } else {
                    GuideRequestPage(g_PageHistory[--g_PageCounter]);
                }
                if ((g_RequestedPage->flags & PAGE_OVERLAY) && !(g_CurrentPage->flags & PAGE_OVERLAY)) {
                    while (g_PageHistory[g_PageCounter]->flags & PAGE_OVERLAY) {
                        g_PageCounter--;
                    }
                    GuideRequestPage(g_PageHistory[g_PageCounter]);
                }
                if (!(g_CurrentPage->flags & PAGE_KEEP_INPUT)) {
                    g_Input1 = 0;
                }
            }
            g_BackRequest = 0;
        }
        if (g_PageChange && active && (g_RequestedPage->flags & PAGE_OVERLAY) &&
            (g_CurrentPage->flags & PAGE_MARK_OVERLAY)) {
            g_PageFlags |= SELECTION_OVERLAY;
        }
        for (i = 0; i < g_CurrentPage->count; i++) {
            if (g_CurrentPage->entries[i].update) {
                g_CurrentPage->entries[i].update(&g_CurrentPage->entries[i], g_CurrentPage->entries[i].item);
            } else {
                g_CurrentPage->entries[i].item->advance(g_CurrentPage->entries[i].item, ANIM_LOOP);
            }
        }
        g_PageFlags &= ~SELECTION_OVERLAY;
        if (g_PageChange && active) {
            if (g_CurrentPage->leave) {
                g_CurrentPage->leave(g_CurrentPage);
            }
            if (back != BACK_TO_TARGET) {
                if (g_RequestedPage->flags & PAGE_ROOT) {
                    g_PageCounter = 0;
                }
                if (!(g_RequestedPage->flags & PAGE_NOT_IN_HISTORY) &&
                    !(g_CurrentPage->flags & PAGE_LEAVE_NO_HISTORY)) {
                    g_PageHistory[g_PageCounter++] = g_CurrentPage;
                }
            }
        }
        if (!g_PageChange && g_PageFlags != selection && g_GuideConfig->onExit) {
            g_GuideConfig->onExit();
        }
        if (g_FrameDebug) {
            FntPrint("scr_st_count = %d\n", g_PageCounter);
            FntPrint("SjsSel = %d\n", g_PageFlags);
        }
    }
    if (g_PageChange && active) {
        GuideStopVoice();
        hadPage = g_CurrentPage != NULL;
        if (g_CurrentPage) {
            g_CurrentPage->selection = g_PageFlags;
        }
        overlay = g_RequestedPage->flags & PAGE_OVERLAY;
        loaded = 0;
        if (back == BACK_TO_TARGET && (g_CurrentPage->flags & PAGE_OVERLAY)) {
            loaded = !keepBelow;
        }
        if (!overlay && !loaded) {
            if (!g_Buffer && hadPage) {
                GuideDraw(g_CurrentPage, 1);
                DrawSync(0);
                VSync(0);
                GuideSwapBuffers();
                GsSortClear(0, 0, 0, &g_OrderingTables[g_Buffer]);
                DrawOTag((OT_TYPE*)g_OrderingTables[g_Buffer].tag);
                GuideApplyBuffers();
                g_Buffer ^= 1;
                GuideBeginFrame();
            }
            g_PageRect.x = 0;
            g_PageRect.y = g_Buffer * 240;
            g_PageRect.w = g_RequestedPage->width;
            g_PageRect.h = 240;
            MoveImage(&g_PageRect, 0, (1 - g_Buffer) * 240);
            DrawSync(0);
        }
        g_PageFlags = g_RequestedPage->selection;
        g_PreviousPage = g_CurrentPage;
        g_CurrentPage = g_RequestedPage;
        g_PageChange = 0;
        GuideResetVoice();
        if (hadPage && g_RequestedPage->voice && g_PageTimer < g_PageCounter) {
            GuidePrepareVoice(g_RequestedPage->voice);
        }
        if (g_PreviousPage && !overlay && !loaded) {
            if (g_RequestedPage->width != 640) {
                GuideLoadPage(g_RequestedPage, -1);
                GuideRunTransition();
            } else {
                GuideSelectWipes();
                if (g_CloseWipe) {
                    GuideRunWipes();
                }
            }
            GuideLoadPage(g_RequestedPage, 0);
        } else if (!loaded) {
            GuideLoadPage(g_RequestedPage, 0);
        }
        g_Sync = g_RequestedPage->sync;
        if (g_RequestedPage->voice && g_PageTimer < g_PageCounter) {
            GuidePlayVoice(g_RequestedPage->voice, 1);
        }
        g_RequestedPage->entered = g_PageTimer < g_PageCounter;
        g_SettleFrames = 0;
        GuideUpdate(0);
    }
}
