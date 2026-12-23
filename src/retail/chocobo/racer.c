//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

#define MIDDLE_LANE 0x7F

// A value between the two sides of a segment; the lane is the share of the first side, 256 is all of it.
#define LANE(segment, axis, other) \
    ((g_ChocoboSegments[segment].p0.axis * c->laneWeight + g_ChocoboSegments[segment].p1.axis * (other)) / 256)

// Changes the abilities of a racer. In the first Japanese version the effect comes with the name of a rival; the
// later ones always pass 0, which does nothing.
void ChocoboApplyNameEffect(s32 id, s32 effect) {
    Chocobo* base = g_ChocoboRacers;
    Chocobo* c = &base[id];

    switch (effect) {
    case 1:
        c->spurtSegment = g_ChocoboTrack->spurtSegment + 20;
        break;
    case 2:
        c->maxStamina += c->maxStamina * 4 / 3;
        c->stamina = c->maxStamina;
        break;
    case 3:
        c->spurtSegment = g_ChocoboTrack->spurtSegment - 20;
        break;
    case 4:
        c->personality = PERSONALITY_WILD;
        break;
    case 5:
        c->canSpurt = 0;
        break;
    case 6:
        c->intelligence = 100;
        c->racingLine = 0;
        c->raceStyle = RACE_STYLE_SPURT;
        break;
    case 7:
        c->unusedEffect = -1;
        break;
    case 8:
        c->maxStamina /= 2;
        c->stamina = c->maxStamina;
        break;
    case 9:
        c->slowSurfaces &= SURFACE_ROUGH; // Not slowed by water any more.
        break;
    case 10:
        c->slowSurfaces &= SURFACE_WATER; // Not slowed by rough ground any more.
        break;
    case 11:
        c->fastStart = -1;
        if (rand() & 1) {
            c->maxStamina /= 2;
        }
        break;
    case 12:
        c->steadySpeed = -1;
        break;
    case 13:
        c->racingLine = 3;
        break;
    }
}

// The field variables of the player's bird from CHOCOBO_VAR_TOP_SPEED on.
#define STAT(name) (&stats[CHOCOBO_VAR_##name - CHOCOBO_VAR_TOP_SPEED])
#define CLASS_SPEED g_ChocoboClassSpeeds[Savemap.memory_bank_3[CHOCOBO_VAR_CLASS]]

#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
// A Japanese name is put together from two entries of the same kind.
#define TWO_PART_NAMES
#define TEIOH_LENGTH 8
#else
#define TEIOH_LENGTH 7
// The number of names that the rivals draw from. Each one occurs once in a race.
#if defined(RETAIL_PAL_FR)
#define NUM_NAMES 40 // One more than the table has.
#elif defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define NUM_NAMES 41
#else
#define NUM_NAMES 43
#endif
#endif

// The direction from the place of a racer to its next way point.
static inline void FindDirection(Chocobo* c, VECTOR* dir) {
    dir->vx = c->next.vx - c->pos.vx;
    dir->vy = c->next.vy - c->pos.vy;
    dir->vz = c->next.vz - c->pos.vz;
    VectorNormal(dir, dir);
}

