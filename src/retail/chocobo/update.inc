#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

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
    if (!g_ChocoboModeFlags.raceStarted) {
        c->animation = 3;
        c->animationStep = 256;
        c->speed = 10;
    } else if (c->speed) {
        ChocoboMoveRacer(id);
        c->animationStep = c->speed / g_ChocoboClassDelay;
    } else {
        (*&g_ChocoboEventState.finishFrames)++;
        if (Savemap.memory_bank_3[CHOCOBO_SPECIAL_RIVAL] && c->mountModel == 1) {
            switch (c->finishPlace) {
            case 1:
                c->animation = 2;
                break;
            case 2:
                c->animation = 3;
                break;
            default:
                c->animation = 4;
                break;
            }
        } else {
            switch (c->finishPlace) {
            case 1:
                c->animation = 2;
                break;
            case 6:
                c->animation = 4;
                break;
            default:
                c->animation = 3;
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
            if (c->mountModel == 0 && c->countdown < 0) {
                c->countdown = 30;
                g_AkaoCmd.params[0] = 127 - (g_ChocoboRacerDepth[id] >> 5);
                g_AkaoCmd.opcode = 0xA3;
                AkaoExec();
                g_AkaoCmd.opcode = 0x2B;
                g_AkaoCmd.params[0] = c->laneWeight / 2;
                g_AkaoCmd.params[1] = (rand() & 1) + 276;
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
        if (c->effectMode == 2 && dist < 170) {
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
    if (depth < 0x898 && screen.vx > -20 && screen.vx < 350 && screen.vy > 0 && screen.vy < 300) {
        MODEL(c->riderModel).rotationY = MODEL(c->mountModel).rotationY = -(c->targetRot.vy >> 4);
        MODEL(c->riderModel).translationX = MODEL(c->mountModel).translationX = c->pos.vx;
        MODEL(c->riderModel).translationY = MODEL(c->mountModel).translationY = c->pos.vy;
        MODEL(c->riderModel).translationZ = MODEL(c->mountModel).translationZ = c->pos.vz;
        g_ChocoboRacerVisible[id] = -1;
        g_ChocoboRacerDepth[id] = depth;
    }
}

#undef MODEL
