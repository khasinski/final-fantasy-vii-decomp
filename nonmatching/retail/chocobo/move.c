//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true
// USA 0x800A500C, 6344 bytes. Draft: 178 instructions differ, mostly registers.
#ifndef RETAIL_JP
#include <game.h>
#include <libgte.h>
#include "../../../src/retail/chocobo/chocobo_retail.h"

// A value between the two sides of a segment; the lane is the share of the first side, 256 is all of it.
#define LANE(segment, axis) \
    ((g_ChocoboSegments[segment].p0.axis * c->laneWeight + g_ChocoboSegments[segment].p1.axis * lane) / 256)

// Drives one racer along the course: next segment, lane, speed, place at the finish and new position.
void ChocoboMoveRacer(s16 id) {
    VECTOR edge;
    VECTOR rel;
    VECTOR normal;
    VECTOR dir;
    VECTOR ahead;
    Chocobo* c;
    ChocoboTrackSegment* seg;
    s32 i;
    s32 j;
    s32 last;
    s32 diff;
    s32 step;
    s32 lane;
    s32 height;
    s32 limit;
    s32 surface;
    s32 speed;
    s16 place;

    c = &g_ChocoboRacers[id];
    if (c->finished) {
        c->speed -= (c->finishPlace + 1) * 80 + c->speed / 64;
        if (c->speed < 100) {
            c->speed = 0;
        } else {
            c->animation = 0;
            c->dashTime = 0;
            if (c->effectMode == 2) {
                c->animationTime = 0;
                c->animation = 1;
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
        c->stuckTime = 0;
        last = c->segment + 20;
        for (i = c->segment - 5; i < last; i++) {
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
        c->segment = c->nextSegment;
        c->nextSegment = (s16)(j + g_ChocoboSegCount) % g_ChocoboSegCount;

        if (id != 0 || !g_ChocoboModeFlags.playerRacing || c->manualControl) {
            if (rand() < 5000) {
                switch (c->movementMode) {
                case 3:
                    if (c->spurtSegment < c->segment) {
                        c->laneWeight = (c->laneWeight * 7 + c->spurtLane) / 8;
                    }
                case 0:
                    for (i = 0; i < NUM_CHOCOBO; i++) {
                        if (g_ChocoboRacers[i].rank == 0) {
                            break;
                        }
                    }
                    if (i != id) {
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
                case 1:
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
                case 2:
                    if (c->stamina > c->maxStamina / 3) {
                        c->speedChange = 20;
                        if (c->segment < c->spurtSegment && c->canSpurt) {
                            c->dashTime = 10;
                        }
                    } else if (c->targetSpeed > c->runSpeed * 10 / 9) {
                        c->speedChange = -10;
                    } else {
                        c->speedChange = 2;
                    }
                    break;
                }
                if (c->spurtSegment < c->segment && c->movementMode != 2) {
                    if (c->canSpurt) {
                        c->dashTime = 50;
                    }
                    if (c->dashTime) {
                        g_ChocoboEventState.finalSpurt = -1;
                    }
                    c->laneWeight = (c->laneWeight * 7 + c->spurtLane) / 8;
                }
            }
            c->smoothLane = (c->smoothLane + c->laneWeight) / 2;
        } else {
            if (c->spurtSegment < c->segment && c->dashTime) {
                g_ChocoboEventState.finalSpurt = -1;
            }
            if (c->stamina > 0 && !c->finished) {
                if (g_ChocoboPadState.pressed & PAD_SQUARE) {
                    c->speedChange = 2;
                }
                if (g_ChocoboPadState.pressed & PAD_CROSS) {
                    c->speedChange = -2;
                }
                if ((g_ChocoboPadState.pressed & PAD_CIRCLE) && c->stamina > 0) {
                    c->dashTime = 2;
                }
            }
        }

        if ((rand() & 0x3F) < c->cooperation && !c->dashTime) {
            c->targetSpeed += c->targetSpeed * c->speedChange / 100;
            limit = c->runSpeed * 5 / 4;
            if (limit < c->targetSpeed) {
                c->targetSpeed = limit;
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
            if (c->dashTime) {
                c->animation = 1;
            } else {
                c->animation = 0;
            }
            if (c->fastStart && g_ChocoboEventState.startFrame < 150) {
                c->paceSpeed = 5500;
            } else {
                c->paceSpeed = c->topSpeed;
            }
        } else if (c->steadySpeed) {
            c->paceSpeed = c->runSpeed;
        } else {
            c->paceSpeed += (c->targetSpeed - c->paceSpeed) * c->acceleration / 100;
        }
        if (c->rank > 1 && c->effectMode == 1) {
            c->paceSpeed = c->paceSpeed * 9 / 10;
        }

        if (!c->manualControl && g_ChocoboModeFlags.playerRacing) {
            if ((rand() & 0x3F) < c->cooperation) {
                if (g_ChocoboPadState.pressed & PAD_LEFT) {
                    c->laneWeight += c->laneStep + c->cooperation / 32;
                }
                if (g_ChocoboPadState.pressed & PAD_RIGHT) {
                    c->laneWeight -= c->laneStep + c->cooperation / 32;
                }
            }
            if ((u16)g_ChocoboPadState.pressed && c->cooperation < (rand() & 0x1F)) {
                step = 25 - c->cooperation / 2;
                c->laneWeight += ((rand() & 3) - 1) * step;
                if (c->stamina > 0 && !(rand() & 7)) {
                    c->stamina -= c->maxStamina / 500;
                    if (c->effectMode == 2) {
                        c->dashTime = 10;
                    } else {
                        c->speed -= c->speed / 4;
                    }
                }
            }
        } else {
            step = g_ChocoboTrack->racingLines[c->segment].lane[c->racingLine] - c->laneWeight;
            if (step < 0) {
                if (-step > c->laneStep) {
                    step = c->laneBias - c->laneStep;
                }
            } else if (step > c->laneStep) {
                step = c->laneStep + c->laneBias;
            }
            for (i = 0; i < NUM_CHOCOBO; i++) {
                if (i != id) {
                    diff = c->segment - g_ChocoboRacers[i].segment;
                    if (ABS(diff) < 20) {
                        diff = c->laneWeight - g_ChocoboRacers[i].laneWeight;
                        if ((ABS(diff) < 16 && !(rand() & 0x1F)) || c->finished) {
                            step += ((rand() & 7) - 3) * 16;
                        }
                    }
                }
            }
            c->laneWeight += step;
        }

        if (!c->finished) {
            c->speed = c->paceSpeed +
                g_ChocoboTrack->racingLines[c->segment].speed[c->racingLine] * c->paceSpeed / 1024;
            if (c->stamina < 6) {
                c->speed -= c->speed / 4;
                c->animation = 5;
            } else if (g_ChocoboLastRacerId == id) {
                c->speed += c->speed / 8;
            }
        }
        if (!c->dashTime && c->rank < 3) {
            if (c->movementMode != 2) {
                if (c->segment < c->spurtSegment) {
                    c->speed -= c->speed / (c->rank + 7);
                }
            } else {
                if (c->segment < c->spurtSegment) {
                    c->speed -= c->speed / (c->rank + 8);
                }
            }
        }
        surface = g_ChocoboSegments[c->segment].surface & c->slowSurfaces;
        if (surface) {
            c->speed -= c->speed * surface / 4;
        }
        if (c->laneWeight > 216) {
            c->laneWeight = 216;
        } else if (c->laneWeight < 48) {
            c->laneWeight = 48;
        }

        lane = 256 - c->laneWeight;
        seg = &g_ChocoboSegments[c->nextSegment];
        c->next.vx = (seg->p0.vx * c->laneWeight + seg->p1.vx * lane) / 256;
        c->next.vy = (seg->p0.vy * c->laneWeight + seg->p1.vy * lane) / 256;
        c->next.vz = (seg->p0.vz * c->laneWeight + seg->p1.vz * lane) / 256;
        seg = &g_ChocoboSegments[(c->nextSegment + 1) % g_ChocoboSegCount];
        ahead.vx = (seg->p0.vx * c->laneWeight + seg->p1.vx * lane) / 256;
        ahead.vy = (seg->p0.vy * c->laneWeight + seg->p1.vy * lane) / 256;
        ahead.vz = (seg->p0.vz * c->laneWeight + seg->p1.vz * lane) / 256;
        dir.vx = ahead.vx - c->pos.vx;
        dir.vy = 0;
        dir.vz = ahead.vz - c->pos.vz;
        VectorNormal(&dir, &dir);
        c->rot.vy = ChocoboCalcAngle(dir.vx, dir.vz);
        if (g_ChocoboSegments[c->segment].event) {
            ChocoboQueueEvent(g_ChocoboSegments[c->segment].event, id);
            g_ChocoboSegments[c->segment - 1].event = 0;
            g_ChocoboSegments[c->segment].event = 0;
            g_ChocoboSegments[c->segment + 1].event = 0;
        }
        if (g_ChocoboSegments[c->segment].p1.pad) {
            ChocoboSetNodeStep(g_ChocoboSegments[c->segment].p1.pad);
        }
    } else {
        c->stuckTime++;
        lane = 256 - c->laneWeight;
        if (c->stuckTime >= 16 && g_ChocoboModeFlags.raceStarted && !c->finished) {
            c->segment += 2;
            c->nextSegment += 2;
            c->pos.vx = LANE(c->segment, vx);
            c->pos.vy = LANE(c->segment, vy);
            c->pos.vz = LANE(c->segment, vz);
            c->next.vx = LANE(c->nextSegment, vx);
            c->next.vy = LANE(c->nextSegment, vy);
            c->next.vz = LANE(c->nextSegment, vz);
            c->stuckTime = 0;
            c->speed = c->paceSpeed = c->targetSpeed = c->runSpeed;
            dir.vx = c->next.vx - c->pos.vx;
            dir.vy = 0;
            dir.vz = c->next.vz - c->pos.vz;
            VectorNormal(&dir, &dir);
            c->targetRot.vy = c->rot.vy = ChocoboCalcAngle(dir.vx, dir.vz);
        }
    }

    if (c->segment > g_ChocoboSegCount - 10 && !c->finished) {
        c->finished = -1;
        c->next.vx = c->prevPos.vx;
        c->next.vy = c->prevPos.vy;
        c->next.vz = c->prevPos.vz;
        place = 1;
        for (i = 0; i < NUM_CHOCOBO; i++) {
            if (g_ChocoboRacers[i].finishPlace >= place) {
                place = g_ChocoboRacers[i].finishPlace + 1;
            }
        }
        c->finishPlace = place;
        if (place == 1) {
            g_ChocoboFinishCameraRacer = id;
            if (!g_ChocoboModeFlags.playerRacing) {
                g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
                g_AkaoCmd.params[0] = (u_long)g_ChocoboFinishMusic[0];
                AkaoExec();
            }
        }
        if (place == 2) {
            g_ChocoboCanSkip = -1;
        }
        if (g_ChocoboModeFlags.playerRacing && id == 0) {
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
    if (c->targetRot.vy - c->rot.vy > 3000) {
        c->targetRot.vy -= 0x1000;
    }
    if (c->targetRot.vy - c->rot.vy < -3000) {
        c->targetRot.vy += 0x1000;
    }
    c->targetRot.vy = (c->targetRot.vy * 3 + c->rot.vy) / 4;
    if (speed) {
        c->fraction.vx += rsin(c->targetRot.vy) * speed / 64;
        c->fraction.vz += -rcos(c->targetRot.vy) * speed / 64;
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
        height = ((g_ChocoboSegments[c->segment].p0.vx - c->pos.vx) * normal.vx +
                  (g_ChocoboSegments[c->segment].p0.vz - c->pos.vz) * normal.vz +
                  normal.vy * g_ChocoboSegments[c->segment].p0.vy) / normal.vy;
    } else {
        height = c->pos.vy;
    }
    c->pos.vy = c->smoothPos.vy = (c->smoothPos.vy + height) / 2;
}

#undef LANE
#endif