void ChocoboSetupRacers(void) {
    VECTOR dir;
#ifndef TWO_PART_NAMES
    s32 ids[44]; // The European versions use fewer of them.
#endif
    SVECTOR pos;
    SVECTOR next;
    SVECTOR unused; // Only its place in the stack frame is left.
    Chocobo* c;
    FieldModel* model;
    u8* stats;
    s16 i;
    s32 lane;
    s32 otherLane;
    s32 j;
#ifndef TWO_PART_NAMES
    s32 k;
#endif

    for (i = 0; i < NUM_CHOCOBO; i++) {
        c = &g_ChocoboRacers[i];
        c->laneWeight = i * 224 / 6 + 16;
    }
    for (i = 0; i < 40; i++) {
        s32 a = rand() % NUM_CHOCOBO;
        s32 b = rand() % NUM_CHOCOBO;
        Chocobo* first = &g_ChocoboRacers[a];
        Chocobo* second = &g_ChocoboRacers[b];
        s32 weight = first->laneWeight;

        first->laneWeight = second->laneWeight;
        second->laneWeight = weight;
    }
    stats = &Savemap.memory_bank_3[CHOCOBO_VAR_TOP_SPEED];
    for (i = 0; i < NUM_CHOCOBO; i++) {
        c = &g_ChocoboRacers[i];
        if (g_ChocoboPlayerRacing && i == 0) {
            s32 stamina;

            c->topSpeed = STAT(TOP_SPEED)[0] + (STAT(TOP_SPEED)[1] << 8);
            c->runSpeed = STAT(RUN_SPEED)[0] + (STAT(RUN_SPEED)[1] << 8);
            c->acceleration = *STAT(ACCELERATION);
            c->cooperation = *STAT(COOPERATION);
            c->raceStyle = rand() % 4;
            stamina = STAT(STAMINA)[0] + (STAT(STAMINA)[1] << 8);
            c->manualControl = 1;
            c->stamina = c->maxStamina = stamina;
            c->personality = *STAT(PERSONALITY);
            c->unusedSkill = c->intelligence / 10;
            switch (*STAT(COLOR)) {
            case CHOCOBO_GREEN:
                c->slowSurfaces = SURFACE_WATER;
                break;
            case CHOCOBO_BLUE:
                c->slowSurfaces = SURFACE_ROUGH;
                break;
            case CHOCOBO_BLACK:
            case CHOCOBO_GOLD:
                c->slowSurfaces = 0;
                break;
            default:
                c->slowSurfaces = SURFACE_WATER | SURFACE_ROUGH;
                break;
            }
            c->intelligence = Savemap.memory_bank_3[CHOCOBO_VAR_INTELLIGENCE];
        } else {
            s32 stamina;

            c->topSpeed = CLASS_SPEED.dash + rand() % CLASS_SPEED.dashRange;
            c->runSpeed = CLASS_SPEED.run + rand() % CLASS_SPEED.runRange;
            c->acceleration = 50;
            c->cooperation = 100;
            c->raceStyle = rand() % 4;
            stamina = CLASS_SPEED.dash + rand() % 300;
            c->manualControl = 1;
            c->stamina = c->maxStamina = stamina;
            c->personality = (rand() & 7) ? PERSONALITY_NORMAL : PERSONALITY_WILD;
            c->slowSurfaces = SURFACE_WATER | SURFACE_ROUGH;
            c->unusedSkill = c->intelligence / 10;
            c->intelligence = (rand() & 1) * 50 + 50;
        }
        if (c->intelligence < 40) {
            c->racingLine = 3;
            c->laneStep = (40 - c->intelligence) / 10;
        } else if (c->intelligence < 60) {
            c->racingLine = 2;
            c->laneStep = (60 - c->intelligence) / 5;
        } else if (c->intelligence < 80) {
            c->racingLine = 1;
            c->laneStep = (80 - c->intelligence) / 5;
        } else {
            c->racingLine = 0;
            c->laneStep = (110 - c->intelligence) / 5;
        }
        c->unusedSkill = c->intelligence / 8;
        c->spurtSegment = g_ChocoboTrack->spurtSegment;
        c->rank = i;
        c->speed = c->runSpeed / 2;
        c->stuckTime = 0;
        c->fastStart = 0;
        c->unusedFlag = 0;
        c->unusedEffect = 0;
        c->steadySpeed = 0;
        lane = c->laneWeight;
        c->spurtLane = lane;
        c->targetSpeed = c->runSpeed;
        c->segment = 10;
        c->nextSegment = 11;
        c->canSpurt = -1;
        otherLane = 256 - lane;
        c->pos.vx = LANE(c->segment, vx, otherLane);
        c->pos.vy = LANE(c->segment, vy, otherLane);
        c->pos.vz = LANE(c->segment, vz, otherLane);
        c->startPos.vx = c->pos.vx;
        c->startPos.vy = c->pos.vy;
        c->startPos.vz = c->pos.vz;
        c->next.vx = LANE(c->nextSegment, vx, otherLane);
        c->next.vy = LANE(c->nextSegment, vy, otherLane);
        c->next.vz = LANE(c->nextSegment, vz, otherLane);
        c->heading.vx = 0;
        c->heading.vy = 0;
        c->heading.vz = 0;
        c->targetHeading.vx = 0;
        c->targetHeading.vy = 0;
        c->targetHeading.vz = 0;
        c->heading.vy = ChocoboCalcAngleToPoint(&g_ChocoboSegments[10].p0, &g_ChocoboSegments[11].p0);
        c->finishPlace = 0;
        c->animationTime = 0;
        c->finished = 0;
        c->animation = CHOCOBO_ANIM_RUN;
        c->animationStep = c->speed / g_ChocoboAnimationDivisor;
        FindDirection(c, &dir);
        c->heading.vy = c->targetHeading.vy = ChocoboCalcAngle(dir.vx, dir.vz);
    }

    if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL]) {
        // Teioh starts as a slightly better copy of the player's bird.
        pos = g_ChocoboRacers[1].pos;
        next = g_ChocoboRacers[1].next;
        g_ChocoboRacers[1] = g_ChocoboRacers[0];
        g_ChocoboRacers[1].pos = pos;
        g_ChocoboRacers[1].startPos = pos;
        g_ChocoboRacers[1].next = next;
        g_ChocoboRacers[1].maxStamina += g_ChocoboRacers[1].maxStamina / 4;
        g_ChocoboRacers[1].stamina += g_ChocoboRacers[1].stamina / 4;
        g_ChocoboRacers[1].acceleration = 100;
        g_ChocoboRacers[1].intelligence = 100;
        g_ChocoboRacers[1].runSpeed += g_ChocoboRacers[1].runSpeed / 10;
        g_ChocoboRacers[1].topSpeed += g_ChocoboRacers[1].topSpeed / 10;
        g_ChocoboRacers[1].riderModel = 2;
        g_ChocoboRacers[1].raceStyle = RACE_STYLE_SPURT;
        g_ChocoboRacers[1].slowSurfaces = 0;
        g_ChocoboRacers[1].riderModel = 9;
        g_ChocoboRacers[1].mountModel = 1;
    }

