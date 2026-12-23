#include <game.h>
#include <libgte.h>
#include "chocobo_retail.h"

static inline void SmoothGround(s32 y) {
    g_ChocoboCameraHeight.ground = (g_ChocoboCameraHeight.ground * 7 + y) / 8;
}

static inline void AdvanceLane(Chocobo* c, s32 id, VECTOR* next) {
    s32 nextId;
    s32 w;
    s32 segment;

    nextId = (s16)(id + g_ChocoboSegCount) % g_ChocoboSegCount;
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

// Moves the camera anchor, the seventh racer, along the course behind the focused chocobo.
void ChocoboUpdateRacerAi(s32 mode) {
    VECTOR side;
    VECTOR toRacer;
    VECTOR normal;
    VECTOR dir;
    VECTOR next;
    Chocobo* c = &g_ChocoboRacers[NUM_CHOCOBO];
    ChocoboTrackSegment* seg;
    s32 i;
    s32 last;
    s32 id;
    s32 trigger;
    Chocobo* focus;

    seg = &g_ChocoboSegments[c->nextSegment];
    side.vx = seg->p1.vx - seg->p0.vx;
    side.vy = 0;
    side.vz = seg->p1.vz - seg->p0.vz;
    toRacer.vx = c->pos.vx - seg->p0.vx;
    toRacer.vy = 0;
    toRacer.vz = c->pos.vz - seg->p0.vz;
    OuterProduct12(&side, &toRacer, &side);
    if (side.vy >= 0) {
        c->reserved84 = 0;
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
        AdvanceLane(c, id, &next);
        dir.vx = next.vx - c->pos.vx;
        dir.vy = 0;
        dir.vz = next.vz - c->pos.vz;
        VectorNormal(&dir, &dir);
        c->rot.vy = ChocoboCalcAngle(dir.vx, dir.vz);
            trigger = g_ChocoboSegments[c->segment].p1.pad;
        if (trigger) {
            ChocoboSetNodeStep(trigger);
        }
        if (g_ChocoboModeFlags.playerRacing && (trigger = g_ChocoboSegments[c->segment].p0.pad)) {
            trigger--;
            g_AkaoCmd.opcode = g_ChocoboTrackHolder.track->sounds[trigger].opcode;
            g_AkaoCmd.params[0] = g_ChocoboTrackHolder.track->sounds[trigger].params[0];
            g_AkaoCmd.params[1] = g_ChocoboTrackHolder.track->sounds[trigger].params[1];
            g_AkaoCmd.params[2] = g_ChocoboTrackHolder.track->sounds[trigger].params[2];
            g_AkaoCmd.params[3] = g_ChocoboTrackHolder.track->sounds[trigger].params[3];
            g_AkaoCmd.params[4] = g_ChocoboTrackHolder.track->sounds[trigger].params[4];
            g_AkaoCmd.params[5] = g_ChocoboTrackHolder.track->sounds[trigger].params[5];
            AkaoExec();
        }
    }
    if (c->targetRot.vy - c->rot.vy > 3000) {
        c->targetRot.vy -= 4096;
    }
    if (c->targetRot.vy - c->rot.vy < -3000) {
        c->targetRot.vy += 4096;
    }
    c->targetRot.vy = (c->targetRot.vy * 7 + c->rot.vy) / 8;
    c->fraction.vx += rsin(c->targetRot.vy) * c->speed / 64;
    c->fraction.vz += -rcos(c->targetRot.vy) * c->speed / 64;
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
        i = PLANE_HEIGHT(g_ChocoboRacers[g_ChocoboPadState.focusRacer].segment);
        SmoothGround(i);
        i = PLANE_HEIGHT(c->segment);
    } else {
        i = c->pos.vy;
    }
    c->pos.vy = (c->smoothPos.vy + i) / 2;
    c->smoothPos.vy = c->pos.vy;
    if (mode && g_ChocoboModeFlags.raceStarted) {
        focus = &g_ChocoboRacers[g_ChocoboPadState.focusRacer];
        id = focus->segment - c->segment;
        c->speed = focus->speed;
        if (!focus->finished) {
            if (id <= 0) {
                c->speed = 0;
            } else if (id > 2) {
                c->speed += id * 150;
            }
        }
    }
}
