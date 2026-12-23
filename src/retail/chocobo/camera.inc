#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

void ChocoboQueueEvent(s16 id, s16 racer) {
    if (g_ChocoboModeFlags.playerRacing == -1) {
        g_ChocoboEventState.event.type = -1;
        g_ChocoboQueuedRacer = racer;
        g_ChocoboTrackHolder.queuedEvent = id;
        return;
    }
    g_ChocoboEventPending = -1;
    if (id != -1) {
        g_ChocoboPadState.focusRacer = racer;
        g_ChocoboTrackHolder.eventRacer = racer;
        g_ChocoboEventState.event = g_ChocoboTrackHolder.track->events[id - 1];
    }
}

const VECTOR g_ChocoboCameraUp = {0, 0x1000, 0, 0};

void ChocoboLookAt(MATRIX* m, SVECTOR* eye, SVECTOR* at) {
    VECTOR dir;
    VECTOR side;
    VECTOR fwd;
    VECTOR up = g_ChocoboCameraUp;

    dir.vx = at->vx - eye->vx;
    dir.vy = at->vy - eye->vy;
    dir.vz = at->vz - eye->vz;
    VectorNormal(&dir, &fwd);
    OuterProduct12(&fwd, &up, &dir);
    VectorNormal(&dir, &side);
    OuterProduct12(&fwd, &side, &dir);
    VectorNormal(&dir, &up);
    m->m[0][0] = side.vx;
    m->m[0][1] = side.vy;
    m->m[0][2] = side.vz;
    m->m[1][0] = up.vx;
    m->m[1][1] = up.vy;
    m->m[1][2] = up.vz;
    m->m[2][0] = fwd.vx;
    m->m[2][1] = fwd.vy;
    m->m[2][2] = fwd.vz;
    ApplyMatrix(m, eye, &dir);
    m->t[0] = -dir.vx;
    m->t[1] = -dir.vy;
    m->t[2] = -dir.vz;
}

void ChocoboUpdateEventSpeed(void) {
    s32 speed;
    s32* pending;

    if (g_ChocoboEventState.event.type == 2) {
        switch (g_ChocoboEventState.event.speedMode) {
        case 0:
            speed = 0;
            break;
        case 1:
            speed = g_ChocoboRacers[g_ChocoboPadState.focusRacer].speed / 2;
            break;
        case 2:
            speed = g_ChocoboRacers[g_ChocoboPadState.focusRacer].speed;
            break;
        case 3:
            speed = g_ChocoboRacers[g_ChocoboPadState.focusRacer].speed * 2;
            break;
        }
        pending = &g_ChocoboEventPending;
        if (*pending) {
            ChocoboSelectRacerAtSegment(g_ChocoboPadState.focusRacer, speed, g_ChocoboEventState.event.eye.pad);
            *pending = 0;
        }
    } else {
        ChocoboSelectRacer(g_ChocoboPadState.focusRacer);
    }
    if ((g_ChocoboEventState.finishFrames && !g_ChocoboModeFlags.playerRacing) || (g_ChocoboModeFlags.playerRacing && g_ChocoboRacers[0].finished)) {
        g_ChocoboEventState.event.type = 10;
#ifndef RETAIL_JP
        g_ChocoboSnapCamera = -1;
#endif
        g_ChocoboPadState.focusRacer = g_ChocoboFinishCameraRacer;
    }
}

const VECTOR g_ChocoboCameraOrigin = {0, 0, 0, 0};
const SVECTOR g_ChocoboCameraRotation = {0, 0, 0, 0};

void ChocoboUpdateCamera(void) {
    VECTOR pos = g_ChocoboCameraOrigin;
    MATRIX m;
    SVECTOR rot = g_ChocoboCameraRotation;
    int flag;
#ifdef RETAIL_JP
    ChocoboLookAt(&m, &g_ChocoboEyeGoal, &g_ChocoboTargetGoal);
#else
    s32* snap;

    snap = &g_ChocoboSnapCamera;
    if (*snap) {
        g_ChocoboEye = g_ChocoboEyeGoal;
        g_ChocoboTarget = g_ChocoboTargetGoal;
        *snap = 0;
    }
    g_ChocoboTarget.vx = (g_ChocoboTarget.vx * 3 + g_ChocoboTargetGoal.vx) / 4;
    g_ChocoboTarget.vy = (g_ChocoboTarget.vy * 7 + g_ChocoboTargetGoal.vy) / 8;
    g_ChocoboTarget.vz = (g_ChocoboTarget.vz * 3 + g_ChocoboTargetGoal.vz) / 4;
    g_ChocoboEye.vx = (g_ChocoboEye.vx * 3 + g_ChocoboEyeGoal.vx) / 4;
    g_ChocoboEye.vy = (g_ChocoboEye.vy * 7 + g_ChocoboEyeGoal.vy) / 8;
    g_ChocoboEye.vz = (g_ChocoboEye.vz * 3 + g_ChocoboEyeGoal.vz) / 4;
    ChocoboLookAt(&m, &g_ChocoboEye, &g_ChocoboTarget);
#endif
    RotMatrixYXZ(&rot, &g_ChocoboWorldMatrix);
    TransMatrix(&g_ChocoboWorldMatrix, &pos);
    MulMatrix2(&m, &g_ChocoboWorldMatrix);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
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
