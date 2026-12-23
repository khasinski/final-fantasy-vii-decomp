//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

static inline void SmoothGround(s32 y) {
    g_ChocoboCameraGround = (g_ChocoboCameraGround * 7 + y) / 8;
}

static inline void AdvanceLane(Chocobo* c, s32 id, s32 count, VECTOR* next) {
    s32 nextId;
    s32 w;
    s32 segment;

    nextId = (s16)(id + count) % count;
    c->segment = c->nextSegment;
    c->nextSegment = nextId;
    segment = c->nextSegment;
    w = 256 - c->laneWeight;
    c->next.vx = (g_ChocoboSegments[segment].p0.vx * c->laneWeight + g_ChocoboSegments[segment].p1.vx * w) / 256;
    c->next.vy = (g_ChocoboSegments[segment].p0.vy * c->laneWeight + g_ChocoboSegments[segment].p1.vy * w) / 256;
    c->next.vz = (g_ChocoboSegments[segment].p0.vz * c->laneWeight + g_ChocoboSegments[segment].p1.vz * w) / 256;
    segment = (c->nextSegment + 1) % g_ChocoboSegCount;
    next->vx = (g_ChocoboSegments[segment].p0.vx * c->laneWeight + g_ChocoboSegments[segment].p1.vx * w) / 256;
    next->vy = (g_ChocoboSegments[segment].p0.vy * c->laneWeight + g_ChocoboSegments[segment].p1.vy * w) / 256;
    next->vz = (g_ChocoboSegments[segment].p0.vz * c->laneWeight + g_ChocoboSegments[segment].p1.vz * w) / 256;
}

// Moves the camera anchor, the seventh racer, along the course behind the focused chocobo. It starts the
// animations of the props and the sounds of the course that it passes.
void ChocoboUpdateCameraAnchor(s32 followSpeed) {
    VECTOR side;
    VECTOR toRacer;
    VECTOR normal;
    VECTOR dir;
    VECTOR next;
    Chocobo* c = &g_ChocoboRacers[NUM_CHOCOBO];
    ChocoboTrackSegment* seg;
    s32 i; // Also the height of the course.
    s32 last;
    s32 id; // Also the distance to the racer.
    s32 trigger;

    seg = &g_ChocoboSegments[c->nextSegment];
    side.vx = seg->p1.vx - seg->p0.vx;
    side.vy = 0;
    side.vz = seg->p1.vz - seg->p0.vz;
    toRacer.vx = c->pos.vx - seg->p0.vx;
    toRacer.vy = 0;
    toRacer.vz = c->pos.vz - seg->p0.vz;
    OuterProduct12(&side, &toRacer, &side);
    if (side.vy >= 0) {
        c->stuckTime = 0;
        last = c->segment + 60;
        for (i = c->segment; i < last; i++) {
            id = (i + g_ChocoboSegCount) % g_ChocoboSegCount;
            seg = &g_ChocoboSegments[id];
            side.vx = seg->p1.vx - seg->p0.vx;
            side.vy = 0;
            side.vz = seg->p1.vz - seg->p0.vz;
            toRacer.vx = c->pos.vx - seg->p0.vx;
            toRacer.vy = 0;
            toRacer.vz = c->pos.vz - seg->p0.vz;
            OuterProduct12(&side, &toRacer, &side);
            if (side.vy < 0) {
                break;
            }
        }
        AdvanceLane(c, id, g_ChocoboSegCount, &next);
        dir.vx = next.vx - c->pos.vx;
        dir.vy = 0;
        dir.vz = next.vz - c->pos.vz;
        VectorNormal(&dir, &dir);
        c->targetHeading.vy = ChocoboCalcAngle(dir.vx, dir.vz);
        trigger = g_ChocoboSegments[c->segment].p1.pad;
        if (trigger) {
            ChocoboStartProp(trigger);
        }
        if (g_ChocoboPlayerRacing && (trigger = g_ChocoboSegments[c->segment].p0.pad)) {
            trigger--;
            g_AkaoCmd.opcode = g_ChocoboTrack->sounds[trigger].opcode;
            g_AkaoCmd.params[0] = g_ChocoboTrack->sounds[trigger].params[0];
            g_AkaoCmd.params[1] = g_ChocoboTrack->sounds[trigger].params[1];
            g_AkaoCmd.params[2] = g_ChocoboTrack->sounds[trigger].params[2];
            g_AkaoCmd.params[3] = g_ChocoboTrack->sounds[trigger].params[3];
            g_AkaoCmd.params[4] = g_ChocoboTrack->sounds[trigger].params[4];
            g_AkaoCmd.params[5] = g_ChocoboTrack->sounds[trigger].params[5];
            AkaoExec();
        }
    }
    if (c->heading.vy - c->targetHeading.vy > 3000) {
        c->heading.vy -= 4096;
    }
    if (c->heading.vy - c->targetHeading.vy < -3000) {
        c->heading.vy += 4096;
    }
    c->heading.vy = (c->heading.vy * 7 + c->targetHeading.vy) / 8;
    c->fraction.vx += rsin(c->heading.vy) * c->speed / 64;
    c->fraction.vz += -rcos(c->heading.vy) * c->speed / 64;
    c->pos.vx += c->fraction.vx / 4096;
    c->pos.vz += c->fraction.vz / 4096;
    c->fraction.vx &= 0x80000FFF;
    c->fraction.vz &= 0x80000FFF;
    side.vx = g_ChocoboSegments[c->nextSegment].p1.vx - g_ChocoboSegments[c->nextSegment].p0.vx;
    side.vy = g_ChocoboSegments[c->nextSegment].p1.vy - g_ChocoboSegments[c->nextSegment].p0.vy;
    side.vz = g_ChocoboSegments[c->nextSegment].p1.vz - g_ChocoboSegments[c->nextSegment].p0.vz;
    toRacer.vx = g_ChocoboSegments[c->nextSegment].p0.vx - g_ChocoboSegments[c->segment].p0.vx;
    toRacer.vy = g_ChocoboSegments[c->nextSegment].p0.vy - g_ChocoboSegments[c->segment].p0.vy;
    toRacer.vz = g_ChocoboSegments[c->nextSegment].p0.vz - g_ChocoboSegments[c->segment].p0.vz;
    OuterProduct12(&toRacer, &side, &normal);
    if (normal.vy) {
#define PLANE_HEIGHT(n) \
    (((g_ChocoboSegments[n].p0.vx - c->pos.vx) * normal.vx + (g_ChocoboSegments[n].p0.vz - c->pos.vz) * normal.vz + \
      normal.vy * g_ChocoboSegments[n].p0.vy) / \
     normal.vy)
        i = PLANE_HEIGHT(g_ChocoboRacers[g_ChocoboFocusRacer].segment);
        SmoothGround(i);
        i = PLANE_HEIGHT(c->segment);
    } else {
        i = c->pos.vy;
    }
    c->pos.vy = (c->smoothPos.vy + i) / 2;
    c->smoothPos.vy = c->pos.vy;
    if (followSpeed && g_ChocoboRaceStarted) {
        id = g_ChocoboRacers[g_ChocoboFocusRacer].segment - c->segment;
        c->speed = g_ChocoboRacers[g_ChocoboFocusRacer].speed;
        if (!g_ChocoboRacers[g_ChocoboFocusRacer].finished) {
            if (id <= 0) {
                c->speed = 0;
            } else if (id > 2) {
                c->speed += id * 150;
            }
        }
    }
}

