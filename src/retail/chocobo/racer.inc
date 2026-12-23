#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

void ChocoboApplyItemEffect(s32 id, s32 effect) {
    Chocobo* base = g_ChocoboRacers;
    Chocobo* c = &base[id];

    switch (effect) {
    case 1:
        c->speedTarget = g_ChocoboTrackHolder.track->baseSpeed + 20;
        break;
    case 2:
        c->maxStamina += c->maxStamina * 4 / 3;
        c->stamina = c->maxStamina;
        break;
    case 3:
        c->speedTarget = g_ChocoboTrackHolder.track->baseSpeed - 20;
        break;
    case 4:
        c->effectMode = 2;
        break;
    case 5:
        c->accelDelay = 0;
        break;
    case 6:
        c->intelligence = 100;
        c->speedMode = 0;
        c->movementMode = 3;
        break;
    case 7:
        c->effect7 = -1;
        break;
    case 8:
        c->maxStamina /= 2;
        c->stamina = c->maxStamina;
        break;
    case 9:
        c->abilityFlags &= 2;
        break;
    case 10:
        c->abilityFlags &= 1;
        break;
    case 11:
        c->slowStart = -1;
        if (rand() & 1) {
            c->maxStamina /= 2;
        }
        break;
    case 12:
        c->effect12 = -1;
        break;
    case 13:
        c->speedMode = 3;
        break;
    }
}

void ChocoboUpdateRanking(void) {
    s32 keys[NUM_CHOCOBO];
    s32 ids[16];
    s32 i;
    s32 j;
    s32 tmp;
    Chocobo* c;

    for (i = 0; i < NUM_CHOCOBO; i++) {
        c = &g_ChocoboRacers[i];
        keys[i] = c->segment;
        ids[i] = i;
    }
    for (i = 0; i < NUM_CHOCOBO; i++) {
        for (j = i; j < NUM_CHOCOBO; j++) {
            if (keys[i] < keys[j]) {
                tmp = keys[i];
                keys[i] = keys[j];
                keys[j] = tmp;
                tmp = ids[i];
                ids[i] = ids[j];
                ids[j] = tmp;
            }
        }
    }
    for (i = 0; i < NUM_CHOCOBO; i++) {
        g_ChocoboRacers[ids[i]].rank = i;
    }
    g_ChocoboLastRacerId = ids[NUM_CHOCOBO - 1];
    for (i = 0; i < NUM_CHOCOBO; i++) {
        ChocoboUpdateRacer(i);
    }
    if (g_ChocoboModeFlags.playerRacing) {
        ChocoboUpdateRacerAi(1);
    } else {
        ChocoboUpdateRacerAi(0);
    }
}

void ChocoboSelectRacer(s32 id) {
    VECTOR dir;
    Chocobo* c;
    s32 w;

    if (g_ChocoboTrackHolder.selectedRacer != id) {
        g_ChocoboTrackHolder.selectedRacer = id;
        c = &g_ChocoboRacers[6];
        *c = g_ChocoboRacers[id];
        c->laneWeight = 0x7F;
        w = 0x81;
        c->pos.vx = (g_ChocoboSegments[c->segment].p0.vx * c->laneWeight + g_ChocoboSegments[c->segment].p1.vx * w) / 256;
        c->pos.vy = (g_ChocoboSegments[c->segment].p0.vy * c->laneWeight + g_ChocoboSegments[c->segment].p1.vy * w) / 256;
        c->pos.vz = (g_ChocoboSegments[c->segment].p0.vz * c->laneWeight + g_ChocoboSegments[c->segment].p1.vz * w) / 256;
        c->next.vx = (g_ChocoboSegments[c->nextSegment].p0.vx * c->laneWeight + g_ChocoboSegments[c->nextSegment].p1.vx * w) / 256;
        c->next.vy = (g_ChocoboSegments[c->nextSegment].p0.vy * c->laneWeight + g_ChocoboSegments[c->nextSegment].p1.vy * w) / 256;
        c->next.vz = (g_ChocoboSegments[c->nextSegment].p0.vz * c->laneWeight + g_ChocoboSegments[c->nextSegment].p1.vz * w) / 256;
        dir.vx = c->next.vx - c->pos.vx;
        dir.vy = 0;
        dir.vz = c->next.vz - c->pos.vz;
        VectorNormal(&dir, &dir);
        c->rot.vy = ChocoboCalcAngle(dir.vx, dir.vz);
    }
}

void ChocoboSelectRacerAtSegment(s32 chocoboId, s32 speed, s32 seg) {
    VECTOR dir;
    Chocobo* c;
    s32 next;
    s32 w;

    g_ChocoboTrackHolder.selectedRacer = chocoboId;
    c = &g_ChocoboRacers[NUM_CHOCOBO];
    *c = g_ChocoboRacers[chocoboId];
    next = (seg + 1 + g_ChocoboSegCount) % g_ChocoboSegCount;
    c->laneWeight = 0x7F;
    w = 0x81;
    c->segment = seg;
    c->speed = speed;
    c->nextSegment = next;
    c->pos.vx = (g_ChocoboSegments[seg].p0.vx * c->laneWeight + g_ChocoboSegments[seg].p1.vx * w) / 256;
    c->pos.vy = (g_ChocoboSegments[seg].p0.vy * c->laneWeight + g_ChocoboSegments[seg].p1.vy * w) / 256;
    c->pos.vz = (g_ChocoboSegments[seg].p0.vz * c->laneWeight + g_ChocoboSegments[seg].p1.vz * w) / 256;
    c->next.vx = (g_ChocoboSegments[next].p0.vx * c->laneWeight + g_ChocoboSegments[next].p1.vx * w) / 256;
    c->next.vy = (g_ChocoboSegments[next].p0.vy * c->laneWeight + g_ChocoboSegments[next].p1.vy * w) / 256;
    c->next.vz = (g_ChocoboSegments[next].p0.vz * c->laneWeight + g_ChocoboSegments[next].p1.vz * w) / 256;
    dir.vx = c->next.vx - c->pos.vx;
    dir.vy = 0;
    dir.vz = c->next.vz - c->pos.vz;
    VectorNormal(&dir, &dir);
    c->rot.vy = ChocoboCalcAngle(dir.vx, dir.vz);
}
