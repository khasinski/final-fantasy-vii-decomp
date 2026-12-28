//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "guide.h"

GuidePage* g_CurrentPage;
GuideConfig* g_GuideConfig;
s16 g_PageFlags;
s32 g_Resuming;
s32 g_PageCounter;
s32 g_PageTimer;
s32 g_FrameCounter;
u8* g_ResumeBlock;
s32* g_ResumeValues;
GuideResumePage* g_ResumePage;
s32 g_ExternalBlock;
u8 g_SavedFirstByte;
s32 g_ResumeCount;
s32** g_ResumeFields;
GuidePageState g_PageState;

GuidePage* g_RequestedPage;
s32 g_PageChange;
GuidePage* g_PreviousPage;
s32 g_TriggerMask;
s32 g_ButtonChord;
extern u8 g_View[];

void GuideSavePage(void) {
    s32 i;
    s32* values = g_ResumeValues;

    for (i = 0; i < g_ResumeCount; i++) {
        *values++ = *g_ResumeFields[i];
    }
    g_ResumeBlock[0] = 0;
    if (g_ExternalBlock) {
        strcpy((char*)g_ResumeBlock, g_GuideConfig->signature);
    }
    g_ResumePage->state = g_PageState;
    g_ResumePage->counter = g_PageCounter;
    g_ResumePage->timer = g_PageTimer;
    g_ResumePage->page = g_CurrentPage;
}

void GuideRestorePage(void) {
    s32 i;
    s32* values = g_ResumeValues;

    for (i = 0; i < g_ResumeCount; i++) {
        *g_ResumeFields[i] = *values++;
    }
    g_PageState = g_ResumePage->state;
    g_PageCounter = g_ResumePage->counter;
    g_PageTimer = g_ResumePage->timer;
    GuideRequestPage(g_ResumePage->page);
}

s32 GuideCanResume(void) {
    if (strstr((char*)g_ResumeBlock, g_GuideConfig->signature) == (char*)g_ResumeBlock) {
        g_ResumeBlock[0] = g_SavedFirstByte;
        return 1;
    }
    return 0;
}

void GuideStart(GuideConfig* config) {
    g_CurrentPage = NULL;
    g_GuideConfig = config;
    g_PageFlags = 0;
    if (GuideCanResume()) {
        GuideRestorePage();
        g_Resuming = 1;
    } else {
        GuideRequestPage(g_GuideConfig->first);
        g_PageCounter = 0;
        g_PageTimer = 0;
        g_Resuming = 0;
    }
    g_FrameCounter = 0;
    if (config->onInit) {
        config->onInit();
    }
}

void GuideStartWithBlock(GuideConfig* config, u8* block) {
    g_ResumeBlock = block;
    g_ResumeValues = (s32*)(block + 16);
    g_ResumePage = (GuideResumePage*)(block + 128);
    g_ExternalBlock = 1;
    GuideStart(config);
}

GuideConfig* GuideConfigure(GuideConfig* config, GuidePage* first, GuideCallback onFrame, GuideCallback onExit,
                            void* workspace, void* buffer, s32 capacity, GuideCallback onInit, char* signature) {
    config->first = first;
    config->onFrame = onFrame;
    config->onExit = onExit;
    config->workspace = workspace;
    config->buffer = buffer;
    config->capacity = capacity;
    config->onInit = onInit;
    config->signature = signature;
    return config;
}

void GuideUpdateFrame(void) { GuideUpdate(1); }

void GuideDrawFrame(void) {
    GuideSetView(g_View);
    GuideDraw(g_CurrentPage, 1);
}

void GuideRun(void) {
    GuideFrameLoop(g_RequestedPage->width, g_RequestedPage->height, 0, GuideUpdateFrame, GuideDrawFrame, 0);
}

GuidePage* GuideRequestedPage(void) { return g_RequestedPage; }

GuidePage* GuideCurrentPage(void) { return g_CurrentPage; }

GuidePage* GuidePreviousPage(void) { return g_PreviousPage; }

void GuideRequestPage(GuidePage* page) {
    g_RequestedPage = page;
    g_PageChange = 1;
}

void GuideSetTriggerMask(s32 mask) { g_TriggerMask = mask; }

void GuideSetButtonChord(s32 buttons) { g_ButtonChord = buttons; }
