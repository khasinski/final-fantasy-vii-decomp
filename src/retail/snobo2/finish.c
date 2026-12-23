//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include <game.h>
#include <akao.h>
#include "../snobo/region.h"
#include "../snobo/run_time.h"
#include "../snobo/snow.h"
#include <libgpu.h>

// Four seconds.
#ifdef SNOW_PAL
#define SNOW_FINISH_FRAMES 200
#else
#define SNOW_FINISH_FRAMES 240
#endif

#define SNOW_PAD_UP 0x1000
#define SNOW_PAD_DOWN 0x4000
#define SNOW_PAD_CONFIRM 0x860
#define SNOW_PANEL_WORK ((void*)0x1F800000)
#define SNOW_SFX_FINISH 0x1B9

// How the rider takes the result, from the best to the worst.
enum {
    SNOW_STATE_REST = 0,
    SNOW_STATE_CHEER = 0x1B,
    SNOW_STATE_SAD = 0x1D,
    SNOW_STATE_GLAD,
    SNOW_STATE_ANGRY
};

typedef struct {
    /* 0x00 */ s32 timer;
    /* 0x04 */ s32 newRecord;
    /* 0x08 */ s32 choice;
    /* 0x0C */ s32 bannerFrame;
    /* 0x10 */ s32 newRank;
    /* 0x14 */ s32 rank;
    /* 0x18 */ u32 held;
    /* 0x1C */ u32 pressed;
} SnowFinish;

typedef struct {
    u32 best;
    u32 others[3];
} SnowRecord;

typedef struct {
    u32 held;
    u32 pressed;
} SnowPads;

#ifdef RETAIL_JP
typedef struct {
    /* 0x00 */ s16 valid;
    /* 0x02 */ s16 frame;
    /* 0x04 */ s16 pad04[4];
} SnowGhost;

#define SNOW_GHOST_FRAMES 0x2220
#define SNOW_KEEPS_GHOST() (!g_SnowRaceGhost || !g_SnowGhosts[g_SnowCourseIdx].valid)
#else
#define SNOW_GHOST_FRAMES 0x1BB0
#define SNOW_KEEPS_GHOST() (g_SnowRunTime.value < g_SnowRecords[g_SnowCourseIdx].best)
#define SnowDrawFinishMenu(choice) SnowDrawMenu(0, choice)
#endif

void SnowStateTitle(void);
void SnowStartRun(s32 courseId, s32 segment, s32 state);
void SnowStartAmbience(void);
void SnowInitSound(void);
extern SnowFinish g_SnowFinish;
extern s16 g_SnowCourseIdx;
extern s16 g_SnowTimeTrial; // a trial against the time
extern u8 g_SnowGhostEnabled;
extern s16 g_SnowGhostCount;
extern SnowRecord g_SnowRecords[];
extern u8 g_SnowRunning; // cleared to leave the minigame
#ifdef RETAIL_JP
extern s32 g_SnowRaceGhost;
extern SnowGhost g_SnowGhosts[];
#endif
extern void (*g_SnowMainState)(void);

void SnowDrawBannerB(s32 frame);
void SnowDrawScore(void* panel, s32 frame, u_long* ot);
void SnowDrawRecords(s32 course, s32 newRank, s32 frame);
#ifdef RETAIL_JP
void SnowDrawFinishMenu(s16 choice);
#else
void SnowDrawMenu(s32 id, s32 choice);
#endif
void SnowDrawCoursePicture(s32 rank);
void SnowDrawFadeToBlack(s32 level, u_long* ot); // to black
void SnowDrawFade(s32 level, u_long* ot); // to white
void SnowDrawColorFade(u32 color, u_long* ot);
void SnowRunFrameReplay(void);
void SnowRunFrameActive(void);
void SnowStartFadeOut(void);
void SnowSaveGhost(void);
void SnowStateEnd(void);
void SnowPlaySfx(s32 channel, s32 id, s32 volume);
s32 SnowPrepareFinishA(void);
void SnowPrepareFinishB(void);
s32 SnowGetRank(void);

void SnowUpdateResultCount(void);
void SnowUpdateFinishFade(void);
void SnowUpdateFinishMenu(void);
void SnowUpdateEndTransition(void);
void SnowUpdateLeave(void);

void SnowUpdateFinishWait(void) {
    if (g_SnowFinish.newRecord != 0) {
        SnowDrawBannerB(g_SnowFinish.bannerFrame++);
    }

    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowRunFrameReplay();

    if (g_SnowFinish.timer++ > SNOW_FINISH_FRAMES) {
        g_SnowFinish.timer = 0;
        if (g_SnowTimeTrial != 0) {
            g_SnowFinish.newRank = SnowPrepareFinishA();
        } else {
            SnowPrepareFinishB();
        }
        g_SnowMainState = (g_SnowTimeTrial != 0) ? SnowUpdateFinishFade : SnowUpdateResultCount;
    }
}

