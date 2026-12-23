//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/region.h"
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
    s16 technique;
    s16 time;
    s16 balloons;
    s16 total;
} SnowScore;

typedef struct {
    u32 best;
    u32 others[3];
} SnowRecord;

typedef struct {
    u32 held;
    u32 pressed;
} SnowPads;

typedef struct {
    /* 0x00 */ s16 id;
    /* 0x04 */ s32 args[5];
} SnowAkaoCommand;

#ifdef RETAIL_JP
typedef struct {
    /* 0x00 */ s16 valid;
    /* 0x02 */ s16 frame;
    /* 0x04 */ s16 pad04[4];
} SnowGhost;

#define SNOW_GHOST_FRAMES 0x2220
#define SNOW_KEEPS_GHOST() (!g_Snow2RaceGhost || !g_SnowGhosts[g_Snow2CourseIdx].valid)
#else
#define SNOW_GHOST_FRAMES 0x1BB0
#define SNOW_KEEPS_GHOST() (g_SnowRunTime < g_SnowRecords[g_Snow2CourseIdx].best)
#define SnowDrawFinishMenu(choice) SnowDrawMenu(0, choice)
#endif

extern SnowFinish g_SnowFinish;
extern u_long* g_SnoboOt;
extern u32 g_SnowButtons;
extern u32 g_SnowPressedButtons;
extern s16 g_SnowHudActive;
extern s16 g_Snow2CourseIdx;
extern s16 g_Snow2FinishFlag; // a trial against the time
extern SnowScore g_SnowScore;
extern SnowAkaoCommand g_AkaoCmd;
extern u8 g_Snow2GhostEnabled;
extern s16 g_Snow2GhostCount;
extern u32 g_SnowRunTime;
extern SnowRecord g_SnowRecords[];
extern u8 g_SnowRunning; // cleared to leave the minigame
#ifdef RETAIL_JP
extern s32 g_Snow2RaceGhost;
extern SnowGhost g_SnowGhosts[];
#endif
extern void (*g_Snow2MainState)(void);

void Snow2DrawBannerB(s32 frame);
void SnowDrawScore(void* panel, s32 frame, u_long* ot);
void SnowDrawRecords(s32 course, s32 newRank, s32 frame);
#ifdef RETAIL_JP
void SnowDrawFinishMenu(s16 choice);
#else
void SnowDrawMenu(s32 id, s32 choice);
#endif
void SnowDrawCoursePicture(s32 rank);
void Snow2DrawFade(s32 level, u_long* ot); // to black
void SnoboDrawFadeOverlay(s32 level, u_long* ot); // to white
void SnoboDrawSolidOverlay(u32 color, u_long* ot);
void Snow2RunFrameReplay(void);
void Snow2RunFrameActive(void);
void Snow2StartFadeOut(void);
void Snow2SaveGhost(void);
void Snow2StateEnd(void);
void SnoboPlayChannelSfx(s32 channel, s32 id, s32 volume);
void AkaoExec(void);
s32 Snow2PrepareFinishA(void);
void Snow2PrepareFinishB(void);
s32 Snow2GetRank(void);

void Snow2UpdateResultCount(void);
void Snow2UpdateFinishFade(void);
void SnowUpdateFinishMenu(void);
void Snow2UpdateEndTransition(void);
void SnowUpdateLeave(void);

void Snow2UpdateFinishWait(void) {
    if (g_SnowFinish.newRecord != 0) {
        Snow2DrawBannerB(g_SnowFinish.bannerFrame++);
    }

    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    Snow2RunFrameReplay();

    if (g_SnowFinish.timer++ > SNOW_FINISH_FRAMES) {
        g_SnowFinish.timer = 0;
        if (g_Snow2FinishFlag != 0) {
            g_SnowFinish.newRank = Snow2PrepareFinishA();
        } else {
            Snow2PrepareFinishB();
        }
        g_Snow2MainState = (g_Snow2FinishFlag != 0) ? Snow2UpdateFinishFade : Snow2UpdateResultCount;
    }
}

