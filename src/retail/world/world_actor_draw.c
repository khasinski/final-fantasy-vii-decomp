//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define DEFAULT_SPEED 0x20

extern s16 g_WorldPlayerTilt;
extern s16 g_WorldPlayerTurn;
extern s16 g_WorldPlayerRoll;
extern s32 g_WorldBuggyPitch;
extern s32 g_WorldBuggyRoll;
extern s32 g_WorldGroundHeight;

FieldModel* WmGetModelDataByModelId(s32 model);
s32 WmGetBuggyMoveAnimationId(u8* frame);
s32 WmGetHorizonCurveDrop(s32 x, s32 z);
void WorldGetGroundNormal(VECTOR* normal);
void WmUpdateModelByAnimationFrame(FieldModel* model, WorldActor* actor, s16 animation, s16 frame, SVECTOR* rotation);
void WorldActorStartSprites(WorldActor* actor, s32 isMoving);

#define GET_ANIMATIONS(model) ((FieldModelAnimation*)((model)->modelData + (model)->animationOffset))

// Draws an actor and the one that rides on it
void WorldActorDraw(WorldActor* actor) {
    VECTOR camera;
    SVECTOR rotation;
    VECTOR normal;
    FieldModel* model;
    FieldModel* rider;
    POLY_FT4* shadow;
    s32 distance;
    s32 drop;
    s32 x;
    s32 z;
    s32 offset;
    s16 animation;

    if (actor->flags & ACTOR_HIDDEN) {
        actor->flags &= ~ACTOR_VISIBLE;
    }
    if (actor == NULL || g_WorldPlayer == NULL || !(actor->flags & ACTOR_VISIBLE)) {
        return;
    }
    model = WmGetModelDataByModelId(actor->model);
    if (model == NULL) {
        actor->flags &= ~ACTOR_VISIBLE;
        return;
    }
    rider = NULL;
    if (actor->riding != NULL) {
        rider = WmGetModelDataByModelId(actor->riding->model);
        if (rider == NULL) {
            actor->riding->flags &= ~ACTOR_VISIBLE;
            return;
        }
    }
    distance = 0;
    if (actor->animation != 0) {
        animation = actor->animation < 0 ? 0 : actor->animation;
    } else {
        x = actor->pos.vx - actor->previous.vx > 0 ? actor->pos.vx - actor->previous.vx
                                                   : actor->previous.vx - actor->pos.vx;
        if (x >= WORLD_WIDTH / 2) {
            x = WORLD_WIDTH - x;
        }
        offset = actor->pos.vz - actor->previous.vz > 0 ? actor->pos.vz - actor->previous.vz
                                                        : actor->previous.vz - actor->pos.vz;
        if (offset >= WORLD_HEIGHT / 2) {
            offset = WORLD_HEIGHT - offset;
        }
        distance = x * x + offset * offset;
        animation = distance >= 100;
        if (actor->model == MODEL_BUGGY) {
            actor->speed = (actor == g_WorldPlayer) * DEFAULT_SPEED;
            animation = distance ? WmGetBuggyMoveAnimationId(&actor->frame) : 0;
        } else if (WmIsModelIdInMask(0x2000, actor->model)) {
            actor->speed = distance > 0 ? DEFAULT_SPEED : 0;
        }
    }
    model->kawaiType = -1;
    if (animation >= model->animationCount) {
        animation = model->animationCount - 1;
    }
    if (actor->frame >= GET_ANIMATIONS(model)[animation].frameCount) {
        actor->frame = actor->flags & ACTOR_HOLDS_FRAME ? GET_ANIMATIONS(model)[animation].frameCount - 1 : 0;
    }
    x = z = 0;
    rotation.vx = rotation.vy = rotation.vz = 0;
    drop = 0;
    if (actor->flags & ACTOR_DISABLED && actor == g_WorldPlayer) {
        model->rotationX = g_WorldPlayerTilt - 64;
        model->rotationZ = model->rotationY = 0;
        model->translationX = 0;
        model->translationY = (actor->pos.vy - g_WorldGroundHeight) / 4;
        model->translationZ = 0;
        rotation.vy = g_WorldPlayerTurn + actor->angle + actor->turn;
        rotation.vz = g_WorldPlayerRoll;
    } else {
        WorldGetCameraTarget(&camera);
        x = actor->pos.vx - camera.vx;
        if (x < -WORLD_WIDTH / 2) {
            x += WORLD_WIDTH;
        } else if (x >= WORLD_WIDTH / 2) {
            x -= WORLD_WIDTH;
        }
        model->translationX = x / 4;
        z = actor->pos.vz - camera.vz;
        if (z < -WORLD_HEIGHT / 2) {
            z += WORLD_HEIGHT;
        } else if (z >= WORLD_HEIGHT / 2) {
            z -= WORLD_HEIGHT;
        }
        model->translationZ = z / 4;
        if (actor != g_WorldPlayer) {
            drop = WmGetHorizonCurveDrop(x, z);
        }
        offset = actor->pos.vy - g_WorldGroundHeight + actor->offsetY;
        model->translationY = (offset - drop) / 4;
        model->rotationX = 192;
        model->rotationY = (actor->angle + (s16)actor->turn) >> 4;
        model->rotationZ = 0;
    }
    if (rider != NULL) {
        rider->translationX = model->translationX;
        rider->translationY = model->translationY;
        rider->translationZ = model->translationZ;
        rider->rotationX = model->rotationX;
        rider->rotationY = model->rotationY;
        rider->rotationZ = model->rotationZ;
    }
    if (actor->model == MODEL_BUGGY) {
        s32 frame = actor->frame;

        if (g_WorldPlayer->model == actor->model && g_WorldPlayer->flags & ACTOR_MOVED) {
            WorldGetGroundNormal(&normal);
            g_WorldBuggyPitch = (g_WorldBuggyPitch * 3 - WmGetRotFromVector(normal.vz, -normal.vy)) >> 2;
            g_WorldBuggyRoll = (g_WorldBuggyRoll * 3 - WmGetRotFromVector(normal.vx, -normal.vy)) >> 2;
        }
        rotation.vx = g_WorldBuggyPitch;
        rotation.vz = g_WorldBuggyRoll;
        WmUpdateModelByAnimationFrame(model, actor, animation, frame, &rotation);
    } else {
        WmUpdateModelByAnimationFrame(model, actor, animation, actor->frame, &rotation);
    }
    if (rider != NULL) {
        if (actor->model == MODEL_HIGHWIND) {
            if (actor->riding != NULL) {
                WmUpdateModelByAnimationFrame(rider, NULL, 0, actor->riding->frame, &rotation);
            }
        } else {
            WmUpdateModelByAnimationFrame(rider, NULL, animation ? 3 : 2, actor->frame, &rotation);
        }
    }
    WorldActorStartSprites(actor, actor->flags & ACTOR_MOVED);
    if (actor->speed >> 4) {
        actor->frame += (actor->frameTime += g_WorldFrameSteps) / (actor->speed >> 4);
        actor->frameTime %= actor->speed >> 4;
    }
    if (actor->model == MODEL_HIGHWIND) {
        if (actor->flags & ACTOR_DISABLED) {
            actor->speed = DEFAULT_SPEED;
        } else if (actor->speed) {
            actor->speed++;
        }
        if (distance >= 200 && actor->riding != NULL) {
            if (++actor->riding->frame >= GET_ANIMATIONS(rider)->frameCount) {
                actor->riding->frame = 0;
            }
        }
    } else if (actor->model == MODEL_TINY_BRONCO) {
        if (actor == g_WorldPlayer) {
            actor->speed = DEFAULT_SPEED;
        } else if (actor->speed) {
            actor->speed++;
        }
    }
    shadow = &actor->shadow[WmGetCurrRenderBufferId()];
    rotation.vx = rotation.vz = 0;
    if (actor->model == MODEL_HIGHWIND) {
        rotation.vx = -10;
        rotation.vz = 80;
    } else if (actor->model == MODEL_ULTIMATE_WEAPON) {
        rotation.vz = -360;
    }
    WmRotateVectorByYAngle(&rotation, actor->angle + actor->turn + WorldGetCameraRoll() * 4);
    shadow->pad1 = x + rotation.vx;
    actor->unk48 = actor->unk42 - drop;
    shadow->pad2 = z + rotation.vz;
}