#ifndef TWO_PART_NAMES
    for (k = 0; k < NUM_NAMES; k++) {
        ids[k] = k;
    }
    for (k = 0; k < 200; k++) {
        s32 a = rand() % NUM_NAMES;
        s32 b = rand() % NUM_NAMES;
        s32 id = ids[a];

        ids[a] = ids[b];
        ids[b] = id;
    }
#endif
    for (i = 0; i < NUM_CHOCOBO; i++) {
        if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL] && i == 1) {
            for (j = 0; j < TEIOH_LENGTH; j++) {
                g_ChocoboRacers[i].name[j] = g_ChocoboTeiohName[j];
            }
        } else {
#ifdef TWO_PART_NAMES
            // A name is the first part of one entry and the second part of another entry of the same kind.
            u8* names;
            u8* name;
            s32 headLen;
            s32 tailLen;
            s32 start;
            s32 end;

            switch (rand() % 3) {
            case 0:
                headLen = 3;
                tailLen = 3;
                names = g_ChocoboRacerData.names[0].name;
                break;
            case 1:
                headLen = 2;
                tailLen = 4;
                names = g_ChocoboRacerData.names[11].name;
                break;
            case 2:
                headLen = 4;
                tailLen = 2;
                names = g_ChocoboRacerData.names[22].name;
                break;
            }
            start = rand() % 11 * sizeof(ChocoboName);
            name = names + start;
            for (j = 0; j < headLen; j++) {
                g_ChocoboRacers[i].name[j] = *name++;
            }
            end = rand() % 11 * sizeof(ChocoboName);
            name = names + end + headLen;
            for (j = 0; j < tailLen; j++) {
                g_ChocoboRacers[i].name[j + headLen] = *name++;
            }
            g_ChocoboRacers[i].name[j + headLen] = 0xFF;
            if (g_ChocoboPlayerRacing && i != 0) {
                // The two effects of an entry follow its six letters.
                s32 headEffect = names[start + 6];
                s32 tailEffect = names[end + 7];

                ChocoboApplyNameEffect(i, headEffect);
                ChocoboApplyNameEffect(i, tailEffect);
            }
#else
            u8* name = g_ChocoboRacerData.names[ids[i]];

            for (j = 0; j < 6; j++) {
                g_ChocoboRacers[i].name[j] = *name++;
            }
            g_ChocoboRacers[i].name[6] = 0xFF;
            if (g_ChocoboPlayerRacing && i != 0) {
                ChocoboApplyNameEffect(i, 0);
                ChocoboApplyNameEffect(i, 0);
            }
#endif
        }
    }
    if (g_ChocoboPlayerRacing) {
        g_ChocoboRacers[0].name[6] = 0xFF;
        *(s32*)&g_ChocoboRacers[0].name[0] = *(s32*)&Savemap.memory_bank_3[0];
        *(s16*)&g_ChocoboRacers[0].name[4] = *(s16*)&Savemap.memory_bank_3[4];
    }

    // The colour of the rider shows the character of the bird.
    for (i = 0; i < NUM_CHOCOBO; i++) {
        c = &g_ChocoboRacers[i];
        model = &g_ChocoboModelData->models[c->riderModel];
        if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL] && i == 1) {
            continue;
        }
        if (g_ChocoboPlayerRacing && i == 0) {
            continue;
        }
        switch (c->raceStyle) {
        case RACE_STYLE_FOLLOW:
            SET_MOUNT_LIGHT(0, 0, 0);
            break;
        case RACE_STYLE_LAST:
            SET_MOUNT_LIGHT(64, 64, 0);
            break;
        case RACE_STYLE_LEAD:
            SET_MOUNT_LIGHT(64, 16, 0);
            break;
        case RACE_STYLE_SPURT:
            SET_MOUNT_LIGHT(0, 16, 64);
            break;
        }
        g_KawaiBufferIndex[0] = 0;
        KawaiLightModel(model, g_ChocoboLightParams);
        g_KawaiBufferIndex[0] = 1;
        KawaiLightModel(model, g_ChocoboLightParams);
    }
}

