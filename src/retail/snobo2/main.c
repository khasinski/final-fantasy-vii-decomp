//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include <game.h>
#include <akao.h>
#include "../snobo/region.h"
#include "../snobo/camera.h"
#include "../snobo/run_time.h"
#include "../snobo/tmd.h"
#include "finish.h"
#include "ghost.h"
#include "records.h"

#define SNOW_SCRATCH ((void*)0x1F800000)
#define SNOW_BGM_BASE 0x801F8000

#define SNOW_PAD_START 0x800
#define SNOW_PAD_UP 0x1000
#define SNOW_PAD_DOWN 0x4000
#ifdef RETAIL_JP
#define SNOW_PAD_CHOOSE 0x860
#else
#define SNOW_PAD_CHOOSE 0x820
#endif
#define SNOW_SEGMENT_GOAL 0x80
#define SNOW_STATE_START 0x10
#define SNOW_STATE_GOAL 0x1C
#define SNOW_INTRO_FRAMES 256

// The best time on the first course that shows the third ghost, with a decimal digit in every four bits.
#if defined(SNOW_PAL)
#define SNOW_THIRD_GHOST_TIME 0x0104FFFF
#elif defined(RETAIL_JP_INT)
#define SNOW_THIRD_GHOST_TIME 0x0052FFFF
#else
#define SNOW_THIRD_GHOST_TIME 0x0053FFFF
#endif

// The characters who can ride, by their numbers in the save map.
#define SNOW_SAVED_TIFA 2
#define SNOW_SAVED_CID 8

enum {
    SNOW_RIDER_CLOUD,
    SNOW_RIDER_TIFA,
    SNOW_RIDER_CID
};

// What the pause shows.
enum {
    SNOW_PAUSE_RUN,
    SNOW_PAUSE_TRIAL, // has the options above the other choices
    SNOW_PAUSE_GHOST,
    SNOW_PAUSE_SURFACE, // not in the first release
    SNOW_PAUSE_OPTIONS
};

extern RECT g_SnowScreens; // both frame buffers
extern u32 g_SnowSavedSp;
extern u16 g_SnowFrameCounter;
extern s32 g_SnowFrameIdx;
extern s16 g_SnowRiderKind;
extern SVECTOR g_SnowTitleView;
extern SVECTOR g_SnowRunView;
extern s16 g_SnowCloudTimer; // frames up to the next cloud of snow
extern u8 g_SnowBranchSet;
extern s32 g_SnowBgmOffset;
extern s16 g_SnowPauseMenu;
extern s16 g_SnowPauseChoice;
extern s16 g_SnowFlatCourse; // a trial shows the course without shading
extern s16 g_SnowGhostStyle;
extern u32 g_SnowBestTimes[];

void SnowLoadSounds(void);
void SnowLoadTextures(void);
void SnowLoadModels(void);
void SnowLoadRecords(void);
void SnowStoreRecords(void);
void SnowInitSound(void);
void SnowStartAmbience(void);
void SnowReadPad(void);
void SnowSwapDrawBuffers(void);
void SnowSwapBuffers(void);
void SnowStartRun(s32 courseId, s32 segment, s32 state);
void SnowPullTrigger(s32 trigger);
u32 SetSp(u32 sp);
void* SnowDrawTmdQueue(SnowTmdHeader* tmdData, u_long* ot, void* primBuf);
void SnowDrawColorFade(u32 color, u_long* ot);
void SnowDrawFade(s32 level, u_long* ot);
void SnowSavePosition(void);
void SnowMoveRider(void);
void SnowFollowTrack(VECTOR* position, VECTOR* previous);
void SnowLoadSegmentOrigin(void);
void SnowCalcCameraFixed(SnowCamWork* work);
void SnowUpdateCameraAngles(void);
#ifdef RETAIL_JP
#define SNOW_DRAW_COURSE(behind, count) SnowDrawCourse(g_SnowTimeTrial, behind, count)
void SnowDrawCourse(s32 flat, s32 behind, s32 count);
#else
#define SNOW_DRAW_COURSE SnowDrawCourse
void SnowDrawCourse(s32 behind, s32 count);
#endif
void SnowDrawRider(SVECTOR* position, void* work, s32 update, s32 shadow);
void SnowSpawnSpray(SnowRider* rider);
void SnowDrawWake(SnowRider* rider, MATRIX* camera, void* work, s32 moving);
void SnowDrawHud(void);
void SnowUpdateClock(void);
void SnowUpdateWindPitch(void);
void SnowRecordGhostFrame(void);
void SnowUpdateGhost(void);
#ifdef RETAIL_JP
void SnowDrawRunMenu(s16 choice);
void SnowDrawTrialMenu(s16 choice);
void SnowDrawGhostMenu(s16 choice);
#else
void SnowDrawMenu(s32 id, s32 choice);
#endif
void SnowDrawBannerB(s32 frame);
void SnowCalcScore(void);
void SnowFinishRunTime(void);
void SnowRunFrameActive(void);
void SnowUpdateFinishWait(void);
void SnowUpdateEndTransition(void);
void SnowUpdateLeave(void);

