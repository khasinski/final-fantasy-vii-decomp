//! PSYQ=3.3 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include <game.h>
#include <libgte.h>
#include "chocobo_retail.h"

#define CHOCOBO_EVENT_SPEED 2
#define CHOCOBO_EVENT_FINISH 10

extern s16 g_ChocoboFollowedRacer;
extern s32 g_ChocoboEventPending;
extern s32 g_ChocoboCameraCut;
extern s32 g_ChocoboLeader;
// Where the camera is and what it looks at, and the values both move to.
extern SVECTOR g_ChocoboCameraEye;
extern SVECTOR g_ChocoboCameraAt;
extern SVECTOR g_ChocoboCameraEyeGoal;
extern SVECTOR g_ChocoboCameraAtGoal;

void ChocoboSelectRacer(s32 id);

// Starts the track event with the given number (counted from 1) for one racer.
void ChocoboQueueEvent(s16 event, s16 racer) {
    if (g_ChocoboModeFlags.playerRacing == -1) {
        g_ChocoboEventState.event.type = -1;
        g_ChocoboFollowedRacer = racer;
        g_ChocoboTrackHolder.unk24 = event;
    } else {
        g_ChocoboEventPending = -1;
        if (event != -1) {
            g_ChocoboPadState.unkC = racer;
            g_ChocoboTrackHolder.unk14 = racer;
            g_ChocoboEventState.event = g_ChocoboTrackHolder.track->events[event - 1];
        }
    }
}

// Builds the view matrix of a camera at "eye" that looks at "at".
void ChocoboLookAt(MATRIX* view, SVECTOR* eye, SVECTOR* at) {
    VECTOR dir;
    VECTOR right;
    VECTOR forward;
    VECTOR up = {0, 4096, 0};

    dir.vx = at->vx - eye->vx;
    dir.vy = at->vy - eye->vy;
    dir.vz = at->vz - eye->vz;
    VectorNormal(&dir, &forward);
    OuterProduct12(&forward, &up, &dir);
    VectorNormal(&dir, &right);
    OuterProduct12(&forward, &right, &dir);
    VectorNormal(&dir, &up);
    view->m[0][0] = right.vx;
    view->m[0][1] = right.vy;
    view->m[0][2] = right.vz;
    view->m[1][0] = up.vx;
    view->m[1][1] = up.vy;
    view->m[1][2] = up.vz;
    view->m[2][0] = forward.vx;
    view->m[2][1] = forward.vy;
    view->m[2][2] = forward.vz;
    ApplyMatrix(view, eye, &dir);
    view->t[0] = -dir.vx;
    view->t[1] = -dir.vy;
    view->t[2] = -dir.vz;
}

void ChocoboUpdateEventSpeed(void) {
    s32 speed;

    if (g_ChocoboEventState.event.type == CHOCOBO_EVENT_SPEED) {
        switch (g_ChocoboEventState.event.unk1) {
        case 0:
            speed = 0;
            break;
        case 1:
            speed = g_ChocoboRacers[g_ChocoboPadState.unkC].speed / 2;
            break;
        case 2:
            speed = g_ChocoboRacers[g_ChocoboPadState.unkC].speed;
            break;
        case 3:
            speed = g_ChocoboRacers[g_ChocoboPadState.unkC].speed * 2;
            break;
        }
        if (g_ChocoboEventPending) {
            ChocoboSelectRacerAtSegment(g_ChocoboPadState.unkC, speed, g_ChocoboEventState.event.unkA);
            g_ChocoboEventPending = 0;
        }
    } else {
        ChocoboSelectRacer(g_ChocoboPadState.unkC);
    }
    if ((g_ChocoboEventState.unk8 && !g_ChocoboModeFlags.playerRacing) ||
        (g_ChocoboModeFlags.playerRacing && g_ChocoboRacers[0].unk7E)) {
        g_ChocoboEventState.event.type = CHOCOBO_EVENT_FINISH;
        g_ChocoboCameraCut = -1;
        g_ChocoboPadState.unkC = g_ChocoboLeader;
    }
}

void ChocoboUpdateCamera(void) {
    VECTOR pos = {0, 0, 0, 0};
    MATRIX view;
    SVECTOR rot = {0, 0, 0, 0};
    long flag;

    if (g_ChocoboCameraCut) {
        g_ChocoboCameraEye = g_ChocoboCameraEyeGoal;
        g_ChocoboCameraAt = g_ChocoboCameraAtGoal;
        g_ChocoboCameraCut = 0;
    }
    g_ChocoboCameraAt.vx = (g_ChocoboCameraAt.vx * 3 + g_ChocoboCameraAtGoal.vx) / 4;
    g_ChocoboCameraAt.vy = (g_ChocoboCameraAt.vy * 7 + g_ChocoboCameraAtGoal.vy) / 8;
    g_ChocoboCameraAt.vz = (g_ChocoboCameraAt.vz * 3 + g_ChocoboCameraAtGoal.vz) / 4;
    g_ChocoboCameraEye.vx = (g_ChocoboCameraEye.vx * 3 + g_ChocoboCameraEyeGoal.vx) / 4;
    g_ChocoboCameraEye.vy = (g_ChocoboCameraEye.vy * 7 + g_ChocoboCameraEyeGoal.vy) / 8;
    g_ChocoboCameraEye.vz = (g_ChocoboCameraEye.vz * 3 + g_ChocoboCameraEyeGoal.vz) / 4;
    ChocoboLookAt(&view, &g_ChocoboCameraEye, &g_ChocoboCameraAt);
    RotMatrixYXZ(&rot, &g_ChocoboWorldMatrix);
    TransMatrix(&g_ChocoboWorldMatrix, &pos);
    MulMatrix2(&view, &g_ChocoboWorldMatrix);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    RotTrans((SVECTOR*)&pos, (VECTOR*)g_ChocoboWorldMatrix.t, &flag);
    SetRotMatrix(&g_ChocoboWorldMatrix);
    SetTransMatrix(&g_ChocoboWorldMatrix);
}

void ChocoboSetNodeStep(s16 node) {
    if (node > 0x80) {
        g_ChocoboTrackHolder.track->nodes[node - 0x80].step = -1;
    } else {
        g_ChocoboTrackHolder.track->nodes[node].step = 1;
    }
}
