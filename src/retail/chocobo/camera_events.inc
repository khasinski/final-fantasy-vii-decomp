#include <game.h>
#include <libgte.h>
#include "chocobo_retail.h"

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

void ChocoboUpdateEventSpeed(void);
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
