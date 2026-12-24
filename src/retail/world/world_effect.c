//! PSYQ=3.3 CC1=2.6.3
#include "world_sprite.h"

void WmDrawBillboardSprites(void);
WorldActor* WmGetActiveEntity(s32 model);
void WorldSpritesUpdate(void);

void ResetEffectState(void) {
    WorldSpriteFrame* frame;

    EMITTER_SPEED->vx = 0;
    EMITTER_SPEED->vy = 50;
    EMITTER_SPEED->vz = 0;
    EMITTER_ANGLE = 0;
    WmGetPosFromPcEntity(EMITTER_POSITION);
    EMITTER_OFFSET->vx = EMITTER_OFFSET->vy = EMITTER_OFFSET->vz = 0;
    WorldSpriteCreate(0, 0, 7, 0);
    frame = &g_WorldSpriteFrames[g_WorldSpriteKinds[7].frame];
    frame->width = frame->height = 16;
}

// Starts an effect at the place of an actor
void WorldEffectStart(WorldActor* actor, s32 effect) {
    s32 angle;
    WorldSpriteFrame* frame;

    EMITTER_ANGLE = actor->angle;
    *EMITTER_POSITION = actor->previous;
    EMITTER_SPEED->vx = EMITTER_SPEED->vy = EMITTER_SPEED->vz = 0;
    EMITTER_OFFSET->vx = EMITTER_OFFSET->vy = EMITTER_OFFSET->vz = 0;
    switch (effect) {
    case 20:
    case 21:
    case 22:
        EMITTER_OFFSET->vy = WmGetCameraView() == VIEW_HIGH ? 600 : 300;
        EMITTER_OFFSET->vz = -200;
        WorldSpriteCreate(actor->angle, 0, effect, 0);
        break;
    case 23:
        EMITTER_OFFSET->vy = WmGetCameraView() == VIEW_HIGH ? 600 : 300;
        EMITTER_OFFSET->vz = -200;
        EMITTER_SPEED->vy = 50;
        WorldSpriteCreate(actor->angle, 0, effect, 0);
        break;
    case 1:
        EMITTER_ANGLE = 0;
        EMITTER_OFFSET->vz = 500;
        EMITTER_SPEED->vz = 30;
        WorldSpriteCreate(0, 0, 28, 0);
        EMITTER_OFFSET->vz = -500;
        EMITTER_SPEED->vz = -30;
        WorldSpriteCreate(0, 0, 32, 0);
        EMITTER_OFFSET->vz = 353;
        EMITTER_SPEED->vz = 21;
        EMITTER_OFFSET->vx = 353;
        EMITTER_SPEED->vx = 21;
        WorldSpriteCreate(0, 0, 35, 0);
        EMITTER_OFFSET->vx = -353;
        EMITTER_SPEED->vx = -21;
        WorldSpriteCreate(0, 0, 29, 0);
        EMITTER_OFFSET->vz = -353;
        EMITTER_SPEED->vz = -21;
        WorldSpriteCreate(0, 0, 31, 0);
        EMITTER_OFFSET->vx = 353;
        EMITTER_SPEED->vx = 21;
        WorldSpriteCreate(0, 0, 33, 0);
        EMITTER_OFFSET->vz = 0;
        EMITTER_SPEED->vz = 0;
        EMITTER_OFFSET->vx = 500;
        EMITTER_SPEED->vx = 30;
        WorldSpriteCreate(0, 0, 34, 0);
        EMITTER_OFFSET->vx = -500;
        EMITTER_SPEED->vx = -30;
        WorldSpriteCreate(0, 0, 30, 0);
        break;
    case 2:
        angle = WmRandom() << 4;
        EMITTER_SPEED->vx = rcos(angle) >> 6;
        EMITTER_SPEED->vy = 120;
        EMITTER_OFFSET->vz = 500;
        WorldSpriteCreate(angle, 0, 49, 20);
        break;
    case 3:
        EMITTER_OFFSET->vy = 300;
        EMITTER_OFFSET->vz = -1000;
        EMITTER_SPEED->vy = 20;
        EMITTER_SPEED->vz = -10;
        WorldSpriteCreate(actor->angle, actor->angle + (WmRandom() - 128) * 8, 56, 1);
        break;
    case 4:
        EMITTER_OFFSET->vx = 30;
        EMITTER_OFFSET->vy = 400;
        EMITTER_OFFSET->vz = 500;
        WorldSpriteCreate(actor->angle, 0, 57, 0);
        frame = &g_WorldSpriteFrames[g_WorldSpriteKinds[57].frame];
        frame->width = frame->height = 11;
        break;
    case 5:
        EMITTER_OFFSET->vx = 30;
        EMITTER_OFFSET->vy = 400;
        EMITTER_OFFSET->vz = 500;
        WorldSpriteCreate(actor->angle, 0, 58, 0);
        break;
#ifndef RETAIL_JP // added after the first release
    case 6:
        EMITTER_SPEED->vy = 50;
        EMITTER_ANGLE = 0;
        WorldSpriteCreate(0, 0, 7, 0);
        frame = &g_WorldSpriteFrames[g_WorldSpriteKinds[7].frame];
        frame->width = frame->height = 16;
        break;
#endif
    }
}

void WorldSmokeStart(s32 slot, u8 model, u8 effect, u8 interval) {
    WorldSmoke* smoke = &g_WorldSmoke[slot];

    smoke->model = model;
    smoke->effect = effect;
    smoke->interval = interval;
    smoke->timer = 0;
}

void WorldSmokeStop(s32 slot) { g_WorldSmoke[slot].interval = 0; }

void WmUpdateEffects(void) {
    WorldSmoke* smoke;
    WorldSprite* last;
    WorldSprite* first;

    if (g_WorldFinishedSprites != NULL) {
        last = g_WorldLastFinishedSprite;
        if (last != NULL) {
            first = g_WorldFreeSprites;
            g_WorldFreeSprites = g_WorldFinishedSprites;
            g_WorldFinishedSprites = g_WorldLastFinishedSprite = NULL;
            last->next = first;
        }
    }
    WmDrawBillboardSprites();
    WorldSpritesUpdate();
    for (smoke = g_WorldSmoke; smoke < &g_WorldSmoke[LEN(g_WorldSmoke)]; smoke++) {
        if (smoke->interval > 0 && smoke->timer-- < 2) {
            if (WmSetActiveEntityWithModelId(smoke->model)) {
                smoke->timer = smoke->interval;
                WorldEffectStart(WmGetActiveEntity(smoke->model), smoke->effect);
            } else {
                smoke->interval = 0;
            }
        }
    }
}