void SnowStateInit(void);
void SnowStateFadeIn(void);
void SnowStateTitle(void);
void SnowStateRun(void);
void SnowUpdatePause(void);
void SnowStateGoal(void);

// Entry of the module: the snowboard game of the Gold Saucer.
void MINI_Snobo2(void) {
    SnowLoadSounds();
    SnowLoadTextures();
    SnowLoadModels();
    SnowLoadRecords();
    g_SnowFrameIdx = 0;
    SetGeomOffset(0, 0);
    SetGeomScreen(0xA0);
    ClearImage(&g_SnowScreens, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
    g_SnowRunning = 1;
#ifndef RETAIL_JP
    g_SnowFlatCourse = 1;
#endif
    g_SnowMainState = SnowStateInit;
#ifndef RETAIL_JP
    switch (g_SnowSavedRecords.rider) {
    case SNOW_SAVED_TIFA:
        g_SnowRiderKind = SNOW_RIDER_TIFA;
        break;
    case SNOW_SAVED_CID:
        g_SnowRiderKind = SNOW_RIDER_CID;
        break;
    default:
        g_SnowRiderKind = SNOW_RIDER_CLOUD;
        break;
    }
#endif
    while (g_SnowRunning) {
        SnowReadPad();
        SnowSwapDrawBuffers();
        g_SnowMainState();
        g_SnowSavedSp = SetSp(0x1F8003FC);
        g_SnowPrim = SnowDrawTmdQueue((SnowTmdHeader*)SNOW_MODEL_BUFFER, g_SnowOt, g_SnowPrim);
        SetSp(g_SnowSavedSp);
        SnowSwapBuffers();
        SystemCdromReadChain();
        g_SnowFrameCounter++;
    }
    SnowStoreRecords();
    SnowInitSound();
}

void SnowStateInit(void) {
    SnowInitSound();
    SnowStartAmbience();
    SnowStartRun(0, 0, SNOW_STATE_START);
    SnowDrawColorFade(0, g_SnowOt);
    g_SnowMainState = SnowStateFadeIn;
}

void SnowStateFadeIn(void) {
    u8 level = g_SnowFinish.timer;

    SnowDrawColorFade((level << 16) | (level << 8) | level, g_SnowOt);
    g_SnowFinish.timer += 4;
    if (g_SnowFinish.timer >= 256) {
        g_SnowFinish.timer = 0;
        g_SnowMainState = SnowStateTitle;
    }
}

// Moves the camera around the waiting rider until the run starts.
void SnowStateTitle(void) {
    s32 time;

    if (g_SnowPressedButtons & SNOW_PAD_START) {
        SnowPullTrigger(0);
        g_SnowFinish.timer = SNOW_INTRO_FRAMES - 1;
    }
    time = ++g_SnowFinish.timer;
    if (time < 128) {
        SnowDrawFade(0x100 - time * 2, g_SnowOt);
    }
    if (time < SNOW_INTRO_FRAMES) {
        g_SnowCamPreset.rot.vx = ((time * 0x60) >> 8) - 0x20;
        g_SnowCamPreset.rot.vy = 0x1000 - ((time * 0x800) >> 8);
        g_SnowCamPreset.rot.vz = 0;
        g_SnowCamPreset.offset.vx = 0;
        g_SnowCamPreset.offset.vy = ((time * 0x40) >> 8) + 0x40;
        g_SnowCamPreset.offset.vz = ((time * 0xE0) >> 8) + 0x60;
    } else {
        g_SnowCamPreset = g_SnowDefaultCamPreset;
    }
    SnowFollowTrack(&g_SnowRider.position, &g_SnowRider.position);
    SnowLoadSegmentOrigin();
    SnowCalcCameraFixed(SNOW_SCRATCH);
    SNOW_DRAW_COURSE(1, 2);
    g_SnowTitleView.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    g_SnowTitleView.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    g_SnowTitleView.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SnowDrawRider(&g_SnowTitleView, SNOW_SCRATCH, 1, 1);
    SnowDrawHud();
    SnowUpdateClock();
    if (g_SnowRider.state.bytes[0] != SNOW_STATE_START && g_SnowFinish.timer > SNOW_INTRO_FRAMES) {
        g_SnowMainState = SnowStateRun;
        g_SnowFinish.timer = 0;
    }
}

void SnowStateRun(void) {
    s32 course;

    SnowSavePosition();
    SnowUpdatePause();
    g_SnowRunActive = !g_SnowPaused;
    if (g_SnowRunActive) {
        SnowMoveRider();
    }
    g_SnowRunView.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    g_SnowRunView.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    g_SnowRunView.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SNOW_DRAW_COURSE(1, g_SnowCourse->sections[g_SnowSegment] + 1);
    if (g_SnowRunActive) {
        SnowUpdateCameraAngles();
    }
    g_SnowSavedSp = SetSp(0x1F8003FC);
    SnowDrawRider(&g_SnowRunView, SNOW_SCRATCH, g_SnowRunActive, 1);
    SetSp(g_SnowSavedSp);
    if (g_SnowRunActive) {
        if (g_SnowCloudTimer-- < 0 && g_SnowRider.airborneTicks < 4) {
            SnowSpawnSpray(&g_SnowRider);
            g_SnowCloudTimer = 8;
        }
#ifndef RETAIL_JP
        if (!(g_SnowTimeTrial & g_SnowFlatCourse))
#endif
        {
            SnowDrawWake(&g_SnowRider, &g_SnowCamMat, SNOW_SCRATCH, g_SnowRunActive);
        }
    }
    if (g_SnowTimeTrial) {
        SnowUpdateWindPitch();
        SnowRecordGhostFrame();
        SnowUpdateGhost();
    }
    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_GOAL) {
        g_SnowBranchSet = 0;
        g_SnowFinish.timer = 0;
        g_SnowFinish.newRecord = g_SnowTimeTrial && g_SnowBestTimes[course = g_SnowCourseIdx - 1] &&
                                 g_SnowRunTime.value < g_SnowBestTimes[course];
        SnowFinishRunTime();
        g_SnowFinish.bannerFrame = 16;
        g_SnowGhostEnabled = 1;
        g_SnowMainState = SnowStateGoal;
        g_AkaoCmd.opcode = AKAO_SET_TEMPO_AND_PITCH;
        g_AkaoCmd.params[0] = 0;
        AkaoExec();
        g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
        g_AkaoCmd.params[0] = g_SnowBgmOffset + SNOW_BGM_BASE;
        AkaoExec();
    }
    SnowDrawHud();
    SnowUpdateClock();
}

