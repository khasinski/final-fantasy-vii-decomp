//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true
// USA 0x800A34A8, 4156 bytes. Same size as the original; open: the register order of two addresses, the
// position of the load of the course speed and the order of the stores for the special rival.
#ifndef RETAIL_JP
#include <game.h>
#include <libgte.h>
#include "../../../src/retail/chocobo/chocobo_retail.h"

// The first letters of a rival's name come from the table. Each name occurs once.
#define NUM_NAMES 43

#define SET_LIGHT_CHANNEL(channel, value)                \
    {                                                    \
        g_ChocoboLight[(channel) * 2] = (value);         \
        g_ChocoboLight[(channel) * 2 + 1] = (value) >> 8;\
    }
#define SET_MOUNT_LIGHT(red, green, blue)                \
    SET_LIGHT_CHANNEL(0, red)                            \
    SET_LIGHT_CHANNEL(1, green)                          \
    SET_LIGHT_CHANNEL(2, blue)                           \
    g_ChocoboLight[6] = 1

extern s32 g_ChocoboClassDelay;
void ChocoboSetupRacers(void) {
    VECTOR dir;
    s32 ids[NUM_NAMES];
    SVECTOR pos;
    SVECTOR next;
    SVECTOR unused;
    Chocobo* c;
    FieldModel* model;
    u8* stats;
    s16 i;
    s32 lane, w;

    for (i = 0; i < NUM_CHOCOBO; i++) {
        c = &g_ChocoboRacers[i];
        c->laneWeight = i * 224 / 6 + 16;
    }
    for (i = 0; i < 40; i++) {
        s32 a = rand() % NUM_CHOCOBO;
        s32 b = rand() % NUM_CHOCOBO;
        Chocobo* first = &g_ChocoboRacers[a];
        Chocobo* second = &g_ChocoboRacers[b];
        s32 lane = first->laneWeight;

        first->laneWeight = second->laneWeight;
        second->laneWeight = lane;
    }
    stats = &Savemap.memory_bank_3[10];
    for (i = 0; i < NUM_CHOCOBO; i++) {
        c = &g_ChocoboRacers[i];
        if (g_ChocoboModeFlags.playerRacing && i == 0) {
            s32 stamina;

            c->topSpeed = stats[0] + (stats[1] << 8);
            c->runSpeed = stats[2] + (stats[3] << 8);
            c->acceleration = stats[4];
            c->cooperation = stats[5];
            c->movementMode = rand() % 4;
            stamina = stats[16] + (stats[17] << 8);
            c->manualControl = 1;
            c->stamina = c->maxStamina = stamina;
            c->effectMode = stats[8];
            c->reserved5C = c->intelligence / 10;
            switch (stats[7]) {
            case 1:
                c->abilityFlags = 1;
                break;
            case 2:
                c->abilityFlags = 2;
                break;
            case 3:
            case 4:
                c->abilityFlags = 0;
                break;
            default:
                c->abilityFlags = 3;
                break;
            }
            c->intelligence = Savemap.memory_bank_3[16];
        } else {
            s32 stamina;

            c->topSpeed = g_ChocoboClassSpeeds[Savemap.memory_bank_3[23]].dash + rand() % g_ChocoboClassSpeeds[Savemap.memory_bank_3[23]].dashRange;
            c->runSpeed = g_ChocoboClassSpeeds[Savemap.memory_bank_3[23]].run + rand() % g_ChocoboClassSpeeds[Savemap.memory_bank_3[23]].runRange;
            c->acceleration = 50;
            c->cooperation = 100;
            c->movementMode = rand() % 4;
            stamina = g_ChocoboClassSpeeds[Savemap.memory_bank_3[23]].dash + rand() % 300;
            c->manualControl = 1;
            c->stamina = c->maxStamina = stamina;
            c->effectMode = (rand() & 7) ? 0 : 2;
            c->abilityFlags = 3;
            c->reserved5C = c->intelligence / 10;
            c->intelligence = (rand() & 1) * 50 + 50;
        }
        if (c->intelligence < 40) {
            c->speedMode = 3;
            c->reserved66 = (40 - c->intelligence) / 10;
        } else if (c->intelligence < 60) {
            c->speedMode = 2;
            c->reserved66 = (60 - c->intelligence) / 5;
        } else if (c->intelligence < 80) {
            c->speedMode = 1;
            c->reserved66 = (80 - c->intelligence) / 5;
        } else {
            c->speedMode = 0;
            c->reserved66 = (110 - c->intelligence) / 5;
        }
        c->reserved5C = c->intelligence / 8;
        c->speed = c->runSpeed / 2;
        c->speedTarget = g_ChocoboTrackHolder.track->baseSpeed;
        c->rank = i;
        c->reserved84 = 0;
        c->slowStart = 0;
        c->reserved9E = 0;
        c->effect7 = 0;
        c->effect12 = 0;
        lane = c->laneWeight;
        c->reserved96 = lane;
        c->reserved4E = c->runSpeed;
        c->segment = 10;
        c->nextSegment = 11;
        c->accelDelay = -1;
        w = 256 - lane;
        c->pos.vx = (g_ChocoboSegments[c->segment].p0.vx * c->laneWeight + g_ChocoboSegments[c->segment].p1.vx * w) / 256;
        c->pos.vy = (g_ChocoboSegments[c->segment].p0.vy * c->laneWeight + g_ChocoboSegments[c->segment].p1.vy * w) / 256;
        c->pos.vz = (g_ChocoboSegments[c->segment].p0.vz * c->laneWeight + g_ChocoboSegments[c->segment].p1.vz * w) / 256;
        c->prevPos.vx = c->pos.vx;
        c->prevPos.vy = c->pos.vy;
        c->prevPos.vz = c->pos.vz;
        c->next.vx = (g_ChocoboSegments[c->nextSegment].p0.vx * c->laneWeight + g_ChocoboSegments[c->nextSegment].p1.vx * w) / 256;
        c->next.vy = (g_ChocoboSegments[c->nextSegment].p0.vy * c->laneWeight + g_ChocoboSegments[c->nextSegment].p1.vy * w) / 256;
        c->next.vz = (g_ChocoboSegments[c->nextSegment].p0.vz * c->laneWeight + g_ChocoboSegments[c->nextSegment].p1.vz * w) / 256;
        c->targetRot.vx = 0;
        c->targetRot.vy = 0;
        c->targetRot.vz = 0;
        c->rot.vx = 0;
        c->rot.vy = 0;
        c->rot.vz = 0;
        c->targetRot.vy = ChocoboCalcAngleToPoint(&g_ChocoboSegments[10].p0, &g_ChocoboSegments[11].p0);
        c->finishPlace = 0;
        c->animationTime = 0;
        c->finished = 0;
        c->animation = 0;
        c->reserved76 = c->speed / g_ChocoboClassDelay;
        dir.vx = c->next.vx - c->pos.vx;
        dir.vy = c->next.vy - c->pos.vy;
        dir.vz = c->next.vz - c->pos.vz;
        VectorNormal(&dir, &dir);
        c->targetRot.vy = c->rot.vy = ChocoboCalcAngle(dir.vx, dir.vz);
    }

    if (Savemap.memory_bank_3[CHOCOBO_SPECIAL_RIVAL]) {
        // Teioh starts as a slightly better copy of the player's bird.
        pos = g_ChocoboRacers[1].pos;
        next = g_ChocoboRacers[1].next;
        g_ChocoboRacers[1] = g_ChocoboRacers[0];
        g_ChocoboRacers[1].pos = pos;
        g_ChocoboRacers[1].prevPos = pos;
        g_ChocoboRacers[1].next = next;
        g_ChocoboRacers[1].maxStamina += g_ChocoboRacers[1].maxStamina / 4;
        g_ChocoboRacers[1].stamina += g_ChocoboRacers[1].stamina / 4;
        g_ChocoboRacers[1].movementMode = 3;
        g_ChocoboRacers[1].acceleration = 100;
        g_ChocoboRacers[1].intelligence = 100;
        g_ChocoboRacers[1].riderModel = 2;
        g_ChocoboRacers[1].abilityFlags = 0;
        g_ChocoboRacers[1].riderModel = 9;
        g_ChocoboRacers[1].mountModel = 1;
        g_ChocoboRacers[1].runSpeed += g_ChocoboRacers[1].runSpeed / 10;
        g_ChocoboRacers[1].topSpeed += g_ChocoboRacers[1].topSpeed / 10;
    }

    {
    s32 j;

    for (j = 0; j < NUM_NAMES; j++) {
        ids[j] = j;
    }
    for (j = 0; j < 200; j++) {
        s32 a = rand() % NUM_NAMES;
        s32 b = rand() % NUM_NAMES;
        s32 id = ids[a];

        ids[a] = ids[b];
        ids[b] = id;
    }
    }
    for (i = 0; i < NUM_CHOCOBO; i++) {
        if (Savemap.memory_bank_3[CHOCOBO_SPECIAL_RIVAL] && i == 1) {
            s32 j;

            for (j = 0; j < 7; j++) {
                g_ChocoboRacers[i].name[j] = g_ChocoboTeiohName[j];
            }
        } else {
            u8* name = g_ChocoboRacerData.names[ids[i]];
            s32 j;

            for (j = 0; j < 6; j++) {
                g_ChocoboRacers[i].name[j] = *name++;
            }
            g_ChocoboRacers[i].name[6] = 0xFF;
            if (g_ChocoboModeFlags.playerRacing && i != 0) {
                ChocoboApplyItemEffect(i, 0);
                ChocoboApplyItemEffect(i, 0);
            }
        }
    }
    if (g_ChocoboModeFlags.playerRacing) {
        g_ChocoboRacers[0].name[6] = 0xFF;
        *(s32*)&g_ChocoboRacers[0].name[0] = *(s32*)&Savemap.memory_bank_3[0];
        *(s16*)&g_ChocoboRacers[0].name[4] = *(s16*)&Savemap.memory_bank_3[4];
    }

    // The colour of the rider shows the character of the bird.
    for (i = 0; i < NUM_CHOCOBO; i++) {
        c = &g_ChocoboRacers[i];
        model = &g_ChocoboModelTable.data->models[c->riderModel];
        if (Savemap.memory_bank_3[CHOCOBO_SPECIAL_RIVAL] && i == 1) {
            continue;
        }
        if (g_ChocoboModeFlags.playerRacing && i == 0) {
            continue;
        }
        switch (c->movementMode) {
        case 0:
            SET_MOUNT_LIGHT(0, 0, 0);
            break;
        case 1:
            SET_MOUNT_LIGHT(64, 64, 0);
            break;
        case 2:
            SET_MOUNT_LIGHT(64, 16, 0);
            break;
        case 3:
            SET_MOUNT_LIGHT(0, 16, 64);
            break;
        }
        g_KawaiBufferIndex[0] = 0;
        KawaiLightModel(model, g_ChocoboLight);
        g_KawaiBufferIndex[0] = 1;
        KawaiLightModel(model, g_ChocoboLight);
    }
}
#undef SET_LIGHT_CHANNEL
#undef SET_MOUNT_LIGHT
#endif