// Ranks the racers by their segment, then moves them and the camera anchor.
void ChocoboUpdateRacers(void) {
    s32 keys[NUM_CHOCOBO];
    s32 ids[NUM_CHOCOBO];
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
    if (g_ChocoboPlayerRacing) {
        ChocoboUpdateCameraAnchor(1);
    } else {
        ChocoboUpdateCameraAnchor(0);
    }
}

// The first of two sounds.
#define SOUND_CHOCOBO_CRY 276

#define MODEL(id) g_ChocoboModelData->models[id]

// Moves one racer, lets it push the racers next to it, and places its two models.
void ChocoboUpdateRacer(s16 id) {
    DVECTOR screen;
    VECTOR dir;
    s32 flag;
    s32 depth;
    Chocobo* c;
    Chocobo* other;
    FieldModel* model;
    FieldModelAnimation* animations;
    s32 i, dz, dist, push, pushOther, angle;

    c = &g_ChocoboRacers[id];
    if (!g_ChocoboRaceStarted) {
        c->animation = CHOCOBO_ANIM_STAND;
        c->animationStep = 256;
        c->speed = 10;
    } else if (c->speed) {
        ChocoboMoveRacer(id);
        c->animationStep = c->speed / g_ChocoboAnimationDivisor;
    } else {
        g_ChocoboFinishTime++;
        if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL] && c->mountModel == 1) {
            switch (c->finishPlace) {
            case 1:
                c->animation = CHOCOBO_ANIM_WIN;
                break;
            case 2:
                c->animation = CHOCOBO_ANIM_STAND;
                break;
            default:
                c->animation = CHOCOBO_ANIM_LOSE;
                break;
            }
        } else {
            switch (c->finishPlace) {
            case 1:
                c->animation = CHOCOBO_ANIM_WIN;
                break;
            case 6:
                c->animation = CHOCOBO_ANIM_LOSE;
                break;
            default:
                c->animation = CHOCOBO_ANIM_STAND;
                break;
            }
        }
        c->animationStep = 256;
    }

    c->animationTime += c->animationStep;
    c->riderTime += c->animationStep;
    model = &g_ChocoboModelData->models[c->mountModel];
    animations = (FieldModelAnimation*)(model->modelData + model->animationOffset);
    if (c->animationTime >> 8 >= animations[c->animation].frameCount) {
        if (c->lastAnimation != c->animation) {
            c->lastAnimation = c->animation;
            c->animationTime = 0;
        } else {
            c->animationTime &= 0xFF;
        }
    }

    for (i = 0; i < NUM_CHOCOBO; i++) {
        if (i == id) {
            continue;
        }
        other = &g_ChocoboRacers[i];
        dist = c->pos.vx - other->pos.vx;
        dz = c->pos.vz - other->pos.vz;
        dist = SquareRoot0(dist * dist + dz * dz);
        if (dist < 150) {
            if (other->finished) {
                other->speed = c->speed;
                c->speed = 10;
            }
            if (!other->speed || !c->speed) {
                continue;
            }
            dir.vx = c->pos.vx - other->pos.vx;
            dir.vy = 0;
            dir.vz = c->pos.vz - other->pos.vz;
            push = 0x80000 / other->speed;
            VectorNormal(&dir, &dir);
            pushOther = 0x80000 / c->speed;
            angle = (s16)ChocoboCalcAngle(dir.vx, dir.vz);
            if (c->mountModel == 0 && c->cryDelay < 0) {
                c->cryDelay = 30;
                g_AkaoCmd.params[0] = 127 - (g_ChocoboRacerDepth[id] >> 5);
                g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
                AkaoExec();
                g_AkaoCmd.opcode = AKAO_PLAY_SLOT3;
                g_AkaoCmd.params[0] = c->laneWeight / 2; // The place between left and right.
                g_AkaoCmd.params[1] = (rand() & 1) + SOUND_CHOCOBO_CRY;
                AkaoExec();
            }
            if (push) {
                c->pos.vx += rsin(angle) / push;
                c->pos.vz += -rcos(angle) / push;
                c->speed -= c->speed / 8;
                if (c->speed < 100) {
                    c->speed = 100;
                }
            }
            if (pushOther) {
                other->pos.vx -= rsin(angle) / pushOther;
                other->pos.vz -= -rcos(angle) / pushOther;
            }
        }
        if (c->personality == PERSONALITY_WILD && dist < 170) {
            rand(); // The result is not used.
        }
    }

    gte_ldv0(&c->pos);
    gte_rtps();
    g_ChocoboRacerVisible[id] = 0;
    gte_stflg(&flag);
    if (flag < 0) {
        return;
    }
    gte_stsxy(&screen);
    gte_stszotz(&depth);
    if (depth < 2200 && screen.vx > -20 && screen.vx < 350 && screen.vy > 0 && screen.vy < 300) {
        MODEL(c->riderModel).rotationY = MODEL(c->mountModel).rotationY = -(c->heading.vy >> 4);
        MODEL(c->riderModel).translationX = MODEL(c->mountModel).translationX = c->pos.vx;
        MODEL(c->riderModel).translationY = MODEL(c->mountModel).translationY = c->pos.vy;
        MODEL(c->riderModel).translationZ = MODEL(c->mountModel).translationZ = c->pos.vz;
        g_ChocoboRacerVisible[id] = -1;
        g_ChocoboRacerDepth[id] = depth;
    }
}

