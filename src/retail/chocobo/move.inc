#include <game.h>
#include <libgte.h>
#include "chocobo_retail.h"

// A value between the two sides of a segment; the lane is the share of the first side, 256 is all of it.
#define LANE(segment, axis) \
    ((g_ChocoboSegments[segment].p0.axis * c->laneWeight + g_ChocoboSegments[segment].p1.axis * lane) / 256)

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
    c->next.vx = LANE(n, vx);
    c->next.vy = LANE(n, vy);
    c->next.vz = LANE(n, vz);
    n = (c->nextSegment + 1) % g_ChocoboSegCount;
    ahead->vx = LANE(n, vx);
    ahead->vy = LANE(n, vy);
    ahead->vz = LANE(n, vz);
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
                if (c->spurtSegment < c->segment && c->movementMode != 2) {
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
                c->animation = 0;
            } else {
                c->animation = 1;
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
        if (c->rank > 1 && c->effectMode == 1) {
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
                    if (c->effectMode == 2) {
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
        if (c->stuckTime >= 16 && g_ChocoboRaceStarted && !c->finished) {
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

#undef LANE