// Shows the points of the run. The rider is pleased with them or not.
void Snow2UpdateResultCount(void) {
    SnowDrawScore(SNOW_PANEL_WORK, g_SnowFinish.timer, &g_SnoboOt[1]);
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    Snow2RunFrameReplay();
    if (g_SnowFinish.timer++ >= 80) {
        g_SnowRider.state.value = g_SnowScore.total < 100
                                      ? (g_SnowScore.total < 70
                                             ? (g_SnowScore.total < 50
                                                    ? (g_SnowScore.total >= 30 ? SNOW_STATE_SAD : SNOW_STATE_ANGRY)
                                                    : SNOW_STATE_REST)
                                             : SNOW_STATE_GLAD)
                                      : SNOW_STATE_CHEER;
        g_SnowFinish.choice = 0;
        g_SnowFinish.rank = Snow2GetRank();
        g_Snow2MainState = SnowUpdateFinishMenu;
    }
}

// Shows the records of a trial.
void Snow2UpdateFinishFade(void) {
    SnowDrawRecords(g_Snow2CourseIdx - 1, g_SnowFinish.newRank, g_SnowFinish.timer);
    if (g_SnowFinish.newRecord && g_SnowFinish.timer == 0) {
        SnoboPlayChannelSfx(4, SNOW_SFX_FINISH, 0x7F);
    }
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    Snow2RunFrameReplay();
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
        g_AkaoCmd.id = 0xA7;
        g_SnowRider.state.value = state;
        g_AkaoCmd.args[0] = 300;
        g_AkaoCmd.args[1] = 0;
        AkaoExec();
        g_SnowFinish.choice = 0;
        g_SnowFinish.rank = Snow2GetRank();
        g_Snow2MainState = SnowUpdateFinishMenu;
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
    if (g_Snow2FinishFlag) {
        SnowDrawRecords(g_Snow2CourseIdx - 1, g_SnowFinish.newRank, g_SnowFinish.timer);
    } else {
        SnowDrawScore(SNOW_PANEL_WORK, g_SnowFinish.timer, &g_SnoboOt[1]);
    }
    // The rider doesn't see the buttons.
    g_SnowFinish.held = g_SnowButtons;
    g_SnowFinish.pressed = g_SnowPressedButtons;
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    Snow2RunFrameReplay();
    g_SnowPressedButtons = g_SnowFinish.pressed;
    g_SnowButtons = g_SnowFinish.held;
    if (g_SnowPressedButtons & SNOW_PAD_CONFIRM) {
        g_SnowFinish.timer = 0;
        g_Snow2MainState = g_SnowFinish.choice ? SnowUpdateLeave : Snow2UpdateEndTransition;
    }
}

void Snow2UpdateEndTransition(void) {
    if (g_SnowFinish.timer == 0) {
        Snow2StartFadeOut();
    }
    g_SnowFinish.timer += 8;
    if (g_SnowFinish.timer < 0x100) {
        SnoboDrawFadeOverlay(g_SnowFinish.timer, g_SnoboOt);
        g_SnowPressedButtons = 0;
        g_SnowButtons = 0;
        g_SnowHudActive = 0;
        Snow2RunFrameActive();
    } else {
        if (g_Snow2GhostEnabled != 0 && g_Snow2FinishFlag != 0 && g_Snow2GhostCount < SNOW_GHOST_FRAMES &&
            SNOW_KEEPS_GHOST()) {
            Snow2SaveGhost();
        }
        SnoboDrawSolidOverlay(0xFFFFFF, g_SnoboOt);
        g_Snow2MainState = Snow2StateEnd;
    }
}

void SnowUpdateLeave(void) {
    if (g_SnowFinish.timer == 0) {
        Snow2StartFadeOut();
    }
    g_SnowFinish.timer += 8;
    if (g_SnowFinish.timer < 0x100) {
        Snow2DrawFade(g_SnowFinish.timer, g_SnoboOt);
        g_SnowPressedButtons = 0;
        g_SnowButtons = 0;
        g_SnowHudActive = 0;
        Snow2RunFrameActive();
    } else {
        SnoboDrawSolidOverlay(0, g_SnoboOt);
        g_SnowRunning = 0;
    }
}
