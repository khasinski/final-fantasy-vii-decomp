//! PSYQ=3.3 CC1=2.6.3
#include "../../../src/retail/world/world_sprite.h"
#include <psxsdk/inline_o.h>

#define CHARACTERS 7 // the models of Cloud, Tifa and Cid
#define CHOCOBO_TRACK_TERRAINS 0x01110701

enum { TERRAIN_GRASS = 1, TERRAIN_CANYON = 7, TERRAIN_SNOW = 10, TERRAIN_DESERT = 8, TERRAIN_JUNGLE = 25 };

extern u32 g_WorldEffectTime;

s32 WorldHighwindHasRockets(void);
s32 WorldGetBoarding(void);
s32 WorldIsChocobo(s32 model);
void WorldGetBuggyRotation(SVECTOR* rotation);

// Smoke, dust, footprints and splashes behind an actor
void WorldActorStartSprites(WorldActor* actor, s32 isMoving) {
    VECTOR out;
    SVECTOR rotation;
    MATRIX m;
    s16* speedX;
    s32 angle;
    s32 terrain;
    s32 heading;
    s32 roll;
    s32 smoke;
    s32 flame;
    s32 kind;

    speedX = &EMITTER->speed.vx;
    angle = actor->angle + (s16)actor->turn;
    EMITTER->angle = angle;
    terrain = actor->walkmesh & 0x1F;
    EMITTER->position = actor->previous;
    *speedX = EMITTER->speed.vy = EMITTER->speed.vz = 0;
    EMITTER->offset.vx = EMITTER->offset.vy = EMITTER->offset.vz = 0;
    if (actor->model == MODEL_HIGHWIND) {
        if (isMoving && WorldHighwindHasRockets() && WorldGetBoarding() >= 0 &&
            DISTANCE(actor->pos.vx, actor->previous.vx) + DISTANCE(actor->pos.vz, actor->previous.vz) > 100) {
            smoke = g_WorldEffectTime % 3;
            flame = g_WorldEffectTime % 6;
            roll = WorldGetCameraRoll();
            EMITTER->position = actor->pos;
            heading = angle + roll * 4;
            EMITTER->offset.vx = 300;
            EMITTER->offset.vy = 400 - (roll < 0 ? 0 : roll);
            EMITTER->offset.vz = -90;
            WorldSpriteCreate(heading, 0, roll * 4 < 200 ? smoke + 36 : smoke + 39, 0);
            WorldSpriteCreate(heading, 0, flame + 50, 0);
            EMITTER->offset.vx = -300;
            EMITTER->offset.vy = (roll > 0 ? 0 : roll) + 400;
            WorldSpriteCreate(heading, 0, roll * 4 > -200 ? smoke + 39 : smoke + 36, 0);
            WorldSpriteCreate(heading, 0, flame + 50, 0);
            EMITTER->offset.vx = 0;
            EMITTER->offset.vy = 300;
            EMITTER->offset.vz = -300;
            WorldSpriteCreate(heading, 0, smoke + 42, 0);
            WorldSpriteCreate(heading, 0, flame + 50, 0);
        }
        if (terrain >= 3 && terrain <= 7 && actor->pos.vy < actor->unk42 + 1000 && actor->frame % 3 == 0) {
            s32 x;
            s32 z;
            EMITTER->offset.vx = EMITTER->offset.vy = EMITTER->offset.vz = 0;
            x = actor->previous.vx;
            EMITTER->speed.vx = (actor->pos.vx - x) >> 1;
            EMITTER->speed.vy = 50;
            EMITTER->speed.vz = (actor->pos.vz - actor->previous.vz) >> 1;
            if (abs(EMITTER->speed.vx) + abs(EMITTER->speed.vz) > 25) {
                EMITTER->position.vx -= EMITTER->speed.vx * 4;
                EMITTER->position.vy = actor->unk42;
                EMITTER->position.vz -= EMITTER->speed.vz * 4;
                WorldSpriteCreate(0, 0x700, 0, 0);
                WorldSpriteCreate(0, 0x900, 1, 0);
            }
        }
    } else if (isMoving && WorldIsChocobo(actor->model) && (actor->frame == 2 || actor->frame == 14) &&
               (CHOCOBO_TRACK_TERRAINS >> terrain) & 1) {
        *speedX = actor->pos.vx - actor->previous.vx;
        EMITTER->speed.vy = 100;
        EMITTER->speed.vz = actor->pos.vz - actor->previous.vz;
        EMITTER->position.vx -= *speedX;
        EMITTER->position.vy += 100;
        EMITTER->position.vz -= EMITTER->speed.vz;
        WorldSpriteCreate(0, 0x800, terrain == TERRAIN_SNOW ? 5 : 6, 50);
    } else if (terrain == TERRAIN_SNOW && WmGetWmId() != 3 && isMoving) {
        if (WmIsModelIdInMask(CHARACTERS, actor->model) && (actor->frame == 1 || actor->frame == 8)) {
            EMITTER->offset.vz = 40;
            WorldSpriteCreate(actor->frame >> 3 ? angle + 0x400 : angle + 0xC00, 0, actor->frame >> 3 ? 2 : 3, 0);
        } else if (WorldIsChocobo(actor->model) && (actor->frame == 1 || actor->frame == 13)) {
            EMITTER->offset.vz = 120;
            WorldSpriteCreate(actor->frame >> 3 ? angle + 0xC00 : angle + 0x400, 0, 4, 0);
        }
    } else if (WmIsModelIdInMask(CHARACTERS, actor->model) && ((terrain & 0xF) == TERRAIN_DESERT || terrain == 28) &&
               (actor->frame == 1 || actor->frame == 8)) {
        EMITTER->speed.vx = 0;
        EMITTER->speed.vy = 20;
        EMITTER->speed.vz = 0;
        WorldSpriteCreate(0, 0, 8, 0);
    } else if (WmIsModelIdInMask(1 << MODEL_TINY_BRONCO, actor->model) && !WmIsPcEntityPosNeedRecalculation()) {
        if (isMoving && actor->frame % 3 == 0) {
            s16* offsetX = &EMITTER->offset.vx;

            *offsetX = 400;
            WorldSpriteCreate(angle, 0, 9, 0);
            *offsetX = -500;
            WorldSpriteCreate(angle, 0, 9, 0);
        }
    } else if (isMoving && (WmIsModelIdInMask(CHARACTERS, actor->model) || WorldIsChocobo(actor->model)) &&
               (terrain == TERRAIN_GRASS || terrain == TERRAIN_JUNGLE) && actor->frame % 3 == 0) {
        EMITTER->position.vy += 300;
        WorldSpriteCreate(angle, 0, 10, 0);
    } else if (WmIsModelIdInMask(CHARACTERS, actor->model) && terrain == TERRAIN_CANYON) {
        if (isMoving && (actor->frame == 1 || actor->frame == 8)) {
            EMITTER->speed.vx = actor->pos.vx - actor->previous.vx;
            EMITTER->speed.vz = actor->pos.vz - actor->previous.vz;
            WorldSpriteCreate(0, 0x800, 12, 0);
        }
    } else if (isMoving && WorldIsChocobo(actor->model) && terrain >= 3 && terrain <= 7 &&
               (actor->frame == 1 || actor->frame == 13)) {
        EMITTER->offset.vz = -100;
        WorldSpriteCreate(angle, 0, 13, 0);
    } else if (isMoving) {
        if (actor->model == MODEL_BUGGY) {
            if ((terrain == TERRAIN_GRASS || terrain == TERRAIN_JUNGLE) && actor->frame % 3 == 0) {
                EMITTER->position.vy += 300;
                WorldSpriteCreate(0, 0, 14, 0);
            } else if (actor->frame % 3 == 0) {
                s16* offsetX;

                kind = terrain == 4 ? 15 : 16;
                offsetX = &EMITTER->offset.vx;
                EMITTER->speed.vy = 20;
                EMITTER->offset.vy = 100;
                EMITTER->offset.vz = -300;
                *offsetX = 150;
                m.t[0] = m.t[1] = m.t[2] = 0;
                SetTransMatrix(&m);
                m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
                m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
                WorldGetBuggyRotation(&rotation);
                RotMatrixY(angle, &m);
                RotMatrixX(rotation.vx, &m);
                RotMatrixZ(rotation.vz, &m);
                SetRotMatrix(&m);
                gte_ldv0(&EMITTER->offset);
                gte_rt();
                gte_stlvnl(&out);
                *offsetX = out.vx;
                EMITTER->offset.vy = out.vy;
                EMITTER->offset.vz = out.vz;
                WorldSpriteCreate(0, 0, kind, 10);
                SetRotMatrix(&m);
                *offsetX = -150;
                EMITTER->offset.vy = 100;
                EMITTER->offset.vz = -300;
                gte_ldv0(&EMITTER->offset);
                gte_rt();
                gte_stlvnl(&out);
                *offsetX = out.vx;
                EMITTER->offset.vy = out.vy;
                EMITTER->offset.vz = out.vz;
                WorldSpriteCreate(0, 0, kind, 10);
            }
        } else if (actor->model == 13) {
            if (WmGetWmId() == 2 && (actor->frame & 7) == 0) {
                EMITTER->offset.vy = 200;
                EMITTER->offset.vz = -400;
                EMITTER->speed.vy = 50;
                WorldSpriteCreate(angle, angle, 17, 0);
            } else if (WmGetWmId() == 0) {
                EMITTER->offset.vy = 240;
                EMITTER->offset.vz = -500;
                WorldSpriteCreate(angle, 0, (g_WorldEffectTime & 3) + 45, 0);
            }
        } else if (actor->model == 30 && (actor->frame & 0xF) == 0) {
            s16* offsetX = &EMITTER->offset.vx;

            *offsetX = 600;
            EMITTER->offset.vy = 1000;
            EMITTER->offset.vz = -400;
            EMITTER->speed.vy = 50;
            WorldSpriteCreate(angle, angle, 17, 0);
            *offsetX = -600;
            EMITTER->offset.vy = 1000;
            EMITTER->offset.vz = -400;
            EMITTER->speed.vy = 50;
            WorldSpriteCreate(angle, angle, 17, 0);
        } else if (actor->model == 8 && (actor->frame & 3) == 0) {
            EMITTER->offset.vz = -700;
            WorldSpriteCreate(angle, 0, 18, 0);
        }
    }
}
