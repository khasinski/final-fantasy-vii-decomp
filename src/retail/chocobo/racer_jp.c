//! PSYQ=3.3 CC1=2.7.2 UNROLL=true

#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

void ChocoboApplyItemEffect(s32 id, s32 effect) {
    Chocobo* base = g_ChocoboRacers;
    Chocobo* c = &base[id];

    switch (effect) {
    case 1:
        c->unk98 = g_ChocoboTrackHolder.track->unk4 + 20;
        break;
    case 2:
        c->unk6C += c->unk6C * 4 / 3;
        c->unk68 = c->unk6C;
        break;
    case 3:
        c->unk98 = g_ChocoboTrackHolder.track->unk4 - 20;
        break;
    case 4:
        c->unk4C = 2;
        break;
    case 5:
        c->unk9A = 0;
        break;
    case 6:
        c->unk64 = 100;
        c->unk52 = 0;
        c->unk6 = 3;
        break;
    case 7:
        c->unk9C = -1;
        break;
    case 8:
        c->unk6C /= 2;
        c->unk68 = c->unk6C;
        break;
    case 9:
        c->unk86 &= 2;
        break;
    case 10:
        c->unk86 &= 1;
        break;
    case 11:
        c->unkA0 = -1;
        if (rand() & 1) {
            c->unk6C /= 2;
        }
        break;
    case 12:
        c->unkA2 = -1;
        break;
    case 13:
        c->unk52 = 3;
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
        keys[i] = c->unk0;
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

    if (g_ChocoboTrackHolder.unk10 != id) {
        g_ChocoboTrackHolder.unk10 = id;
        c = &g_ChocoboRacers[6];
        *c = g_ChocoboRacers[id];
        c->unk7C = 0x7F;
        w = 0x81;
        c->unk10 = (g_ChocoboSegments[c->unk0].p0.vx * c->unk7C + g_ChocoboSegments[c->unk0].p1.vx * w) / 256;
        c->unk12 = (g_ChocoboSegments[c->unk0].p0.vy * c->unk7C + g_ChocoboSegments[c->unk0].p1.vy * w) / 256;
        c->unk14 = (g_ChocoboSegments[c->unk0].p0.vz * c->unk7C + g_ChocoboSegments[c->unk0].p1.vz * w) / 256;
        c->unk28 = (g_ChocoboSegments[c->unk2].p0.vx * c->unk7C + g_ChocoboSegments[c->unk2].p1.vx * w) / 256;
        c->unk2A = (g_ChocoboSegments[c->unk2].p0.vy * c->unk7C + g_ChocoboSegments[c->unk2].p1.vy * w) / 256;
        c->unk2C = (g_ChocoboSegments[c->unk2].p0.vz * c->unk7C + g_ChocoboSegments[c->unk2].p1.vz * w) / 256;
        dir.vx = c->unk28 - c->unk10;
        dir.vy = 0;
        dir.vz = c->unk2C - c->unk14;
        VectorNormal(&dir, &dir);
        c->unk3A = ChocoboCalcAngle(dir.vx, dir.vz);
    }
}

void ChocoboSelectRacerAtSegment(s32 chocoboId, s32 speed, s32 seg) {
    VECTOR dir;
    Chocobo* c;
    s32 next;
    s32 w;

    g_ChocoboTrackHolder.unk10 = chocoboId;
    c = &g_ChocoboRacers[NUM_CHOCOBO];
    *c = g_ChocoboRacers[chocoboId];
    next = (seg + 1 + g_ChocoboSegCount) % g_ChocoboSegCount;
    c->unk7C = 0x7F;
    w = 0x81;
    c->unk0 = seg;
    c->speed = speed;
    c->unk2 = next;
    c->unk10 = (g_ChocoboSegments[seg].p0.vx * c->unk7C + g_ChocoboSegments[seg].p1.vx * w) / 256;
    c->unk12 = (g_ChocoboSegments[seg].p0.vy * c->unk7C + g_ChocoboSegments[seg].p1.vy * w) / 256;
    c->unk14 = (g_ChocoboSegments[seg].p0.vz * c->unk7C + g_ChocoboSegments[seg].p1.vz * w) / 256;
    c->unk28 = (g_ChocoboSegments[next].p0.vx * c->unk7C + g_ChocoboSegments[next].p1.vx * w) / 256;
    c->unk2A = (g_ChocoboSegments[next].p0.vy * c->unk7C + g_ChocoboSegments[next].p1.vy * w) / 256;
    c->unk2C = (g_ChocoboSegments[next].p0.vz * c->unk7C + g_ChocoboSegments[next].p1.vz * w) / 256;
    dir.vx = c->unk28 - c->unk10;
    dir.vy = 0;
    dir.vz = c->unk2C - c->unk14;
    VectorNormal(&dir, &dir);
    c->unk3A = ChocoboCalcAngle(dir.vx, dir.vz);
}
