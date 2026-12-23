//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true
#include <game.h>
#include <libgte.h>
#include "../../../src/retail/chocobo/chocobo_retail.h"
// Matches in USA with temporary names of the plain variables.
#undef g_ChocoboSegCount
#undef g_ChocoboSegments
#define g_ChocoboSegCount pSegCount
#define g_ChocoboSegments pSegments
extern s32 pSegCount, pFrame, pFocus, pLast, pGround;
extern ChocoboTrackSegment* pSegments;
extern ChocoboTrackEvent pEvent;

// The seventh racer carries the camera.
#define ANCHOR g_ChocoboRacers[NUM_CHOCOBO]
#define FOCUS g_ChocoboRacers[pFocus]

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
    ChocoboUpdateEventSpeed();
    switch ((s8)(pEvent.type + 1)) {
    case 0:
    case 1:
    default: {
        s32 n = g_ChocoboSegCount - 10;

        g_ChocoboFirstVisibleSegment = (ANCHOR.segment + n) % g_ChocoboSegCount;
        pLast = (g_ChocoboFirstVisibleSegment + g_ChocoboSegments[ANCHOR.segment].reserved12) % g_ChocoboSegCount;
        g_ChocoboEyeGoal.vy = g_ChocoboChaseCameras[g_ChocoboRaceActive].eyeHeight + pGround;
        g_ChocoboEyeGoal.vx = (g_ChocoboEyeGoal.vx + ANCHOR.pos.vx - (rsin(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[g_ChocoboRaceActive].distanceShift)) / 2;
        g_ChocoboEyeGoal.vz = (g_ChocoboEyeGoal.vz + ANCHOR.pos.vz - (-rcos(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[g_ChocoboRaceActive].distanceShift)) / 2;
        g_ChocoboTargetGoal.vy = (g_ChocoboTargetGoal.vy * 3 + FOCUS.pos.vy + g_ChocoboChaseCameras[g_ChocoboRaceActive].targetHeight) / 4;
        g_ChocoboTargetGoal.vx = (FOCUS.pos.vx * 7 + ANCHOR.pos.vx) / 8;
        g_ChocoboTargetGoal.vz = (FOCUS.pos.vz * 7 + ANCHOR.pos.vz) / 8;
        break;
    }
    case 2:
        g_ChocoboEyeGoal = pEvent.eye;
        if (pEvent.speedMode) {
            s32 n = g_ChocoboSegCount - 60;
            g_ChocoboFirstVisibleSegment = (FOCUS.segment + n) % g_ChocoboSegCount;
            pLast = (g_ChocoboFirstVisibleSegment + 120) % g_ChocoboSegCount;
            COPY_POSITION(g_ChocoboTargetGoal, FOCUS.pos);
        } else {
            g_ChocoboTargetGoal = pEvent.target;
            g_ChocoboFirstVisibleSegment = pEvent.eye.pad;
            pLast = pEvent.target.pad;
        }
        break;
    case 3:
        {
        s32 segment = ANCHOR.segment;

        if (FOCUS.segment < segment) {
            s32 n = g_ChocoboSegCount - 100;
            g_ChocoboFirstVisibleSegment = (FOCUS.segment + n) % g_ChocoboSegCount;
            pLast = segment + 10;
        } else {
            s32 n = g_ChocoboSegCount + 100;
            g_ChocoboFirstVisibleSegment = segment - 15;
            pLast = (FOCUS.segment + n) % g_ChocoboSegCount;
        }
        }
        g_ChocoboEyeGoal.vy = ANCHOR.pos.vy + pEvent.height;
        g_ChocoboEyeGoal.vx = ANCHOR.pos.vx - (rsin(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[g_ChocoboRaceActive].distanceShift);
        g_ChocoboEyeGoal.vz = ANCHOR.pos.vz - (-rcos(ANCHOR.targetRot.vy) >> g_ChocoboChaseCameras[g_ChocoboRaceActive].distanceShift);
        g_ChocoboTargetGoal.vx = (FOCUS.pos.vx + ANCHOR.pos.vx) / 2;
        g_ChocoboTargetGoal.vy = (FOCUS.pos.vy + ANCHOR.pos.vy) / 2 + 200;
        g_ChocoboTargetGoal.vz = (FOCUS.pos.vz + ANCHOR.pos.vz) / 2;
        break;
    case 4: {
        s32 n = g_ChocoboSegCount - 60;
        g_ChocoboFirstVisibleSegment = (FOCUS.segment + n) % g_ChocoboSegCount;
        pLast = (g_ChocoboFirstVisibleSegment + 120) % g_ChocoboSegCount;
        COPY_POSITION(g_ChocoboEyeGoal, FOCUS.pos);
        // The eye of the event holds the divisors of the circle here.
        g_ChocoboEyeGoal.vy += pEvent.eye.vy + rcos(pFrame * 16) / pEvent.eye.vx;
        g_ChocoboEyeGoal.vx -= rcos(pFrame * 16) / pEvent.eye.vz;
        g_ChocoboEyeGoal.vz -= rsin(pFrame * 16) / pEvent.eye.pad;
        COPY_POSITION(g_ChocoboTargetGoal, FOCUS.pos);
        break;
    }
    case 11: {
        s32 angle;
        SVECTOR* s; SVECTOR* d; SVECTOR* base;

        pLast = 70;
        COPY_POSITION(g_ChocoboEyeGoal, *((SVECTOR*)((u8*)(base = &g_ChocoboRacers[0].pos) + pFocus * sizeof(Chocobo))));
        g_ChocoboFirstVisibleSegment = g_ChocoboSegCount - 20;
        g_ChocoboEyeGoal.vy += 800;
        angle = pFrame;
        g_ChocoboEyeGoal.vx -= rcos(angle * 16) / 6;
        angle = pFrame;
        g_ChocoboEyeGoal.vz -= rsin(angle * 16) / 6;
        COPY_POSITION(g_ChocoboTargetGoal, *((SVECTOR*)((u8*)(base = &g_ChocoboRacers[0].pos) + pFocus * sizeof(Chocobo))));
        g_ChocoboTargetGoal.vy += 200;
        break;
    }
    }
    ChocoboUpdateCamera();
}
