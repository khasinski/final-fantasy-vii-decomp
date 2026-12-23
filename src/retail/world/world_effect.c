//! PSYQ=3.3 CC1=2.6.3
#include "world_sprite.h"

// Starts an effect at the place of an actor
void WorldEffectStart(WorldActor* actor, s32 effect) {
    s32 angle;
    s16* offsetX;
    s16* speedX;
    WorldSpriteFrame* frame;

    EMITTER->angle = actor->angle;
    EMITTER->position = actor->previous;
    EMITTER->speed.vx = EMITTER->speed.vy = EMITTER->speed.vz = 0;
    EMITTER->offset.vx = EMITTER->offset.vy = EMITTER->offset.vz = 0;
    switch (effect) {
    case 20:
    case 21:
    case 22:
        EMITTER->offset.vy = WmGetCameraView() == 0 ? 600 : 300;
        EMITTER->offset.vz = -200;
        WorldSpriteCreate(actor->angle, 0, effect, 0);
        break;
    case 23:
        EMITTER->offset.vy = WmGetCameraView() == 0 ? 600 : 300;
        EMITTER->offset.vz = -200;
        EMITTER->speed.vy = 50;
        WorldSpriteCreate(actor->angle, 0, effect, 0);
        break;
    case 1:
        offsetX = &EMITTER->offset.vx;
        speedX = &EMITTER->speed.vx;
        EMITTER->angle = 0;
        EMITTER->offset.vz = 500;
        EMITTER->speed.vz = 30;
        WorldSpriteCreate(0, 0, 28, 0);
        EMITTER->offset.vz = -500;
        EMITTER->speed.vz = -30;
        WorldSpriteCreate(0, 0, 32, 0);
        EMITTER->offset.vz = 353;
        EMITTER->speed.vz = 21;
        *offsetX = 353;
        *speedX = 21;
        WorldSpriteCreate(0, 0, 35, 0);
        *offsetX = -353;
        *speedX = -21;
        WorldSpriteCreate(0, 0, 29, 0);
        EMITTER->offset.vz = -353;
        EMITTER->speed.vz = -21;
        WorldSpriteCreate(0, 0, 31, 0);
        *offsetX = 353;
        *speedX = 21;
        WorldSpriteCreate(0, 0, 33, 0);
        EMITTER->offset.vz = 0;
        EMITTER->speed.vz = 0;
        *offsetX = 500;
        *speedX = 30;
        WorldSpriteCreate(0, 0, 34, 0);
        *offsetX = -500;
        *speedX = -30;
        WorldSpriteCreate(0, 0, 30, 0);
        break;
    case 2:
        angle = WmRandom() << 4;
        EMITTER->speed.vx = rcos(angle) >> 6;
        EMITTER->speed.vy = 120;
        EMITTER->offset.vz = 500;
        WorldSpriteCreate(angle, 0, 49, 20);
        break;
    case 3:
        EMITTER->offset.vy = 300;
        EMITTER->offset.vz = -1000;
        EMITTER->speed.vy = 20;
        EMITTER->speed.vz = -10;
        WorldSpriteCreate(actor->angle, actor->angle + (WmRandom() - 128) * 8, 56, 1);
        break;
    case 4:
        EMITTER->offset.vx = 30;
        EMITTER->offset.vy = 400;
        EMITTER->offset.vz = 500;
        WorldSpriteCreate(actor->angle, 0, 57, 0);
        frame = &g_WorldSpriteFrames[g_WorldSpriteKinds[57].frame];
        frame->width = frame->height = 11;
        break;
    case 5:
        EMITTER->offset.vx = 30;
        EMITTER->offset.vy = 400;
        EMITTER->offset.vz = 500;
        WorldSpriteCreate(actor->angle, 0, 58, 0);
        break;
#ifndef RETAIL_JP // added after the first release
    case 6:
        EMITTER->speed.vy = 50;
        EMITTER->angle = 0;
        WorldSpriteCreate(0, 0, 7, 0);
        frame = &g_WorldSpriteFrames[g_WorldSpriteKinds[7].frame];
        frame->width = frame->height = 16;
        break;
#endif
    }
}
