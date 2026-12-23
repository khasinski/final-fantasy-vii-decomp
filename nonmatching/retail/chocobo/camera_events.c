//! PSYQ=4.0 CC1=2.7.2 UNROLL=true
// Best version so far: 2552 of 2552 bytes, one pair of registers is swapped.
#include <game.h>
#include <libgte.h>
#include "../../../src/retail/chocobo/chocobo_retail.h"

// The seventh racer carries the camera.
typedef struct { s32 v; } ActS;
#define FRAME (*&g_ChocoboPadState.frame)
#define FOCUS_RACER (*&g_ChocoboFocus.racer)
#define RACE_ACTIVE (*&((ActS*)&g_ChocoboRaceActive)->v)
#define FIRST_SEGMENT ((ActS*)&g_ChocoboFirstVisibleSegment)->v
#define ANCHOR g_ChocoboRacers[NUM_CHOCOBO]
#define FOCUS g_ChocoboRacers[FOCUS_RACER]

void ChocoboUpdateEventSpeed(void);
void ChocoboUpdateCamera(void);

#define CP(to, from) { SVECTOR* d = &(to); SVECTOR* s = (from); d->vx = s->vx; d->vy = s->vy; d->vz = s->vz; }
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
    s32 angle;
    SVECTOR* base;
    s32 active;
    s32 height;
    SVECTOR* s;
    s32 angle0, angle1, gfirst, glast;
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

        FIRST_SEGMENT = first;
        last = (first + g_ChocoboSegments[c->segment].reserved12) % g_ChocoboSegCount;
        eye->vy = g_ChocoboChaseCameras[RACE_ACTIVE].eyeHeight + g_ChocoboCameraHeight.ground;
        g_ChocoboTrackHolder.endSegment = last;
        eye->vx = (eye->vx + c->pos.vx -
                   (rsin(c->targetRot.vy) >> g_ChocoboChaseCameras[RACE_ACTIVE].distanceShift)) /
                  2;
        z = rcos(c->targetRot.vy);
        table = g_ChocoboChaseCameras;
        eye->vz = (eye->vz + c->pos.vz - (-z >> table[RACE_ACTIVE].distanceShift)) / 2;
        target->vy = (target->vy * 3 + racers[FOCUS_RACER].pos.vy + table[RACE_ACTIVE].targetHeight) / 4;
        target->vx = (racers[FOCUS_RACER].pos.vx * 7 + c->pos.vx) / 8;
        target->vz = (racers[FOCUS_RACER].pos.vz * 7 + c->pos.vz) / 8;
        break;
    }
    case 2:
        g_ChocoboEyeGoal = g_ChocoboEventState.event.eye;
        if (g_ChocoboEventState.event.speedMode) {
            s32 n = g_ChocoboSegCount - 60;
            s32 first = (FOCUS.segment + n) % g_ChocoboSegCount;
            s32 last = (first + 120) % g_ChocoboSegCount;

            CP(g_ChocoboTargetGoal, &FOCUS.pos);
            FIRST_SEGMENT = first;
            g_ChocoboTrackHolder.endSegment = last;
        } else {
            g_ChocoboTargetGoal = g_ChocoboEventState.event.target;
            FIRST_SEGMENT = g_ChocoboEventState.event.eye.pad;
            g_ChocoboTrackHolder.endSegment = g_ChocoboEventState.event.target.pad;
        }
        break;
    case 3: {
        Chocobo* c = &ANCHOR;
        s32 segment = c->segment;
        Chocobo* focus = &g_ChocoboRacers[FOCUS_RACER];

        if (focus->segment < segment) {
            s32 n = g_ChocoboSegCount - 100;
            g_ChocoboFirstVisibleSegment = (focus->segment + n) % g_ChocoboSegCount;
            g_ChocoboTrackHolder.endSegment = segment + 10;
        } else {
            s32 n = g_ChocoboSegCount + 100;
            g_ChocoboFirstVisibleSegment = segment - 15;
            g_ChocoboTrackHolder.endSegment = (focus->segment + n) % g_ChocoboSegCount;
        }
        g_ChocoboEyeGoal.vy = ANCHOR.pos.vy + g_ChocoboEventState.event.height;
        g_ChocoboEyeGoal.vx =
            ANCHOR.pos.vx - (rsin(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[RACE_ACTIVE].distanceShift);
        g_ChocoboEyeGoal.vz =
            ANCHOR.pos.vz - (-rcos(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[RACE_ACTIVE].distanceShift);
        {
            Chocobo* focus = &FOCUS;

            g_ChocoboTargetGoal.vx = (focus->pos.vx + ANCHOR.pos.vx) / 2;
            g_ChocoboTargetGoal.vy = (focus->pos.vy + ANCHOR.pos.vy) / 2 + 200;
            g_ChocoboTargetGoal.vz = (focus->pos.vz + ANCHOR.pos.vz) / 2;
        }
        break;
    }
    case 4: {
        SVECTOR* eye = &g_ChocoboEyeGoal;
        s32 n = g_ChocoboSegCount - 60;
        s32 first = (FOCUS.segment + n) % g_ChocoboSegCount;
        s32 last = (first + 120) % g_ChocoboSegCount;

        { SVECTOR* s = (&FOCUS.pos); g_ChocoboEyeGoal.vx = s->vx; g_ChocoboEyeGoal.vy = s->vy; g_ChocoboEyeGoal.vz = s->vz; }
        FIRST_SEGMENT = first;
        g_ChocoboTrackHolder.endSegment = last;
        angle = FRAME * 16;
        eye->vy += g_ChocoboEventState.event.eye.vy + rcos(angle) / g_ChocoboEventState.event.eye.vx;
        angle = FRAME * 16;
        eye->vx -= rcos(angle) / g_ChocoboEventState.event.eye.vz;
        angle = FRAME * 16;
        eye->vz -= rsin(angle) / g_ChocoboEventState.event.eye.pad;
        CP(g_ChocoboTargetGoal, (SVECTOR*)((u8*)(base = &g_ChocoboRacers[0].pos) + FOCUS_RACER * sizeof(Chocobo)));
        break;
    }
    case 11: {
        SVECTOR* eye = &g_ChocoboEyeGoal;
        s32 value;

        g_ChocoboTrackHolder.endSegment = 70;
        CP(g_ChocoboEyeGoal, (SVECTOR*)((u8*)(base = &g_ChocoboRacers[0].pos) + FOCUS_RACER * sizeof(Chocobo)));
        g_ChocoboFirstVisibleSegment = g_ChocoboSegCount - 20;
        eye->vy += 800;
        angle = FRAME;
        eye->vx = eye->vx - rcos(angle * 16) / 6;
        angle = FRAME;
        eye->vz = eye->vz - rsin(angle * 16) / 6;
        CP(g_ChocoboTargetGoal, &FOCUS.pos);
        g_ChocoboTargetGoal.vy += 200;
        break;
    }
    }
    ChocoboUpdateCamera();
}