// Starts a placed camera. A racing player always has the camera behind his bird, the event is only noted.
void ChocoboQueueEvent(s16 id, s16 racer) {
    if (g_ChocoboPlayerRacing == -1) {
        g_ChocoboEvent.type = CAMERA_CHASE;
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

// The matrix of a camera at the eye that looks at the point.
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

// Puts the anchor at the start of the ride of a new event, and turns to the winner at the finish.
void ChocoboUpdateEvent(void) {
    s32 speed;

    if (g_ChocoboEvent.type == CAMERA_RIDE) {
        switch (g_ChocoboEvent.speedMode) {
        case CAMERA_SPEED_0:
            speed = 0;
            break;
        case CAMERA_SPEED_HALF:
            speed = g_ChocoboRacers[g_ChocoboFocusRacer].speed / 2;
            break;
        case CAMERA_SPEED_SAME:
            speed = g_ChocoboRacers[g_ChocoboFocusRacer].speed;
            break;
        case CAMERA_SPEED_DOUBLE:
            speed = g_ChocoboRacers[g_ChocoboFocusRacer].speed * 2;
            break;
        }
        if (g_ChocoboEventPending) {
            ChocoboFollowRacerFrom(g_ChocoboFocusRacer, speed, g_ChocoboEvent.eye.pad);
            g_ChocoboEventPending = 0;
        }
    } else {
        ChocoboFollowRacer(g_ChocoboFocusRacer);
    }
    if ((g_ChocoboFinishTime && !g_ChocoboPlayerRacing) || (g_ChocoboPlayerRacing && g_ChocoboRacers[0].finished)) {
        g_ChocoboEvent.type = CAMERA_FINISH;
#ifndef RETAIL_JP
        g_ChocoboSnapCamera = -1;
#endif
        g_ChocoboFocusRacer = g_ChocoboFinishCameraRacer;
    }
}

void ChocoboUpdateCamera(void);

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


// Chooses the eye and the target of the camera, and the part of the course to draw.
void ChocoboUpdateCameraAndEvents(void) {
    ChocoboUpdateEvent();
    switch (g_ChocoboEvent.type) {
    case CAMERA_CHASE:
    case CAMERA_CHASE_2:
    default: {
        s32 n = g_ChocoboSegCount - 10;

        g_ChocoboFirstVisibleSegment = (ANCHOR.segment + n) % g_ChocoboSegCount;
        g_ChocoboLastVisibleSegment =
            (g_ChocoboFirstVisibleSegment + g_ChocoboSegments[ANCHOR.segment].visibleCount) % g_ChocoboSegCount;
        g_ChocoboEyeGoal.vy = CHASE.eyeHeight + g_ChocoboCameraGround;
        g_ChocoboEyeGoal.vx =
            (g_ChocoboEyeGoal.vx + ANCHOR.pos.vx - (rsin(ANCHOR.heading.vy) >> CHASE.distanceShift)) / 2;
        g_ChocoboEyeGoal.vz =
            (g_ChocoboEyeGoal.vz + ANCHOR.pos.vz - (-rcos(ANCHOR.heading.vy) >> CHASE.distanceShift)) / 2;
        g_ChocoboTargetGoal.vy = (g_ChocoboTargetGoal.vy * 3 + FOCUS.pos.vy + CHASE.targetHeight) / 4;
        g_ChocoboTargetGoal.vx = (FOCUS.pos.vx * 7 + ANCHOR.pos.vx) / 8;
        g_ChocoboTargetGoal.vz = (FOCUS.pos.vz * 7 + ANCHOR.pos.vz) / 8;
        break;
    }
    case CAMERA_FIXED:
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
    case CAMERA_RIDE: {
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
        g_ChocoboEyeGoal.vx = ANCHOR.pos.vx - (rsin(ANCHOR.heading.vy) >> CHASE.distanceShift);
        g_ChocoboEyeGoal.vz = ANCHOR.pos.vz - (-rcos(ANCHOR.heading.vy) >> CHASE.distanceShift);
        g_ChocoboTargetGoal.vx = (FOCUS.pos.vx + ANCHOR.pos.vx) / 2;
        g_ChocoboTargetGoal.vy = (FOCUS.pos.vy + ANCHOR.pos.vy) / 2 + 200;
        g_ChocoboTargetGoal.vz = (FOCUS.pos.vz + ANCHOR.pos.vz) / 2;
        break;
    }
    case CAMERA_ORBIT: {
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
    case CAMERA_FINISH: {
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

// Sets the matrices for the eye and the target; later releases move them smoothly.
void ChocoboUpdateCamera(void) {
    VECTOR pos = g_ChocoboCameraOrigin;
    MATRIX m;
    SVECTOR rot = g_ChocoboCameraRotation;
    int flag;
#ifdef RETAIL_JP
    ChocoboLookAt(&m, &g_ChocoboEyeGoal, &g_ChocoboTargetGoal);
#else

    if (g_ChocoboSnapCamera) {
        g_ChocoboEye = g_ChocoboEyeGoal;
        g_ChocoboTarget = g_ChocoboTargetGoal;
        g_ChocoboSnapCamera = 0;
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

// Starts the animation of a prop, or backwards with 128 added to the number.
void ChocoboStartProp(s16 prop) {
    if (prop > 0x80) {
        g_ChocoboTrack->props[prop - 0x80].step = -1;
    } else {
        g_ChocoboTrack->props[prop].step = 1;
    }
}

// The direction of a unit vector; x and y are in 4096ths.
inline s32 ChocoboCalcAngle(s16 x, s16 y) {
    s32 i;

    if (x >= 0x1000) {
        return 0x400;
    }
    if (x <= -0x1000) {
        return 0xC00;
    }
    i = (u16)(x + 0x1000) & 0x1FFF;
    if (y > 0) {
        return (g_ChocoboRacerData.acos[i] + 0x400) & 0xFFF;
    }
    return (g_ChocoboRacerData.acos[0x2000 - i] + 0xC00) & 0xFFF;
}

s32 ChocoboCalcAngleToPoint(SVECTOR* from, SVECTOR* to) {
    VECTOR dir;

    dir.vx = to->vx - from->vx;
    dir.vy = to->vy - from->vy;
    dir.vz = to->vz - from->vz;
    VectorNormal(&dir, &dir);
    return ChocoboCalcAngle(dir.vx, dir.vz);
}
