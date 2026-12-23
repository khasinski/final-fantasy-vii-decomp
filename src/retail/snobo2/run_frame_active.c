//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ u8* sectionIds;
} Snow2Course;

extern s16 g_Snow2FrameMode;
extern SVECTOR g_Snow2CamRelPos;
extern VECTOR g_Snow2PlayerPos;
extern VECTOR g_Snow2CamPos;
extern Snow2Course* g_Snow2Course;
extern s16 g_Snow2CurSection;
extern u32 g_Snow2SavedSp;
extern s16 g_Snow2FinishFlag;

void Snow2UpdateInput(void);
void Snow2UpdateCamera(void);
#ifdef RETAIL_JP
void Snow2LoadSectionData(s32 trial, s32 mode, s32 idx);
#define SnowLoadSection(idx) Snow2LoadSectionData(g_Snow2FinishFlag, 1, idx)
#else
void Snow2LoadSectionData(s32 mode, s32 idx);
#define SnowLoadSection(idx) Snow2LoadSectionData(1, idx)
#endif
void Snow2UpdateCourse(void);
u32 SetSp(u32 sp);
void Snow2RenderScene(SVECTOR* relPos, void* scratch, s32 mode, s32 flag);
void Snow2DrawHud(void);
void Snow2UpdateProps(void);
void Snow2RecordGhostFrame(void);
void Snow2UpdateGhost(void);

void Snow2RunFrameActive(void) {
    Snow2UpdateInput();
    if (g_Snow2FrameMode != 0) {
        Snow2UpdateCamera();
    }

    g_Snow2CamRelPos.vx = (g_Snow2PlayerPos.vx >> 12) - g_Snow2CamPos.vx;
    g_Snow2CamRelPos.vy = (g_Snow2PlayerPos.vy >> 12) - g_Snow2CamPos.vy;
    g_Snow2CamRelPos.vz = (g_Snow2PlayerPos.vz >> 12) - g_Snow2CamPos.vz;

    SnowLoadSection(g_Snow2Course->sectionIds[g_Snow2CurSection] + 1);
    if (g_Snow2FrameMode != 0) {
        Snow2UpdateCourse();
    }

    g_Snow2SavedSp = SetSp(0x1F8003FC);
    Snow2RenderScene(&g_Snow2CamRelPos, (void*)0x1F800000, g_Snow2FrameMode, 1);
    SetSp(g_Snow2SavedSp);

    Snow2DrawHud();
    Snow2UpdateProps();
    if (g_Snow2FinishFlag != 0) {
        Snow2RecordGhostFrame();
        Snow2UpdateGhost();
    }
}
