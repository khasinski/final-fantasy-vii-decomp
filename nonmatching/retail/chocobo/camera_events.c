//! PSYQ=4.0 CC1=2.7.2 UNROLL=true
// Best version so far: 2552 of 2552 bytes, about 40 instructions differ in registers and order.
#include <game.h>
#include <libgte.h>
#include "../../../src/retail/chocobo/chocobo_retail.h"

extern struct { s32 v; } g_xAct;
extern struct { s32 v; } g_xFrame;
extern struct { s32 v; } g_xFocus;
// The seventh racer carries the camera.
#define ANCHOR g_ChocoboRacers[NUM_CHOCOBO]
#define FOCUS g_ChocoboRacers[g_xFocus.v]

void ChocoboUpdateEventSpeed(void);
void ChocoboUpdateCamera(void);

#define COPY_POSITION(to, from) \
    {                           \
        SVECTOR* d = &(to);     \
        SVECTOR* s = &(from);   \
        d->vx = s->vx;          \
        d->vy = s->vy;          \
        d->vz = s->vz;          \
    }

// Chooses the eye and the target of the camera, and the part of the course to draw.
void ChocoboUpdateCameraAndEvents(void) {
    MATRIX unusedMatrix;
    SVECTOR unusedRotation;

    ChocoboUpdateEventSpeed();
    switch ((s8)(g_ChocoboEventState.event.type + 1)) {
    case 0:
    case 1:
    default: {
        Chocobo* c = &ANCHOR;
        Chocobo* racers = g_ChocoboRacers;
        SVECTOR* eye = &g_ChocoboEyeGoal;
        SVECTOR* target = &g_ChocoboTargetGoal;
        ChocoboChaseCamera* chase;
        ChocoboChaseCamera* table;
        s32 n = g_ChocoboSegCount - 10;
        s32 first = (c->segment + n) % g_ChocoboSegCount;
        s32 last;
        s32 z;

        g_ChocoboFirstVisibleSegment = first;
        last = (first + g_ChocoboSegments[c->segment].visibleCount) % g_ChocoboSegCount;
        eye->vy = g_ChocoboChaseCameras[g_xAct.v].eyeHeight + g_ChocoboCameraHeight.ground;
        g_ChocoboTrackHolder.endSegment = last;
        eye->vx = (eye->vx + c->pos.vx -
                   (rsin(c->targetRot.vy) >> g_ChocoboChaseCameras[g_xAct.v].distanceShift)) /
                  2;
        z = -rcos(c->targetRot.vy);
        table = g_ChocoboChaseCameras;
        chase = &table[g_xAct.v];
        eye->vz = (eye->vz + c->pos.vz - (z >> chase->distanceShift)) / 2;
        target->vy = (target->vy * 3 + racers[g_xFocus.v].pos.vy + chase->targetHeight) / 4;
        target->vx = (racers[g_xFocus.v].pos.vx * 7 + c->pos.vx) / 8;
        target->vz = (racers[g_xFocus.v].pos.vz * 7 + c->pos.vz) / 8;
        break;
    }
    case 2:
        g_ChocoboEyeGoal = g_ChocoboEventState.event.eye;
        if (g_ChocoboEventState.event.speedMode) {
            s32 n = g_ChocoboSegCount - 60;
            s32 first = (FOCUS.segment + n) % g_ChocoboSegCount;
            s32 last = (first + 120) % g_ChocoboSegCount;

            COPY_POSITION(g_ChocoboTargetGoal, FOCUS.pos);
            g_ChocoboFirstVisibleSegment = first;
            g_ChocoboTrackHolder.endSegment = last;
        } else {
            g_ChocoboTargetGoal = g_ChocoboEventState.event.target;
            g_ChocoboFirstVisibleSegment = g_ChocoboEventState.event.eye.pad;
            g_ChocoboTrackHolder.endSegment = g_ChocoboEventState.event.target.pad;
        }
        break;
    case 3: {
        Chocobo* c = &ANCHOR;
        Chocobo* racers;
        Chocobo* focus = &g_ChocoboRacers[g_xFocus.v];

        if (focus->segment < c->segment) {
            s32 n = g_ChocoboSegCount - 100;
            g_ChocoboFirstVisibleSegment = (focus->segment + n) % g_ChocoboSegCount;
            g_ChocoboTrackHolder.endSegment = c->segment + 10;
        } else {
            s32 n = g_ChocoboSegCount + 100;
            g_ChocoboFirstVisibleSegment = c->segment - 15;
            g_ChocoboTrackHolder.endSegment = (focus->segment + n) % g_ChocoboSegCount;
        }
        g_ChocoboEyeGoal.vy = ANCHOR.pos.vy + g_ChocoboEventState.event.height;
        g_ChocoboEyeGoal.vx =
            ANCHOR.pos.vx - (rsin(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[g_xAct.v].distanceShift);
        g_ChocoboEyeGoal.vz =
            ANCHOR.pos.vz - (-rcos(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[g_xAct.v].distanceShift);
        g_ChocoboTargetGoal.vx = ((racers = &FOCUS)->pos.vx + ANCHOR.pos.vx) / 2;
        g_ChocoboTargetGoal.vy = (racers->pos.vy + ANCHOR.pos.vy) / 2 + 200;
        g_ChocoboTargetGoal.vz = (racers->pos.vz + ANCHOR.pos.vz) / 2;
        break;
    }
    case 4: {
        SVECTOR* eye = &g_ChocoboEyeGoal;
        s32 n = g_ChocoboSegCount - 60;
        s32 first = (FOCUS.segment + n) % g_ChocoboSegCount;
        s32 last = (first + 120) % g_ChocoboSegCount;

        { SVECTOR* d = &g_ChocoboEyeGoal;SVECTOR* s = &FOCUS.pos; d->vx = s->vx; d->vy = s->vy; d->vz = s->vz; }
        g_ChocoboFirstVisibleSegment = first;
        g_ChocoboTrackHolder.endSegment = last;
        // The eye of the event holds the divisors of the circle here.
        eye->vy += g_ChocoboEventState.event.eye.vy +
                   rcos(g_xFrame.v * 16) / g_ChocoboEventState.event.eye.vx;
        eye->vx -= rcos(g_xFrame.v * 16) / g_ChocoboEventState.event.eye.vz;
        eye->vz -= rsin(g_xFrame.v * 16) / g_ChocoboEventState.event.eye.pad;
        COPY_POSITION(g_ChocoboTargetGoal, FOCUS.pos);
        break;
    }
    case 11: {
        SVECTOR* eye = &g_ChocoboEyeGoal;

        g_ChocoboTrackHolder.endSegment = 70;
        { SVECTOR* d = &g_ChocoboEyeGoal;SVECTOR* s = &FOCUS.pos; d->vx = s->vx; d->vy = s->vy; d->vz = s->vz; }
        g_ChocoboFirstVisibleSegment = g_ChocoboSegCount - 20;
        eye->vy += 800;
        eye->vx -= rcos(g_xFrame.v * 16) / 6;
        eye->vz -= rsin(g_xFrame.v * 16) / 6;
        COPY_POSITION(g_ChocoboTargetGoal, FOCUS.pos);
        g_ChocoboTargetGoal.vy += 200;
        break;
    }
    }
    ChocoboUpdateCamera();
}
