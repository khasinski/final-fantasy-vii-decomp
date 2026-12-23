//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include <game.h>
#include <akao.h>
#include "../snobo/region.h"
#include "../snobo/run_time.h"
#include "../snobo/run.h"
#include "finish.h"
#include "ghost.h"
#include "menu_ids.h"
#include <libgpu.h>

// Four seconds.
#ifdef SNOW_PAL
#define SNOW_FINISH_FRAMES 200
#else
#define SNOW_FINISH_FRAMES 240
#endif

#define SNOW_PAD_CONFIRM (SNOW_PAD_START | SNOW_PAD_CROSS | SNOW_PAD_CIRCLE)
#define SNOW_SFX_FINISH 0x1B9

#ifdef RETAIL_JP
#define SNOW_GHOST_FRAMES 0x2220
#define SNOW_KEEPS_GHOST() (!g_SnowFinish.newRank || !g_SnowGhosts[g_SnowCourseIdx].valid)
#else
#define SNOW_GHOST_FRAMES 0x1BB0
#define SNOW_KEEPS_GHOST() (g_SnowRunTime.value < g_SnowGhosts[g_SnowCourseIdx].time.value)
#define SnowDrawFinishMenu(choice) SnowDrawMenu(SNOW_MENU_FINISH, choice)
#endif

void SnowDrawFinishBanner(s32 frame);
void SnowDrawScore(void* panel, s32 frame, u_long* ot);
void SnowDrawRecords(s32 course, s32 newRank, s32 frame);
#ifdef RETAIL_JP
void SnowDrawFinishMenu(s16 choice);
#endif
void SnowDrawCoursePicture(s32 rank);
void SnowDrawFadeToBlack(s32 level, u_long* ot); // to black
void SnowRunFrameReplay(void);
void SnowStartFadeOut(void);
void SnowSaveGhost(void);
void SnowMainRestart(void);
s32 SnowRecordTrial(void);
void SnowRecordRun(void);
s32 SnowGetRank(void);

void SnowMainScore(void);
void SnowMainRecords(void);
void SnowMainMenu(void);

void SnowMainFinish(void) {
    if (g_SnowFinish.newRecord != 0) {
        SnowDrawFinishBanner(g_SnowFinish.bannerFrame++);
    }

    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowRunFrameReplay();

    if (g_SnowFinish.timer++ > SNOW_FINISH_FRAMES) {
        g_SnowFinish.timer = 0;
        if (g_SnowTimeTrial != 0) {
            g_SnowFinish.newRank = SnowRecordTrial();
        } else {
            SnowRecordRun();
        }
        g_SnowMainState = (g_SnowTimeTrial != 0) ? SnowMainRecords : SnowMainScore;
    }
}

// Shows the points of the run. The rider cheers, is glad, does not care, is sad or gets angry.
void SnowMainScore(void) {
    SnowDrawScore(SNOW_SCRATCH, g_SnowFinish.timer, &g_SnowOt[1]);
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowRunFrameReplay();
    if (g_SnowFinish.timer++ >= 80) {
        g_SnowRider.state.value = g_SnowScore.total < 100
                                      ? (g_SnowScore.total < 70
                                             ? (g_SnowScore.total < 50
                                                    ? (g_SnowScore.total >= 30 ? SNOW_STATE_SAD : SNOW_STATE_ANGRY)
                                                    : SNOW_STATE_STAND)
                                             : SNOW_STATE_GLAD)
                                      : SNOW_STATE_CHEER;
        g_SnowFinish.choice = 0;
        g_SnowFinish.rank = SnowGetRank();
        g_SnowMainState = SnowMainMenu;
    }
}

// Shows the records of a trial.
void SnowMainRecords(void) {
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
                state = SNOW_STATE_STAND;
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
        g_SnowMainState = SnowMainMenu;
    }
}

// Lets the player choose to go again or to leave.
void SnowMainMenu(void) {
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
        SnowDrawScore(SNOW_SCRATCH, g_SnowFinish.timer, &g_SnowOt[1]);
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
        g_SnowMainState = g_SnowFinish.choice ? SnowMainLeave : SnowMainFadeToRestart;
    }
}

void SnowMainFadeToRestart(void) {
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
        if (g_SnowRunEnded != 0 && g_SnowTimeTrial != 0 && g_SnowGhosts[0].frame < SNOW_GHOST_FRAMES &&
            SNOW_KEEPS_GHOST()) {
            SnowSaveGhost();
        }
        SnowDrawColorFade(0xFFFFFF, g_SnowOt);
        g_SnowMainState = SnowMainRestart;
    }
}

void SnowMainLeave(void) {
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

void SnowMainRestart(void) {
    SnowInitSound();
    SnowStartAmbience();
    SnowStartRun(0, 0, SNOW_STATE_READY);
    SnowDrawColorFade(0xFFFFFF, g_SnowOt);
    g_SnowMainState = SnowMainTitle;
}