// Shows the points of the run. The rider is pleased with them or not.
void SnowUpdateResultCount(void) {
    SnowDrawScore(SNOW_PANEL_WORK, g_SnowFinish.timer, &g_SnowOt[1]);
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowRunFrameReplay();
    if (g_SnowFinish.timer++ >= 80) {
        g_SnowRider.state.value = g_SnowScore.total < 100
                                      ? (g_SnowScore.total < 70
                                             ? (g_SnowScore.total < 50
                                                    ? (g_SnowScore.total >= 30 ? SNOW_STATE_SAD : SNOW_STATE_ANGRY)
                                                    : SNOW_STATE_REST)
                                             : SNOW_STATE_GLAD)
                                      : SNOW_STATE_CHEER;
        g_SnowFinish.choice = 0;
        g_SnowFinish.rank = SnowGetRank();
        g_SnowMainState = SnowUpdateFinishMenu;
    }
}

// Shows the records of a trial.
void SnowUpdateFinishFade(void) {
    SnowDrawRecords(g_SnowCourseIdx - 1, g_SnowFinish.newRank, g_SnowFinish.timer);
    if (g_SnowFinish.newRecord && g_SnowFinish.timer == 0) {
        SnowPlaySfx(4, SNOW_SFX_FINISH, 0x7F);
    }
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowRunFrameReplay();
    if (++g_SnowFinish.timer > 36) {
        s32 state;

        if (!g_SnowFinish.newRecord) {
            s32 time = g_SnowScore.time;

            if (time < 30) {
                if (time >= 15) {
                    state = SNOW_STATE_SAD;
                } else {
                    state = SNOW_STATE_ANGRY;
                }
            } else {
                state = SNOW_STATE_REST;
            }
        } else {
            state = SNOW_STATE_GLAD;
        }
        g_AkaoCmd.opcode = AKAO_SLIDE_VOL_BALANCE_SLOT3;
        g_SnowRider.state.value = state;
        g_AkaoCmd.params[0] = 300;
        g_AkaoCmd.params[1] = 0;
        AkaoExec();
        g_SnowFinish.choice = 0;
        g_SnowFinish.rank = SnowGetRank();
        g_SnowMainState = SnowUpdateFinishMenu;
    }
}

// Lets the player choose to go again or to leave.
void SnowUpdateFinishMenu(void) {
    if (g_SnowFinish.choice) {
        if (g_SnowPressedButtons & SNOW_PAD_UP) {
            g_SnowFinish.choice = 0;
        }
    } else if (g_SnowPressedButtons & SNOW_PAD_DOWN) {
        g_SnowFinish.choice = 1;
    }
    SnowDrawFinishMenu(g_SnowFinish.choice);
    SnowDrawCoursePicture(g_SnowFinish.rank);
    if (g_SnowTimeTrial) {
        SnowDrawRecords(g_SnowCourseIdx - 1, g_SnowFinish.newRank, g_SnowFinish.timer);
    } else {
        SnowDrawScore(SNOW_PANEL_WORK, g_SnowFinish.timer, &g_SnowOt[1]);
    }
    // The rider doesn't see the buttons.
    g_SnowFinish.held = g_SnowButtons;
    g_SnowFinish.pressed = g_SnowPressedButtons;
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowRunFrameReplay();
    g_SnowPressedButtons = g_SnowFinish.pressed;
    g_SnowButtons = g_SnowFinish.held;
    if (g_SnowPressedButtons & SNOW_PAD_CONFIRM) {
        g_SnowFinish.timer = 0;
        g_SnowMainState = g_SnowFinish.choice ? SnowUpdateLeave : SnowUpdateEndTransition;
    }
}

void SnowUpdateEndTransition(void) {
    if (g_SnowFinish.timer == 0) {
        SnowStartFadeOut();
    }
    g_SnowFinish.timer += 8;
    if (g_SnowFinish.timer < 0x100) {
        SnowDrawFade(g_SnowFinish.timer, g_SnowOt);
        g_SnowPressedButtons = 0;
        g_SnowButtons = 0;
        g_SnowRunActive = 0;
        SnowRunFrameActive();
    } else {
        if (g_SnowGhostEnabled != 0 && g_SnowTimeTrial != 0 && g_SnowGhostCount < SNOW_GHOST_FRAMES &&
            SNOW_KEEPS_GHOST()) {
            SnowSaveGhost();
        }
        SnowDrawColorFade(0xFFFFFF, g_SnowOt);
        g_SnowMainState = SnowStateEnd;
    }
}

void SnowUpdateLeave(void) {
    if (g_SnowFinish.timer == 0) {
        SnowStartFadeOut();
    }
    g_SnowFinish.timer += 8;
    if (g_SnowFinish.timer < 0x100) {
        SnowDrawFadeToBlack(g_SnowFinish.timer, g_SnowOt);
        g_SnowPressedButtons = 0;
        g_SnowButtons = 0;
        g_SnowRunActive = 0;
        SnowRunFrameActive();
    } else {
        SnowDrawColorFade(0, g_SnowOt);
        g_SnowRunning = 0;
    }
}

void SnowStateEnd(void) {
    SnowInitSound();
    SnowStartAmbience();
    SnowStartRun(0, 0, 0x10);
    SnowDrawColorFade(0xFFFFFF, g_SnowOt);
    g_SnowMainState = SnowStateTitle;
}