#undef MODEL

// The original expands this as an inline function; the usual macro gives other code.
static inline s32 Abs(s32 x) {
    if (x < 0) {
        return -x;
    }
    return x;
}

// The point where the racer enters the next segment and the point one segment further, both on its lane.
static inline void FindWayPoints(Chocobo* c, VECTOR* ahead) {
    s32 n;
    s32 lane;

    lane = 256 - c->laneWeight;
    n = c->nextSegment;
    c->next.vx = LANE(n, vx, lane);
    c->next.vy = LANE(n, vy, lane);
    c->next.vz = LANE(n, vz, lane);
    n = (c->nextSegment + 1) % g_ChocoboSegCount;
    ahead->vx = LANE(n, vx, lane);
    ahead->vy = LANE(n, vy, lane);
    ahead->vz = LANE(n, vz, lane);
}

// Drives one racer along the course: next segment, lane, speed, place at the finish and new position.
void ChocoboMoveRacer(s16 id) {
    VECTOR edge;
    VECTOR rel;
    VECTOR normal;
    VECTOR dir;
    VECTOR ahead;
    Chocobo* c;
    ChocoboTrackSegment* seg;
    // The original reuses these three for unrelated values.
    s32 i;
    s32 j;
    s32 k;
    s32 lane;
    s32 speed;
    s32 height;

    c = &g_ChocoboRacers[id];
    if (c->finished) {
        c->speed -= (c->finishPlace + 1) * 80 + c->speed / 64;
        if (c->speed < 100) {
            c->speed = 0;
        } else {
            c->animation = CHOCOBO_ANIM_RUN;
            c->dashTime = 0;
            if (c->personality == PERSONALITY_WILD) {
                c->animationTime = 0;
                c->animation = CHOCOBO_ANIM_DASH;
                c->speed -= 50;
            }
        }
    }
    speed = c->speed;

    // Did the racer cross the front edge of its segment?
    seg = &g_ChocoboSegments[c->nextSegment];
    edge.vx = seg->p1.vx - seg->p0.vx;
    edge.vy = 0;
    edge.vz = seg->p1.vz - seg->p0.vz;
    rel.vx = c->pos.vx - seg->p0.vx;
    rel.vy = 0;
    rel.vz = c->pos.vz - seg->p0.vz;
    OuterProduct12(&edge, &rel, &edge);
    if (edge.vy >= 0) {
        s32 next;

        c->stuckTime = 0;
        k = c->segment + 20;
        for (i = c->segment - 5; i < k; i++) {
            j = (i + g_ChocoboSegCount) % g_ChocoboSegCount;
            seg = &g_ChocoboSegments[j];
            edge.vx = seg->p1.vx - seg->p0.vx;
            edge.vy = 0;
            edge.vz = seg->p1.vz - seg->p0.vz;
            rel.vx = c->pos.vx - seg->p0.vx;
            rel.vy = 0;
            rel.vz = c->pos.vz - seg->p0.vz;
            OuterProduct12(&edge, &rel, &edge);
            if (edge.vy < 0) {
                break;
            }
        }
        next = (s16)(j + g_ChocoboSegCount) % g_ChocoboSegCount;
        c->segment = c->nextSegment;
        c->nextSegment = next;

        if (id != 0 || !g_ChocoboPlayerRacing || c->manualControl) {
            // About one of seven times.
            if (rand() < 5000) {
                switch (c->raceStyle) {
                case RACE_STYLE_SPURT:
                    if (c->spurtSegment < c->segment) {
                        c->laneWeight = (c->laneWeight * 7 + c->spurtLane) / 8;
                    }
                    // fall through
                case RACE_STYLE_FOLLOW:
                    for (i = 0; i < NUM_CHOCOBO; i++) {
                        if (g_ChocoboRacers[i].rank == 0) {
                            break;
                        }
                    }
                    if (i != id) {
                        // Never true: these are the ranks 0 to 5, a distance in segments was meant.
                        if (g_ChocoboRacers[i].rank - c->rank > 30) {
                            c->speedChange = 10;
                        } else if (c->targetSpeed > c->runSpeed * 5 / 4) {
                            c->speedChange = -5;
                        } else if (c->targetSpeed < c->runSpeed) {
                            c->speedChange = 3;
                        } else {
                            c->speedChange = 0;
                        }
                    }
                    break;
                case RACE_STYLE_LAST:
                    if (g_ChocoboLastRacerId == id) {
                        if (!c->dashTime) {
                            c->dashTime = rand() & 40;
                        }
                    } else if (c->targetSpeed > c->runSpeed * 5 / 4) {
                        c->speedChange = -5;
                    } else if (c->targetSpeed < c->runSpeed * 9 / 10) {
                        c->speedChange = 3;
                    } else {
                        c->speedChange = 0;
                    }
                    break;
                case RACE_STYLE_LEAD:
                    if (c->stamina > c->maxStamina / 3) {
                        c->speedChange = 20;
                        if (c->spurtSegment > c->segment && c->canSpurt) {
                            c->dashTime = 10;
                        }
                    } else if (c->targetSpeed > c->runSpeed * 10 / 9) {
                        c->speedChange = -10;
                    } else {
                        c->speedChange = 2;
                    }
                    break;
                }
                if (c->spurtSegment < c->segment && c->raceStyle != RACE_STYLE_LEAD) {
                    if (c->canSpurt) {
                        c->dashTime = 50;
                    }
                    if (c->dashTime) {
                        g_ChocoboFinalSpurt = -1;
                    }
                    c->laneWeight = (c->laneWeight * 7 + c->spurtLane) / 8;
                }
            }
            c->smoothLane = (c->smoothLane + c->laneWeight) / 2;
        } else {
            if (c->spurtSegment < c->segment && c->dashTime) {
                g_ChocoboFinalSpurt = -1;
            }
            if (c->stamina > 0 && !c->finished) {
                if (g_ChocoboButtons & PAD_SQUARE) {
                    c->speedChange = 2;
                }
                if (g_ChocoboButtons & PAD_CROSS) {
                    c->speedChange = -2;
                }
                if ((g_ChocoboButtons & PAD_CIRCLE) && c->stamina > 0) {
                    c->dashTime = 2;
                }
            }
        }

        // The bird obeys more or less well.
        if ((rand() & 0x3F) < c->cooperation && !c->dashTime) {
            c->targetSpeed += c->targetSpeed * c->speedChange / 100;
            i = c->runSpeed * 5 / 4;
            if (i < c->targetSpeed) {
                c->targetSpeed = i;
            }
            if (c->stamina < 0) {
                c->targetSpeed = c->runSpeed;
            }
            if (c->targetSpeed > c->runSpeed) {
                c->stamina -= (c->targetSpeed - c->runSpeed) / 128;
            }
            if (c->speedChange > 0) {
                c->speedChange--;
            } else if (c->speedChange < 0) {
                c->speedChange++;
            }
        }
        if (c->dashTime) {
            if (--c->dashTime < 0) {
                c->dashTime = 0;
            }
            c->stamina -= c->maxStamina / 300;
            if (c->stamina <= 0) {
                c->dashTime = 0;
                c->stamina = 0;
            }
            if (!c->dashTime) {
                c->animation = CHOCOBO_ANIM_RUN;
            } else {
                c->animation = CHOCOBO_ANIM_DASH;
            }
            if (c->fastStart && g_ChocoboRaceTime < 150) {
                c->paceSpeed = 5500;
            } else {
                c->paceSpeed = c->topSpeed;
            }
        } else if (c->steadySpeed) {
            c->paceSpeed = c->runSpeed;
        } else {
            c->paceSpeed += (c->targetSpeed - c->paceSpeed) * c->acceleration / 100;
        }
        if (c->rank > 1 && c->personality == PERSONALITY_LAZY) {
            c->paceSpeed = c->paceSpeed * 9 / 10;
        }

        if (!c->manualControl && g_ChocoboPlayerRacing) {
            if ((rand() & 0x3F) < c->cooperation) {
                if (g_ChocoboButtons & PAD_LEFT) {
                    c->laneWeight += c->laneStep + c->cooperation / 32;
                }
                if (g_ChocoboButtons & PAD_RIGHT) {
                    c->laneWeight -= c->laneStep + c->cooperation / 32;
                }
            }
            if ((u16)g_ChocoboButtons && c->cooperation < (rand() & 0x1F)) {
                i = 25 - c->cooperation / 2;
                c->laneWeight += ((rand() & 3) - 1) * i;
                if (c->stamina > 0 && !(rand() & 7)) {
                    c->stamina -= c->maxStamina / 500;
                    if (c->personality == PERSONALITY_WILD) {
                        c->dashTime = 10;
                    } else {
                        c->speed -= c->speed / 4;
                    }
                }
            }
        } else {
            i = g_ChocoboTrack->racingLines[c->segment].lane[c->racingLine];
            i -= c->laneWeight;
            if (i < 0) {
                if (-i > c->laneStep) {
                    i = c->laneBias - c->laneStep;
                }
            } else if (i > c->laneStep) {
                i = c->laneStep + c->laneBias;
            }
            for (k = 0; k < NUM_CHOCOBO; k++) {
                Chocobo* other;

                if (k == id) {
                    continue;
                }
                // An index would let the compiler keep the address of the table outside of the loop.
                other = (Chocobo*)(k * sizeof(Chocobo) + (u32)g_ChocoboRacers);
                j = c->segment - other->segment;
                if (Abs(j) < 20) {
                    j = c->laneWeight - other->laneWeight;
                    if ((Abs(j) < 16 && !(rand() & 0x1F)) || c->finished) {
                        i += ((rand() & 7) - 3) * 16;
                    }
                }
            }
            c->laneWeight += i;
        }

        if (!c->finished) {
            c->speed = c->paceSpeed +
                g_ChocoboTrack->racingLines[c->segment].speed[c->racingLine] * c->paceSpeed / 1024;
            if (c->stamina < 6) {
                c->speed -= c->speed / 4;
                c->animation = CHOCOBO_ANIM_TIRED;
            } else if (g_ChocoboLastRacerId == id) {
                c->speed += c->speed / 8;
            }
        }
        if (!c->dashTime && c->rank < 3) {
            if (c->raceStyle != RACE_STYLE_LEAD) {
                if (c->segment < c->spurtSegment) {
                    c->speed -= c->speed / (c->rank + 7);
                }
            } else {
                if (c->segment < c->spurtSegment) {
                    c->speed -= c->speed / (c->rank + 8);
                }
            }
        }
        i = c->slowSurfaces & g_ChocoboSegments[c->segment].surface;
        if (i) {
            c->speed -= c->speed * i / 4;
        }
        if (c->laneWeight > 216) {
            c->laneWeight = 216;
        } else if (c->laneWeight < 48) {
            c->laneWeight = 48;
        }

        FindWayPoints(c, &ahead);
        dir.vx = ahead.vx - c->pos.vx;
        dir.vy = 0;
        dir.vz = ahead.vz - c->pos.vz;
        VectorNormal(&dir, &dir);
        c->targetHeading.vy = ChocoboCalcAngle(dir.vx, dir.vz);
        if (g_ChocoboSegments[c->segment].event) {
            ChocoboQueueEvent(g_ChocoboSegments[c->segment].event, id);
            g_ChocoboSegments[c->segment - 1].event = 0;
            g_ChocoboSegments[c->segment].event = 0;
            g_ChocoboSegments[c->segment + 1].event = 0;
        }
        if (g_ChocoboSegments[c->segment].p1.pad) {
            ChocoboStartProp(g_ChocoboSegments[c->segment].p1.pad);
        }
    } else {
        c->stuckTime++;
        lane = 256 - c->laneWeight;
        if (c->stuckTime >= 16 && g_ChocoboRaceStarted && !c->finished) {
            c->segment += 2;
            c->nextSegment += 2;
            c->pos.vx = LANE(c->segment, vx, lane);
            c->pos.vy = LANE(c->segment, vy, lane);
            c->pos.vz = LANE(c->segment, vz, lane);
            c->next.vx = LANE(c->nextSegment, vx, lane);
            c->next.vy = LANE(c->nextSegment, vy, lane);
            c->next.vz = LANE(c->nextSegment, vz, lane);
            c->stuckTime = 0;
            c->speed = c->paceSpeed = c->targetSpeed = c->runSpeed;
            dir.vx = c->next.vx - c->pos.vx;
            dir.vy = 0;
            dir.vz = c->next.vz - c->pos.vz;
            VectorNormal(&dir, &dir);
            c->heading.vy = c->targetHeading.vy = ChocoboCalcAngle(dir.vx, dir.vz);
        }
    }

    if (c->segment > g_ChocoboSegCount - 10 && !c->finished) {
        c->finished = -1;
        c->next.vx = c->startPos.vx;
        c->next.vy = c->startPos.vy;
        c->next.vz = c->startPos.vz;
        i = 1;
        for (j = 0; j < NUM_CHOCOBO; j++) {
            if (g_ChocoboRacers[j].finishPlace >= i) {
                i = g_ChocoboRacers[j].finishPlace + 1;
            }
        }
        c->finishPlace = i;
        if (i == 1) {
            g_ChocoboFinishCameraRacer = id;
            if (!g_ChocoboPlayerRacing) {
                g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
                g_AkaoCmd.params[0] = (u_long)g_ChocoboFinishMusic[0];
                AkaoExec();
            }
        }
        if (i == 2) {
            g_ChocoboCanSkip = -1;
        }
        if (g_ChocoboPlayerRacing && id == 0) {
            if (g_ChocoboRacers[0].finishPlace == 1) {
                g_AkaoCmd.params[0] = (u_long)g_ChocoboFinishMusic[0];
            } else {
                g_AkaoCmd.params[0] = (u_long)g_ChocoboFinishMusic[1];
            }
            g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
            AkaoExec();
        }
    }

    // Turn the racer a quarter of the way and move it in the new direction.
    if (c->heading.vy - c->targetHeading.vy > 3000) {
        c->heading.vy -= 0x1000;
    }
    if (c->heading.vy - c->targetHeading.vy < -3000) {
        c->heading.vy += 0x1000;
    }
    c->heading.vy = (c->heading.vy * 3 + c->targetHeading.vy) / 4;
    if (speed) {
        c->fraction.vx += rsin(c->heading.vy) * speed / 64;
        c->fraction.vz += -rcos(c->heading.vy) * speed / 64;
        c->pos.vx += c->fraction.vx / 4096;
        c->pos.vz += c->fraction.vz / 4096;
        c->fraction.vx &= 0x80000FFF;
        c->fraction.vz &= 0x80000FFF;
    }

    // The height of the plane of the segment under the racer.
    edge.vx = g_ChocoboSegments[c->nextSegment].p1.vx - g_ChocoboSegments[c->nextSegment].p0.vx;
    edge.vy = g_ChocoboSegments[c->nextSegment].p1.vy - g_ChocoboSegments[c->nextSegment].p0.vy;
    edge.vz = g_ChocoboSegments[c->nextSegment].p1.vz - g_ChocoboSegments[c->nextSegment].p0.vz;
    rel.vx = g_ChocoboSegments[c->nextSegment].p0.vx - g_ChocoboSegments[c->segment].p0.vx;
    rel.vy = g_ChocoboSegments[c->nextSegment].p0.vy - g_ChocoboSegments[c->segment].p0.vy;
    rel.vz = g_ChocoboSegments[c->nextSegment].p0.vz - g_ChocoboSegments[c->segment].p0.vz;
    OuterProduct12(&rel, &edge, &normal);
    if (normal.vy) {
        i = ((g_ChocoboSegments[c->segment].p0.vx - c->pos.vx) * normal.vx +
             (g_ChocoboSegments[c->segment].p0.vz - c->pos.vz) * normal.vz +
             normal.vy * g_ChocoboSegments[c->segment].p0.vy) / normal.vy;
    } else {
        i = c->pos.vy;
    }
    height = (c->smoothPos.vy + i) / 2;
    c->pos.vy = height;
    c->smoothPos.vy = height;
}


