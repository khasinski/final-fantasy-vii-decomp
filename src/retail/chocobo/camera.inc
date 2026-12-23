#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

void ChocoboQueueEvent(s16 id, s16 racer) {
    if (g_ChocoboPlayerRacing == -1) {
        g_ChocoboEvent.type = -1;
        g_ChocoboQueuedRacer = racer;
        g_ChocoboQueuedEvent = id;
        return;
    }
    g_ChocoboEventPending = -1;
    if (id != -1) {
        g_ChocoboFocusRacer = racer;
        g_ChocoboEventRacer = racer;
        g_ChocoboEvent = g_ChocoboTrack->events[id - 1];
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

    if (g_ChocoboEvent.type == 2) {
        switch (g_ChocoboEvent.speedMode) {
        case 0:
            speed = 0;
            break;
        case 1:
            speed = g_ChocoboRacers[g_ChocoboFocusRacer].speed / 2;
            break;
        case 2:
            speed = g_ChocoboRacers[g_ChocoboFocusRacer].speed;
            break;
        case 3:
            speed = g_ChocoboRacers[g_ChocoboFocusRacer].speed * 2;
            break;
        }
        pending = &g_ChocoboEventPending;
        if (*pending) {
            ChocoboSelectRacerAtSegment(g_ChocoboFocusRacer, speed, g_ChocoboEvent.eye.pad);
            *pending = 0;
        }
    } else {
        ChocoboSelectRacer(g_ChocoboFocusRacer);
    }
    if ((g_ChocoboFinishTime && !g_ChocoboPlayerRacing) || (g_ChocoboPlayerRacing && g_ChocoboRacers[0].finished)) {
        g_ChocoboEvent.type = 10;
#ifndef RETAIL_JP
        g_ChocoboSnapCamera = -1;
#endif
        g_ChocoboFocusRacer = g_ChocoboFinishCameraRacer;
    }
}

// The seventh racer carries the camera.
#define ANCHOR g_ChocoboRacers[NUM_CHOCOBO]
#define FOCUS g_ChocoboRacers[g_ChocoboFocusRacer]
#define CHASE g_ChocoboChaseCameras[g_ChocoboChaseCamera]

#define COPY_POSITION(to, from)                                                                                        \
    {                                                                                                                  \
        SVECTOR* d = &(to);                                                                                            \
        SVECTOR* s = &(from);                                                                                          \
        d->vx = s->vx;                                                                                                 \
        d->vy = s->vy;                                                                                                 \
        d->vz = s->vz;                                                                                                 \
    }

void ChocoboUpdateCamera(void);

// Chooses the eye and the target of the camera, and the part of the course to draw.
void ChocoboUpdateCameraAndEvents(void) {
    ChocoboUpdateEventSpeed();
    switch ((s8)(g_ChocoboEvent.type + 1)) {
    case 0:
    case 1:
    default: {
        s32 n = g_ChocoboSegCount - 10;

        g_ChocoboFirstVisibleSegment = (ANCHOR.segment + n) % g_ChocoboSegCount;
        g_ChocoboLastVisibleSegment =
            (g_ChocoboFirstVisibleSegment + g_ChocoboSegments[ANCHOR.segment].visibleCount) % g_ChocoboSegCount;
        g_ChocoboEyeGoal.vy = CHASE.eyeHeight + g_ChocoboCameraGround;
        g_ChocoboEyeGoal.vx =
            (g_ChocoboEyeGoal.vx + ANCHOR.pos.vx - (rsin(ANCHOR.targetRot.vy) >> CHASE.distanceShift)) / 2;
        g_ChocoboEyeGoal.vz =
            (g_ChocoboEyeGoal.vz + ANCHOR.pos.vz - (-rcos(ANCHOR.targetRot.vy) >> CHASE.distanceShift)) / 2;
        g_ChocoboTargetGoal.vy = (g_ChocoboTargetGoal.vy * 3 + FOCUS.pos.vy + CHASE.targetHeight) / 4;
        g_ChocoboTargetGoal.vx = (FOCUS.pos.vx * 7 + ANCHOR.pos.vx) / 8;
        g_ChocoboTargetGoal.vz = (FOCUS.pos.vz * 7 + ANCHOR.pos.vz) / 8;
        break;
    }
    case 2:
        g_ChocoboEyeGoal = g_ChocoboEvent.eye;
        if (g_ChocoboEvent.speedMode) {
            s32 n = g_ChocoboSegCount - 60;

            g_ChocoboFirstVisibleSegment = (FOCUS.segment + n) % g_ChocoboSegCount;
            g_ChocoboLastVisibleSegment = (g_ChocoboFirstVisibleSegment + 120) % g_ChocoboSegCount;
            COPY_POSITION(g_ChocoboTargetGoal, FOCUS.pos);
        } else {
            g_ChocoboTargetGoal = g_ChocoboEvent.target;
            g_ChocoboFirstVisibleSegment = g_ChocoboEvent.eye.pad;
            g_ChocoboLastVisibleSegment = g_ChocoboEvent.target.pad;
        }
        break;
    case 3: {
        s32 segment = ANCHOR.segment;

        if (FOCUS.segment < segment) {
            s32 n = g_ChocoboSegCount - 100;

            g_ChocoboFirstVisibleSegment = (FOCUS.segment + n) % g_ChocoboSegCount;
            g_ChocoboLastVisibleSegment = segment + 10;
        } else {
            s32 n = g_ChocoboSegCount + 100;

            g_ChocoboFirstVisibleSegment = segment - 15;
            g_ChocoboLastVisibleSegment = (FOCUS.segment + n) % g_ChocoboSegCount;
        }
        g_ChocoboEyeGoal.vy = ANCHOR.pos.vy + g_ChocoboEvent.height;
        g_ChocoboEyeGoal.vx = ANCHOR.pos.vx - (rsin(ANCHOR.targetRot.vy) >> CHASE.distanceShift);
        g_ChocoboEyeGoal.vz = ANCHOR.pos.vz - (-rcos(ANCHOR.targetRot.vy) >> CHASE.distanceShift);
        g_ChocoboTargetGoal.vx = (FOCUS.pos.vx + ANCHOR.pos.vx) / 2;
        g_ChocoboTargetGoal.vy = (FOCUS.pos.vy + ANCHOR.pos.vy) / 2 + 200;
        g_ChocoboTargetGoal.vz = (FOCUS.pos.vz + ANCHOR.pos.vz) / 2;
        break;
    }
    case 4: {
        s32 n = g_ChocoboSegCount - 60;

        g_ChocoboFirstVisibleSegment = (FOCUS.segment + n) % g_ChocoboSegCount;
        g_ChocoboLastVisibleSegment = (g_ChocoboFirstVisibleSegment + 120) % g_ChocoboSegCount;
        COPY_POSITION(g_ChocoboEyeGoal, FOCUS.pos);
        // The eye of the event holds the divisors of the circle here.
        g_ChocoboEyeGoal.vy += g_ChocoboEvent.eye.vy + rcos(g_ChocoboFrame * 16) / g_ChocoboEvent.eye.vx;
        g_ChocoboEyeGoal.vx -= rcos(g_ChocoboFrame * 16) / g_ChocoboEvent.eye.vz;
        g_ChocoboEyeGoal.vz -= rsin(g_ChocoboFrame * 16) / g_ChocoboEvent.eye.pad;
        COPY_POSITION(g_ChocoboTargetGoal, FOCUS.pos);
        break;
    }
    case 11: {
        // Based at the first position, so that every element starts with the position of its racer.
        Chocobo* racers = (Chocobo*)&g_ChocoboRacers[0].pos;

        g_ChocoboLastVisibleSegment = 70;
        COPY_POSITION(g_ChocoboEyeGoal, *(SVECTOR*)&racers[g_ChocoboFocusRacer]);
        g_ChocoboFirstVisibleSegment = g_ChocoboSegCount - 20;
        g_ChocoboEyeGoal.vy += 800;
        g_ChocoboEyeGoal.vx -= rcos(g_ChocoboFrame * 16) / 6;
        g_ChocoboEyeGoal.vz -= rsin(g_ChocoboFrame * 16) / 6;
        COPY_POSITION(g_ChocoboTargetGoal, *(SVECTOR*)&racers[g_ChocoboFocusRacer]);
        g_ChocoboTargetGoal.vy += 200;
        break;
    }
    }
    ChocoboUpdateCamera();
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
        g_ChocoboTrack->nodes[node - 0x80].step = -1;
    } else {
        g_ChocoboTrack->nodes[node].step = 1;
    }
}
