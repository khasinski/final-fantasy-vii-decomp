#ifndef GUIDE_H
#define GUIDE_H

#include <common.h>
#include <libcd.h>

typedef struct GuideWindow GuideWindow;

typedef void (*GuideCallback)(void);

typedef struct {
    s32 eyeX, eyeY, eyeZ;
    s32 targetX, targetY, targetZ;
    s32 roll;
    void* parent;
} GuideView;

extern GuideView g_View;

typedef struct GuidePage GuidePage;
typedef struct GuideListEntry GuideListEntry;

typedef struct {
    u32 attribute;
    s16 x, y;
    u16 width, height;
    u16 tpage;
    u8 u, v;
    s16 clutX, clutY;
    u8 r, g, b;
    s16 centerX, centerY;
    s16 scaleX, scaleY;
    s32 rotate;
} GuideSprite;

// Narration with a caption. A page without a recording shows the caption alone.
typedef struct {
    char* file;
    s16 channel;
    s16 duration;
    u8* caption;
} GuideVoice;

typedef struct {
    s32 offset;
    s32 size;
} GuidePackedImage;

typedef struct {
    s16 index;
    s16 flags;
    GuidePackedImage* archive;
    u8* buffer;
    union {
        struct {
            s16 x, y;
        } at;
        s32 word;
    } pixels; // x = -1 keeps the place stored in the TIM
    s16 clutX, clutY;
} GuidePageImage;

// A change of page that takes over the frame loop, with four arguments for its start.
typedef struct {
    void (*start)(s32, s32, s32, s32);
    GuideCallback update;
    GuideCallback draw;
    s32 (*running)(void);
    GuideCallback before;
    GuideCallback after;
} GuideTransitionOps;

typedef struct {
    GuideTransitionOps* ops;
    s32 args[4];
} GuideTransition;

// One half of a wipe: it either covers the old page or uncovers the new one.
typedef struct {
    GuideCallback run;
    GuideCallback begin;
    GuideCallback end;
} GuideWipe;

typedef struct {
    GuideTransition transition;
    GuideWipe* close;
    GuideWipe* open;
} GuidePageLink;

struct GuidePage {
    GuideListEntry* entries;
    s16 count;
    GuidePageImage* images;
    s16 imageCount;
    GuidePage** links; // the page behind each selection
    s16 selectionCount;
    s32 flags;
    GuideCallback prepare;
    void (*enter)(GuidePage*, s32);
    void (*update)(GuidePage*);
    s32 (*accept)(GuidePage*, s32);
    s32 (*cancel)(GuidePage*, s32);
    void (*chord)(GuidePage*);
    void (*draw)(GuidePage*);
    void (*leave)(GuidePage*);
    GuidePageLink* forward; // by the selection of the page that is left
    GuidePageLink back;
    s16 width;
    s16 height;
    GuideVoice* voices; // the help button plays one of these, by selection
    u8 unknown64[4];
    GuideVoice* voice;
    u16 selection;
    s16 sync;
    s16 entered; // reached from the page below it, not by returning
};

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

char* strcpy(char* dst, const char* src);
char* strstr(char* text, char* pattern);
s16 SsUtKeyOn(s16 vab, s16 program, s16 tone, s16 note, s16 fine, s16 left, s16 right);
void GuideDraw(GuidePage* page, s32 active);
void GuideFrameLoop(s32 width, s32 height, s32 firstBuffer, GuideCallback update, GuideCallback draw,
                    s32 (*running)(void));
void GuideIndexFiles(char** names, CdlFILE* files, s32 count);
void GuideInitBuffers(void);
void GuideInitWipeBuffers(u8* buffer);
void GuideInitRenderer(s32 depthBits, s32 packetCapacity, u8* buffer, s32 debug);
void GuideInitGraphics(u16 width, u16 height, u16 mode, u16 dither, u16 rgb24);
void GuideInitPad(void);
void GuideInitServices(void);
int printf(char* format, ...);
void GuideInitWindow(GuideWindow* window);
void GuideNoOp(void);
void GuideRestorePage(void);
void GuideRuntimeInit(void);
void GuideSetAmbient(s32 r, s32 g, s32 b);
void GuideOpenDebugFont(void);
s32 GuideReadClock(void);
void GuideMeasureText(u8* text, s32* columns, s32* rows);
void GuidePutText(s32 left, s32 top, s32 color, s32 shade, u8* text);
void GuideSetFont(s32 tx, s32 ty, s32 x, s32 y, s32 w, s32 h, s32 background, s32 capacity);
void GuideSetProjection(s32 distance);
void GuideSetSource(s32 source, char* path);
s32 GuideIsResuming(void);
void GuideSetResumeFields(s32 count, s32** fields);
s32 GuideSetView(GuideView* view);
void GuideSetWindowCallback(GuideWindow* window);
void GuideUpdate(s32 active);
void GuideReadPendingBank(void);
void GuideInit(void);
void GuideRun(void);
GuidePage* GuidePreviousPage(void);
void GuideGoBack(void);
void GuideLoadPage(GuidePage* page, s32 mode);
void GuideFadePage(s32 level);
void GuideRequestPage(GuidePage* page);
void GuideSetPageLink(GuidePageLink* link);
void GuideStart(GuideConfig* config);
GuideConfig* GuideConfigure(GuideConfig* config, GuidePage* first, GuideCallback onFrame, GuideCallback onExit,
                            void* workspace, void* buffer, s32 capacity, GuideCallback onInit, char* signature);
// Pass -1 for x or clutX to keep the corresponding position stored in the TIM.
void GuideLoadTim(u_long* data, s32 x, s32 y, s32 clutX, s32 clutY);
void GuideLoadTimSync(u_long* tim, s32 x, s32 y, s32 clutX, s32 clutY);
void GuideInitAudio(void);
void GuideEnableReverb(s16 left, s16 right);
void GuideCloseFile(void);
void GuideFinishRead(void);

void GuideOpenArchive(const char* path);
void GuideReadWholeFile(char* path, void* dst);
void GuideBeginWholeFile(char* path, u8* dst);
void GuideFinishWholeFile(s32 mode);
void GuideSeekFile(s32 offset);
void GuideReadArchive(void* dst, s32 size);
void GuideReadArchiveSync(void* dst, s32 size);
s32 GuideWaitRead(s32 mode);
s32 GuideUnpack(u32 size, u8* src, u8* dst);
void GuideReadFile(s32 size, u8* dest);
void GuideStartRead(s32 size, void* dst);
void GuideReadSectors(s32 count, void* dst);
void GuideBeginPackedRead(u8* dest);
void GuideEndPackedRead(u8* dest);

#endif