void ChocoboFollowRacer(s32 id) {
    VECTOR dir;
    Chocobo* c;
    s32 w;

    if (g_ChocoboAnchorRacer != id) {
        g_ChocoboAnchorRacer = id;
        c = &g_ChocoboRacers[6];
        *c = g_ChocoboRacers[id];
        c->laneWeight = MIDDLE_LANE;
        w = 256 - MIDDLE_LANE;
        c->pos.vx = LANE(c->segment, vx, w);
        c->pos.vy = LANE(c->segment, vy, w);
        c->pos.vz = LANE(c->segment, vz, w);
        c->next.vx = LANE(c->nextSegment, vx, w);
        c->next.vy = LANE(c->nextSegment, vy, w);
        c->next.vz = LANE(c->nextSegment, vz, w);
        dir.vx = c->next.vx - c->pos.vx;
        dir.vy = 0;
        dir.vz = c->next.vz - c->pos.vz;
        VectorNormal(&dir, &dir);
        c->targetHeading.vy = ChocoboCalcAngle(dir.vx, dir.vz);
    }
}

void ChocoboFollowRacerFrom(s32 chocoboId, s32 speed, s32 seg) {
    VECTOR dir;
    Chocobo* c;
    s32 next;
    s32 w;

    g_ChocoboAnchorRacer = chocoboId;
    c = &g_ChocoboRacers[NUM_CHOCOBO];
    *c = g_ChocoboRacers[chocoboId];
    next = (seg + 1 + g_ChocoboSegCount) % g_ChocoboSegCount;
    c->laneWeight = MIDDLE_LANE;
    w = 256 - MIDDLE_LANE;
    c->segment = seg;
    c->speed = speed;
    c->nextSegment = next;
    c->pos.vx = LANE(seg, vx, w);
    c->pos.vy = LANE(seg, vy, w);
    c->pos.vz = LANE(seg, vz, w);
    c->next.vx = LANE(next, vx, w);
    c->next.vy = LANE(next, vy, w);
    c->next.vz = LANE(next, vz, w);
    dir.vx = c->next.vx - c->pos.vx;
    dir.vy = 0;
    dir.vz = c->next.vz - c->pos.vz;
    VectorNormal(&dir, &dir);
    c->targetHeading.vy = ChocoboCalcAngle(dir.vx, dir.vz);
}

#undef LANE
#undef MIDDLE_LANE
#undef STAT
#undef CLASS_SPEED