#ifdef RETAIL_JP
// Keeps the choice between the first and the last line of a menu.
#define SNOW_LIMIT_CHOICE(count)                                                                                       \
    if (g_SnowPauseChoice < 0) {                                                                                       \
        g_SnowPauseChoice = 0;                                                                                         \
    } else if (g_SnowPauseChoice >= (count)) {                                                                         \
        g_SnowPauseChoice = (count) - 1;                                                                               \
    }

// The menus of the pause. A trial against a ghost has a menu for the ghost.
void SnowUpdatePause(void) {
    if (!g_SnowPaused) {
        if (!(g_SnowPressedButtons & SNOW_PAD_START)) {
            return;
        }
        g_SnowPaused = 1;
        g_SnowPauseChoice = g_SnowPauseMenu =
            g_SnowTimeTrial && g_SnowCourseIdx && g_SnowGhosts[g_SnowCourseIdx].valid;
        g_AkaoCmd.opcode = AKAO_APPLY_ALL_PENDING_UPDATES;
        AkaoExec();
        return;
    }
    if (g_SnowPressedButtons & SNOW_PAD_UP) {
        g_SnowPauseChoice--;
    }
    if (g_SnowPressedButtons & SNOW_PAD_DOWN) {
        g_SnowPauseChoice++;
    }
    switch (g_SnowPauseMenu) {
    case SNOW_PAUSE_RUN:
        SNOW_LIMIT_CHOICE(3);
        SnowDrawRunMenu(g_SnowPauseChoice);
        break;
    case SNOW_PAUSE_TRIAL:
        SNOW_LIMIT_CHOICE(4);
        SnowDrawTrialMenu(g_SnowPauseChoice);
        break;
    case SNOW_PAUSE_GHOST:
        SNOW_LIMIT_CHOICE(3);
        SnowDrawGhostMenu(g_SnowPauseChoice);
        break;
    }
    if (g_SnowPressedButtons & SNOW_PAD_CHOOSE) {
        switch (g_SnowPauseMenu) {
        case SNOW_PAUSE_TRIAL:
            if (g_SnowPauseChoice == 0) {
                g_SnowPauseMenu = SNOW_PAUSE_GHOST;
                g_SnowPauseChoice = g_SnowGhostStyle;
                break;
            }
            g_SnowPauseChoice--;
            // fall through
        case SNOW_PAUSE_RUN:
            switch (g_SnowPauseChoice) {
            case 1:
                g_SnowMainState = SnowUpdateEndTransition;
                g_SnowPaused = 0;
                break;
            case 2:
                g_SnowMainState = SnowUpdateLeave;
                g_SnowPaused = 0;
                break;
            case 0:
                g_SnowPaused = 0;
                break;
            }
            break;
        case SNOW_PAUSE_GHOST:
            g_SnowGhostStyle = g_SnowPauseChoice;
            g_SnowPaused = 0;
            break;
        }
    }
    if (!g_SnowPaused) {
        g_AkaoCmd.opcode = AKAO_FLUSH_ALL_PENDING_UPDATES;
        AkaoExec();
    }
}
#else
// The menus of the pause. A trial has options for its ghost and the look of the course.
void SnowUpdatePause(void) {
    s16 menu;
    s16 last;

    if (!g_SnowPaused) {
        if (!(g_SnowPressedButtons & SNOW_PAD_START)) {
            return;
        }
        g_SnowPaused = 1;
        if (g_SnowTimeTrial) {
            g_SnowPauseMenu = SNOW_PAUSE_TRIAL;
            g_SnowPauseChoice = 1;
        } else {
            g_SnowPauseMenu = SNOW_PAUSE_RUN;
            g_SnowPauseChoice = 0;
        }
        g_AkaoCmd.opcode = AKAO_APPLY_ALL_PENDING_UPDATES;
        AkaoExec();
        return;
    }
    if (g_SnowPressedButtons & SNOW_PAD_UP) {
        g_SnowPauseChoice--;
    }
    if (g_SnowPressedButtons & SNOW_PAD_DOWN) {
        g_SnowPauseChoice++;
    }
    switch (g_SnowPauseMenu) {
    case SNOW_PAUSE_RUN:
        menu = 1;
        last = 2;
        break;
    case SNOW_PAUSE_TRIAL:
        menu = 2;
        last = 3;
        break;
    case SNOW_PAUSE_GHOST:
        if (g_SnowBestTimes[0] > SNOW_THIRD_GHOST_TIME) {
            menu = 3;
            last = 2;
        } else {
            menu = 4;
            last = 3;
        }
        break;
    case SNOW_PAUSE_SURFACE:
        menu = 5;
        last = 1;
        break;
    case SNOW_PAUSE_OPTIONS:
        menu = 6;
        last = 1;
        break;
    }
    if (g_SnowPauseChoice < 0) {
        g_SnowPauseChoice = 0;
    }
    if (g_SnowPauseChoice > last) {
        g_SnowPauseChoice = last;
    }
    SnowDrawMenu(menu, g_SnowPauseChoice);
    switch (g_SnowPauseMenu) {
    case SNOW_PAUSE_RUN:
    case SNOW_PAUSE_TRIAL:
        if (g_SnowPressedButtons & SNOW_PAD_CHOOSE) {
            if (g_SnowPauseMenu != SNOW_PAUSE_RUN) {
                g_SnowPauseChoice--;
            }
            switch (g_SnowPauseChoice) {
            case -1:
                g_SnowPauseMenu = SNOW_PAUSE_OPTIONS;
                g_SnowPauseChoice = 0;
                break;
            case 0:
                g_SnowPaused = 0;
                break;
            case 1:
                g_SnowMainState = SnowUpdateEndTransition;
                g_SnowPaused = 0;
                break;
            case 2:
                g_SnowMainState = SnowUpdateLeave;
                g_SnowPaused = 0;
                break;
            }
        }
        break;
    case SNOW_PAUSE_GHOST:
        g_SnowGhostStyle = g_SnowPauseChoice;
        if (g_SnowPressedButtons & SNOW_PAD_CHOOSE) {
            g_SnowPaused = 0;
        }
        break;
    case SNOW_PAUSE_SURFACE:
        g_SnowFlatCourse = g_SnowPauseChoice;
        if (g_SnowPressedButtons & SNOW_PAD_CHOOSE) {
            g_SnowPaused = 0;
        }
        break;
    case SNOW_PAUSE_OPTIONS:
        if (g_SnowPressedButtons & SNOW_PAD_CHOOSE) {
            if (g_SnowPauseChoice) {
                g_SnowPauseMenu = SNOW_PAUSE_SURFACE;
                g_SnowPauseChoice = g_SnowFlatCourse;
            } else {
                g_SnowPauseMenu = SNOW_PAUSE_GHOST;
                g_SnowPauseChoice = g_SnowGhostStyle;
            }
        }
        break;
    }
    if (!g_SnowPaused) {
        g_AkaoCmd.opcode = AKAO_FLUSH_ALL_PENDING_UPDATES;
        AkaoExec();
    }
}
#endif

// The rider has passed the goal and comes to rest.
void SnowStateGoal(void) {
    switch (g_SnowRider.state.bytes[0]) {
    case 1:
    case 2:
    case 17:
    case 18:
    case 22:
        g_SnowRider.state.value = SNOW_STATE_GOAL;
        break;
    case 19:
    case 20:
    case 21:
    case 25:
        g_SnowRider.state.value = 0;
        break;
    }
    if (g_SnowFinish.newRecord) {
        SnowDrawBannerB(g_SnowFinish.bannerFrame++);
    }
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowRunFrameActive();
    g_SnowFinish.timer++;
    if (g_SnowRider.state.bytes[0] == 0) {
        g_SnowCamRig.rot.pad = 0;
        SnowCalcScore();
        g_SnowMainState = SnowUpdateFinishWait;
    }
}
