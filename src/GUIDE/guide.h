#ifndef GUIDE_H
#define GUIDE_H

#include <common.h>

typedef struct GuideWindow GuideWindow;

typedef void (*GuideCallback)(void);

typedef struct {
    s32 eyeX, eyeY, eyeZ;
    s32 targetX, targetY, targetZ;
    s32 roll;
    void* parent;
} GuideView;

extern GuideView g_View;

typedef struct {
    u8 unknown00[92];
    s16 width;
    s16 height;
    u8 pad60[4];
    void* objects;
    void* unknown68;
    u16 flags;
} GuidePage;

typedef struct {
    u8 bytes[20];
} GuidePageState;

typedef struct {
    GuidePageState state;
    s32 counter;
    s32 timer;
    GuidePage* page;
} GuideResumePage;

typedef struct {
    GuidePage* first;
    GuideCallback onFrame;
    GuideCallback onExit;
    void* workspace;
    void* buffer;
    s32 capacity;
    GuideCallback onInit;
    char* signature;
} GuideConfig;

typedef struct {
    u8 position[4];
    u32 size;
    char name[16];
} GuideFile;

char* strcpy(char* dst, const char* src);
char* strstr(char* text, char* pattern);
s16 SsUtKeyOn(s16 vab, s16 program, s16 tone, s16 note, s16 fine, s16 left, s16 right);
void GuideDraw(GuidePage* page, s32 active);
void GuideFindFile(GuideFile* file, char* name);
void GuideFrameLoop(s32 width, s32 height, s32 firstBuffer, GuideCallback update, GuideCallback draw,
                    s32 (*running)(void));
void GuideIndexFiles(char** names, GuideFile* files, s32 count);
void GuideInitBuffers(void);
void GuideInitCd(void);
void GuideInitWipeBuffers(u8* buffer);
void GuideInitRenderer(s32 depthBits, s32 packetCapacity, u8* buffer, s32 debug);
void GuideInitGraphics(s32 width, s32 height, s32 mode, s32 interlace, s32 flags);
void GuideInitPad(void);
void GuideInitServices(void);
void GuideInitSystem(void);
void GuideInitWindow(GuideWindow* window);
void GuideNoOp(void);
void GuideRestorePage(void);
void GuideRuntimeInit(void);
void GuideSetAmbient(s32 r, s32 g, s32 b);
void GuideOpenDebugFont(void);
void GuideSetFont(s32 tx, s32 ty, s32 x, s32 y, s32 w, s32 h, s32 background, s32 capacity);
void GuideSetProjection(s32 distance);
void GuideSetSource(s16 source, char* path);
void GuideSetTextTable(s32 index, void* table);
void GuideSetView(GuideView* view);
void GuideSetWindowCallback(GuideWindow* window);
void GuideUpdate(s32 active);
void GuideUpdateInput(void);
void GuideInit(void);
void GuideRun(void);
void GuideRequestPage(GuidePage* page);
void GuideStart(GuideConfig* config);
GuideConfig* GuideConfigure(GuideConfig* config, GuidePage* first, GuideCallback onFrame, GuideCallback onExit,
                            void* workspace, void* buffer, s32 capacity, GuideCallback onInit, char* signature);
void GuideInitAudio(void);
void GuideCloseFile(void);
void GuideFinishRead(void);

#endif
