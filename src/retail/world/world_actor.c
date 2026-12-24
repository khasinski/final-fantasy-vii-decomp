//! PSYQ=3.3 CC1=2.6.3
#include "world_chunk.h"

#define HEIGHT_FRAMES 30
#define MIN_HEIGHT_CHANGE 50
#define NUM_ACTORS 16
#define IS_CHOCOBO(model)                                                                                              \
    ((model) == MODEL_WILD_CHOCOBO || (model) == MODEL_CHOCOBO || (model) == MODEL_FIRST_CHOCOBO ||                    \
     (model) == MODEL_SECOND_CHOCOBO)

extern WorldActor g_WorldActorPool[NUM_ACTORS];
extern WorldActor* g_WorldFreeActors;
extern WorldActor g_WorldPropellers; // of the Highwind
extern s32 g_WorldHeightFrames;
extern s32 g_WorldFloatDepth; // of a chocobo in the water, 0 or less

void WmCleanEntityStruct(WorldActor* actor);
void WmCreateShadowPacket(POLY_FT4* shadow, RECT* rect);
void WmLoopCoordsAroundWorld(VECTOR* position);
void WmRestoreEntityPosAndDirFromSavemap(WorldActor* actor);
void WmShowAllModelParts(FieldModel* model);

// Forgets the loaded blocks from slot on and all that wait, and returns the memory from slot on
u8* WmReserveMapBuffer(s16 slot) {
    WorldBlock* block;
    WorldBlock* last;
    WorldBlock* previous;

    if (g_WorldMapLoadingOn != 0) {
        WmDebugError(14);
    }
    last = NULL;
    for (block = g_WorldWaitingBlockRequests; block != NULL; block = block->next) {
        last = block;
    }
    previous = NULL;
    if (last != NULL) {
        last->next = g_WorldFreeBlockRequests;
        g_WorldFreeBlockRequests = g_WorldWaitingBlockRequests;
        g_WorldWaitingBlockRequests = NULL;
    }
    for (last = g_WorldWaitingBlocks; last != NULL; last = last->next) {
        previous = last;
    }
    if (previous != NULL) {
        previous->next = g_WorldFreeBlocks;
        g_WorldFreeBlocks = g_WorldWaitingBlocks;
        g_WorldWaitingBlocks = NULL;
    }
    previous = NULL;
    last = g_WorldLoadedBlocks;
    while (last != NULL) {
        if (last >= &g_WorldBlocks[slot]) {
            if (previous != NULL) {
                previous->next = last->next;
            } else {
                g_WorldLoadedBlocks = last->next;
            }
            last->next = g_WorldFreeBlocks;
            g_WorldFreeBlocks = last;
            if (previous != NULL) {
                last = previous->next;
            } else {
                last = g_WorldLoadedBlocks;
            }
        } else {
            previous = last;
            last = last->next;
        }
    }
    return slot * BLOCK_BYTES + g_WorldBlockData;
}

void WorldPlayerStepForward(s32 distance) {
    g_WorldPlayerStep = STEP_REQUESTED;
    g_WorldPlayerStepDistance = distance;
}

void WmSetWorldProgress(s32 progress) { g_WorldProgress = progress; }

void WorldGetGroundNormal(VECTOR* normal) {
    u8* vertices;
    SVECTOR* normals;
    SVECTOR* a;
    SVECTOR* b;
    SVECTOR* c;

    vertices = g_WorldPlayerTriangle->vertices;
    normals = g_WorldPlayerChunk->normals;
    // An index gives the sum in the other order
    a = (SVECTOR*)(vertices[0] * sizeof(SVECTOR) + (s32)normals);
    b = (SVECTOR*)(vertices[1] * sizeof(SVECTOR) + (s32)normals);
    c = (SVECTOR*)(vertices[2] * sizeof(SVECTOR) + (s32)normals);
    normal->vx = a->vx + b->vx + c->vx;
    normal->vy = a->vy + b->vy + c->vy;
    normal->vz = a->vz + b->vz + c->vz;
}

void WmInitAllEntityStructs(WorldSavedActor* saved) {
    s32 i;

    for (i = 0; i < NUM_ACTORS - 1; i++) {
        g_WorldActorPool[i].next = &g_WorldActorPool[i + 1];
    }
    g_WorldActorPool[i].next = NULL;
    g_WorldFreeActors = g_WorldActorPool;
    g_WorldActors = g_WorldActiveActor = g_WorldPlayer = NULL;

    WmCleanEntityStruct(&g_WorldSystemActor);
    WmCleanEntityStruct(&g_WorldPropellers);
    g_WorldPropellers.model = MODEL_PROPELLERS;
    g_WorldSystemActor.next = NULL;
    g_WorldPropellers.next = NULL;
    WorldPlayerSetTilt(0, 0, 0);
    g_WorldSavedActors = saved;
    g_WorldBuggyPitch = g_WorldBuggyRoll = 0;
    g_WorldHeightStep = g_WorldHeightFrames = g_WorldFloatDepth = 0;
}

WorldActor* WmInsertInEntityStructList(void) {
    WorldActor* actor;
    WorldActor* first;
    WorldActor* next;

    actor = g_WorldFreeActors;
    if (actor == NULL) {
        WmDebugError(50);
    }
    next = actor->next;
    first = g_WorldActors;
    g_WorldActiveActor = actor;
    g_WorldActors = actor;
    g_WorldFreeActors = next;
    actor->next = first;
    WmCleanEntityStruct(actor);
    return actor;
}

void WorldActorsResetKawai(void) {
    WorldActor* actor;

    for (actor = g_WorldActors; actor != NULL; actor = actor->next) {
        actor->kawaiType = KAWAI_NONE;
    }
}

void WmCleanEntityStruct(WorldActor* actor) {
    WorldActor** word;

    actor->kawaiType = KAWAI_NONE; // lost: the loop sets it to 0

    for (word = &actor->collide; word < (WorldActor**)(actor + 1); word++) {
        *word = NULL;
    }
}

void WorldActorFree(WorldActor* actor) {
    WorldActor* first;

    WmUnlinkEntityFromAll(actor);
    first = g_WorldFreeActors;
    g_WorldFreeActors = actor;
    actor->next = first;
}

void WmUnlinkEntityFromAll(WorldActor* actor) {
    WorldActor* other;
    WorldActor* previous;
    FieldModel* model;

    if (actor == g_WorldActiveActor) {
        g_WorldActiveActor = NULL;
    }
    if (actor == g_WorldPlayer) {
        g_WorldPlayer = NULL;
    }
    for (other = g_WorldActors; other != NULL; other = other->next) {
        if (other->collide == actor) {
            other->collide = NULL;
        }
        if (other->riding == actor) {
            other->riding = NULL;
        }
    }
    previous = NULL;
    for (other = g_WorldActors; other != NULL; other = other->next) {
        if (other == actor) {
            break;
        }
        previous = other;
    }
    if (other != NULL) {
        if (previous != NULL) {
            previous->next = other->next;
        } else {
            g_WorldActors = other->next;
        }
    }
    if (other != NULL) {
        other->next = NULL;
    }
    model = WmGetModelDataByModelId(actor->model);
    if (model != NULL && model->kawaiType == KAWAI_CLIP_PLANE) {
        WmShowAllModelParts(model);
        actor->kawaiType = KAWAI_NONE;
    }
}

void WmInsertStructInEntityStructList(WorldActor* actor) {
    WorldActor* first;

    if ((actor != NULL) && (actor->next == NULL)) {
        first = g_WorldActors;
        g_WorldActors = actor;
        actor->next = first;
    }
}

// Is there a member of the party besides the leader, or one of the two chocobos that came with them?
s32 WorldHasMembers(void) {
    WorldActor* actor;

    for (actor = g_WorldActors; actor != NULL && actor->model < MODEL_MEMBERS; actor = actor->next)
        ;
    return actor != NULL;
}

void WmLinkPcToActiveEntity(void) {
    WorldActor* player;

    player = g_WorldPlayer;
    if ((player != NULL) && (g_WorldActiveActor != NULL) && (g_WorldActiveActor->riding == NULL)) {
        WmUnlinkEntityFromAll(player);
        g_WorldActiveActor->riding = player;
        g_WorldPlayer = g_WorldActiveActor;
    }
}

void WorldPlayerLeaveVehicle(void) {
    WorldActor* rider;
    WorldActor* vehicle;
    u16 turn;

    if (g_WorldPlayer == NULL) {
        return;
    }
    rider = g_WorldPlayer->riding;
    if (rider != NULL) {
        WmInsertStructInEntityStructList(rider);
        rider->collide = g_WorldPlayer;
        rider->pos = g_WorldPlayer->pos;
        rider->previous = g_WorldPlayer->previous;
        rider->direction = g_WorldPlayer->direction;
        rider->walkDirection = g_WorldPlayer->walkDirection;
        rider->angle = g_WorldPlayer->angle;
        turn = g_WorldPlayer->turn;
        rider->flags |= ACTOR_VISIBLE;
        vehicle = g_WorldPlayer;
        g_WorldPlayer = rider;
        rider->turn = turn;
        vehicle->riding = NULL;
    }
}

void WorldActorPutDownRider(void) {
    WorldActor* rider;
    WorldActor* vehicle;
    u16 turn;

    if (g_WorldActiveActor == NULL) {
        return;
    }
    rider = g_WorldActiveActor->riding;
    if (rider != NULL) {
        WmInsertStructInEntityStructList(rider);
        rider->collide = g_WorldActiveActor;
        rider->pos = g_WorldActiveActor->pos;
        rider->previous = g_WorldActiveActor->previous;
        rider->direction = g_WorldActiveActor->direction;
        rider->walkDirection = g_WorldActiveActor->walkDirection;
        rider->angle = g_WorldActiveActor->angle;
        turn = g_WorldActiveActor->turn;
        rider->flags |= ACTOR_VISIBLE;
        vehicle = g_WorldActiveActor;
        g_WorldActiveActor = rider;
        rider->turn = turn;
        vehicle->riding = NULL;
    }
}

s32 WorldActorHasRider(void) { return g_WorldActiveActor == NULL ? 0 : g_WorldActiveActor->riding != NULL; }

void WmUnlinkPcEntityFromAll(void) {
    if (g_WorldPlayer) {
        WorldActorFree(g_WorldPlayer);
    }
}

void WmUnlinkActiveEntityFromAll(void) {
    if (g_WorldActiveActor) {
        WorldActorFree(g_WorldActiveActor);
    }
}

void WorldPlayerRemoveRider(void) {
    WorldActor* rider;

    if (g_WorldPlayer == NULL) {
        return;
    }
    rider = g_WorldPlayer->riding;
    if (rider != NULL) {
        WorldActorFree(rider);
        g_WorldPlayer->riding = NULL;
    }
}

void WorldActorRemoveRider(void) {
    WorldActor* rider;

    if (g_WorldActiveActor == NULL) {
        return;
    }
    rider = g_WorldActiveActor->riding;
    if (rider != NULL) {
        WorldActorFree(rider);
        g_WorldActiveActor->riding = NULL;
    }
}

void WorldActorsForgetChunk(s16 x, s16 z) {
    WorldActor* actor;
    WorldStoredTriangle* triangle;

    for (actor = g_WorldActors; actor != NULL; actor = actor->next) {
        for (triangle = actor->triangles; triangle < &actor->triangles[LEN(actor->triangles)]; triangle++) {
            if ((triangle->x == x) && (triangle->z == z)) {
                triangle->tri = NULL;
            }
        }
    }
}

void WmSetPcEntityAsActiveEntity(void) {
    if (g_WorldPlayer != NULL) {
        g_WorldActiveActor = g_WorldPlayer;
    }
}

void WmSetActiveEntityAsPcEntity(void) {
    if (g_WorldActiveActor != NULL) {
        g_WorldPlayer = g_WorldActiveActor;
    }
}

WorldStoredTriangle* WorldPlayerGetTriangles(void) { return g_WorldPlayer != NULL ? g_WorldPlayer->triangles : NULL; }

s32 WmGetModelIdFromActiveEntity(void) { return g_WorldActiveActor != NULL ? g_WorldActiveActor->model : 0; }

s32 WmGetModelIdFromPcEntity(void) { return g_WorldPlayer != NULL ? g_WorldPlayer->model : 0; }

// The model is not used: the only caller has made its actor the active one
WorldActor* WmGetActiveEntity(s32 model) { return g_WorldActiveActor; }

s32 WmIsPcEntityModelInMask(s32 mask) {
    return g_WorldPlayer != NULL && g_WorldPlayer->model < NUM_MAP_MODELS ? (mask >> g_WorldPlayer->model) & 1 : 0;
}

// Never called
s32 WmIsActiveEntityModelInMask(s32 mask) {
    return g_WorldActiveActor != NULL && g_WorldActiveActor->model < NUM_MAP_MODELS
               ? (mask >> g_WorldActiveActor->model) & 1
               : 0;
}

s32 WmIsModelIdInMask(s32 mask, u8 model) { return model >= NUM_MAP_MODELS ? 0 : (mask >> model) & 1; }

s32 WorldIsPlayerOnChocobo(void) {
    s32 isChocobo;

    if (g_WorldPlayer != NULL) {
        isChocobo = 0;
        if (IS_CHOCOBO(g_WorldPlayer->model)) {
            isChocobo = 1;
        }
    } else {
        isChocobo = 0;
    }
    return isChocobo;
}

s32 WorldActorIsChocobo(void) {
    s32 isChocobo;

    if (g_WorldActiveActor != NULL) {
        isChocobo = 0;
        if (IS_CHOCOBO(g_WorldActiveActor->model)) {
            isChocobo = 1;
        }
    } else {
        isChocobo = 0;
    }
    return isChocobo;
}

s32 WorldModelIsChocobo(u8 model) { return IS_CHOCOBO(model); }

void WmInitActiveEntityStruct(s32 model) {
    RECT rect;

    if (g_WorldActiveActor != NULL) {
        g_WorldActiveActor->model = model;
        switch (model) {
        case MODEL_TINY_BRONCO:
        case MODEL_SUBMARINE:
        case 28:
            break; // rect stays without values, but no shadow of these is drawn
        case MODEL_HIGHWIND:
            if (WorldIsHighwindRefitted() == 0) {
                g_WorldActiveActor->riding = &g_WorldPropellers;
            }

            rect.x = 24;
            rect.y = 72;
            rect.w = 14;
            rect.h = 31;
            break;
        case MODEL_DIAMOND_WEAPON:
            rect.x = 144;
            rect.w = 15;
            rect.h = 15;
            rect.y = 0;
            g_WorldActiveActor->frameDuration = 4 * DEFAULT_FRAME_DURATION;
            break;
        case MODEL_ULTIMATE_WEAPON:
            rect.y = 56;
            rect.w = 23;
            rect.h = 47;
            rect.x = 0;
            g_WorldActiveActor->frameDuration = DEFAULT_FRAME_DURATION;
            break;
        case MODEL_WILD_CHOCOBO:
            WmApplyModelLightingById(MODEL_WILD_CHOCOBO, 0);
            // fallthrough
        default:
            rect.x = 24;
            rect.y = 56;
            rect.w = 15;
            rect.h = 15;
            g_WorldActiveActor->frameDuration = DEFAULT_FRAME_DURATION;
        }
        WmCreateShadowPacket(g_WorldActiveActor->shadow, &rect);
        WmRestoreEntityPosAndDirFromSavemap(g_WorldActiveActor);
    }
}

void WmSetActiveEntityDirectionAndRot(s16 angle) {
    if (g_WorldActiveActor != NULL) {
        g_WorldActiveActor->direction = angle;
        g_WorldActiveActor->walkDirection = angle;
        g_WorldActiveActor->turn = 0;
    }
}

// Never called
void WorldPlayerSetDirectionAndTurn(s16 angle) {
    if (g_WorldPlayer != NULL) {
        g_WorldPlayer->direction = angle;
        g_WorldPlayer->walkDirection = angle;
        g_WorldPlayer->turn = 0;
    }
}

void WmSetActiveEntityDirection(s16 angle) {
    if (g_WorldActiveActor != NULL) {
        g_WorldActiveActor->direction = angle;
        g_WorldActiveActor->walkDirection = angle;
    }
}

void WorldActorSetAngle(s16 angle) {
    if (g_WorldActiveActor != NULL) {
        g_WorldActiveActor->direction = angle;
        g_WorldActiveActor->angle = angle;
        g_WorldActiveActor->walkDirection = angle;
        g_WorldActiveActor->turn = 0;
    }
}

void WorldActorTurnTo(WorldActor* actor, s16 direction) {
    s16 straight;
    s16 toLower;
    s16 toHigher;
    s16 target;
    u32 angle;

    target = direction;
    if (actor == NULL) {
        return;
    }
    if (direction < 0) {
        target = direction + FULL_TURN;
    }
    straight = actor->angle - target > 0 ? actor->angle - target : target - actor->angle;
    // The ways to the same direction one turn lower and one turn higher
    toLower = abs(actor->angle - target + FULL_TURN);
    toHigher =
        actor->angle - target - FULL_TURN > 0 ? actor->angle - target - FULL_TURN : FULL_TURN - (actor->angle - target);
    if (straight > toLower) {
        if (toLower > toHigher) {
            target += FULL_TURN;
        } else {
            target -= FULL_TURN;
        }
    } else if (toHigher < straight) {
        target += FULL_TURN;
    }
    if (g_WorldFrameSteps == 1) {
        angle = (u32)(actor->angle * 7 + target) >> 3;
    } else {
        angle = (u32)(actor->angle * 3 + target) >> 2;
    }
    actor->angle = angle;
    if ((s16)angle < 0) {
        actor->angle = angle + FULL_TURN;
    } else if ((s16)angle >= FULL_TURN) {
        actor->angle = angle - FULL_TURN;
    }
}

void WorldActiveActorTurnTo(s16 direction) { WorldActorTurnTo(g_WorldActiveActor, direction); }

// Never called
void WorldPlayerTurnTo(s16 direction) { WorldActorTurnTo(g_WorldPlayer, direction); }

void WorldActorBlendTurn(s16 turn) {
    WorldActor* actor;
    u32 blend;

    if (g_WorldActiveActor == NULL) {
        return;
    }
    actor = g_WorldActiveActor;
    if (g_WorldFrameSteps == 1) {
        if (actor->flags & ACTOR_MOVED) {
            blend = (u32)(((s16)actor->turn * 15) + turn) >> 4;
        } else {
            blend = (u32)(((s16)actor->turn * 3) + turn) >> 2;
        }
    } else if (actor->flags & ACTOR_MOVED) {
        blend = (u32)(((s16)actor->turn * 7) + turn) >> 3;
    } else {
        blend = (u32)((s16)actor->turn + turn) >> 1;
    }
    actor->turn = blend;
}

s16 WmGetActiveEntityTotalRot(void) {
    return g_WorldActiveActor == NULL ? 0 : g_WorldActiveActor->angle + g_WorldActiveActor->turn;
}

s16 WmGetPcEntityTotalRot(void) { return g_WorldPlayer == NULL ? 0 : g_WorldPlayer->angle + g_WorldPlayer->turn; }

void WmAddToActiveEntityY(s32 distance) {
    if (g_WorldActiveActor != NULL) {
        g_WorldActiveActor->pos.vy += distance;
    }
}

s32 WorldActorIsMoving(void) { return g_WorldActiveActor == NULL ? 0 : g_WorldActiveActor->flags & ACTOR_MOVED; }

s32 WmIsPcEntityMoving(void) { return g_WorldPlayer == NULL ? 0 : g_WorldPlayer->flags & ACTOR_MOVED; }

void WorldPlayerSetFlying(s32 flies) {
    u8 flags;
    WorldActor* player;

    player = g_WorldPlayer;

    if (player != NULL) {
        if (flies) {
            flags = player->flags | ACTOR_FLIES;
        } else {
            flags = player->flags & ~ACTOR_FLIES;
        }
        player->flags = flags;
    }
}

s32 WorldPlayerIsFlying(void) { return g_WorldPlayer == NULL ? 0 : (g_WorldPlayer->flags & ACTOR_FLIES) != 0; }

s32 WmGetPcEntityOriginalY(void) { return g_WorldPlayer == NULL ? 0 : g_WorldPlayer->ground; }

s32 WmSetActiveEntityWithModelId(s32 model) {
    WorldActor* actor;

    for (actor = g_WorldActors; actor != NULL && actor->model != model; actor = actor->next)
        ;
    if (actor != NULL) {
        g_WorldActiveActor = actor;
    }
    return actor != NULL;
}

void WmSetCollidingActorAsActiveEntity(void) {
    if (g_WorldPlayer != NULL && g_WorldPlayer->collide != NULL) {
        g_WorldActiveActor = g_WorldPlayer->collide;
    }
}

s32 WmIsActiveEntitySeparateFromPcEntity(void) {
    return g_WorldPlayer != NULL && g_WorldActiveActor != NULL && g_WorldPlayer != g_WorldActiveActor &&
           !(g_WorldActiveActor->flags & ACTOR_IGNORED);
}

void WmSetPcEntityModelId(s8 model) {
    if (g_WorldPlayer) {
        g_WorldPlayer->model = model;
    }
}

void WmSetPcEntityTerrainData(s16 walkmesh) {
    if (g_WorldPlayer) {
        g_WorldPlayer->walkmesh = walkmesh;
    }
}

s32 WmGetPcEntityTerrainId(void) { return g_WorldPlayer == NULL ? 0 : TERRAIN(g_WorldPlayer->walkmesh); }

s32 WmGetPcEntityWalkmeshRegion(void) { return g_WorldPlayer == NULL ? 0 : (g_WorldPlayer->walkmesh >> 9) & 0x1F; }

u32 WmGetPcEntityWalkmeshFlag(void) { return g_WorldPlayer == NULL ? 0 : (u16)g_WorldPlayer->walkmesh >> 0xF; }

s32 WmGetPcEntityWalkmeshKind(void) { return g_WorldPlayer == NULL ? 0 : (g_WorldPlayer->walkmesh >> 5) & 7; }

s32 WmGetModelYOffset(s32 walkmesh, s32 model) {
    s32 id = model & 0xFF;
    s32 terrain = TERRAIN(walkmesh);
    s32 target;

    switch (id) {
    case MODEL_CARGO_SHIP:
        return -15;
    case MODEL_SUBMARINE:
        return -240;
    case MODEL_CHOCOBO:
        if ((terrain >= TERRAIN_SEA && terrain <= 6) || terrain == 26) {
            if (g_WorldPlayer->flags & ACTOR_MOVED) {
                if (g_WorldFloatDepth >= 0) {
                    return g_WorldFloatDepth;
                }
                g_WorldFloatDepth += 20;
                if (g_WorldFloatDepth > 0) {
                    g_WorldFloatDepth = 0;
                }
                return g_WorldFloatDepth;
            }
            target = (terrain == TERRAIN_FORD || terrain == 6) ? -50 : -250;
            if (target < g_WorldFloatDepth) {
                g_WorldFloatDepth -= 10;
            } else if (g_WorldFloatDepth < target - 20) {
                g_WorldFloatDepth = target;
            }
            return g_WorldFloatDepth;
        }
        g_WorldFloatDepth = 0;
        break;
    case MODEL_NEVER_SINKS:
        return 0;
    }
    if (terrain != TERRAIN_FOREST && terrain != TERRAIN_JUNGLE) {
        if (terrain == TERRAIN_FORD || terrain == TERRAIN_MARSH) {
            return -64;
        }
        return 0;
    }
    return -192;
}

void WmSetActorPos(WorldActor* actor, VECTOR* position) {
    if (position != NULL && actor != NULL) {
        WmLoopCoordsAroundWorld(position);
        if (actor->flags & ACTOR_FLIES) {
            actor->pos.vx = position->vx;
            actor->pos.vz = position->vz;
        } else {
            actor->pos = *position;
            actor->pos.vy += WmGetModelYOffset(actor->walkmesh, actor->model);
        }
        actor->ground = position->vy;
        actor->flags = actor->pos.vx != actor->previous.vx || actor->pos.vz != actor->previous.vz
                           ? actor->flags | ACTOR_MOVED
                           : actor->flags & ~ACTOR_MOVED;
    }
}

void WmSetActiveEntityPos(VECTOR* position) { WmSetActorPos(g_WorldActiveActor, position); }

void WmSetPcEntityPos(VECTOR* position) { WmSetActorPos(g_WorldPlayer, position); }

void WmSetPcEntityPosAndAltPos(VECTOR* position) {
    WmSetActorPos(g_WorldPlayer, position);
    if (g_WorldPlayer != NULL) {
        g_WorldPlayer->previous = g_WorldPlayer->pos;
    }
}

// Moves the player. In a forest and for HEIGHT_FRAMES moves after it a change of the height by more than
// MIN_HEIGHT_CHANGE, up or down, is made step by step, each twice as large as the last one
void WorldPlayerSetPosition(VECTOR* position) {
    s32 terrain;
    s32 height;
    s32 isHigher;
    s32 isNotHigher;

    terrain = WmGetPcEntityTerrainId();
    WmSetActorPos(g_WorldPlayer, position);
    if (terrain == TERRAIN_FOREST || terrain == TERRAIN_JUNGLE) {
        g_WorldHeightFrames = HEIGHT_FRAMES;
    } else if (terrain == 2 || terrain == 12) {
        g_WorldHeightFrames = 0;
    }
    if (!(g_WorldPlayer->flags & ACTOR_FLIES) && g_WorldHeightFrames) {
        g_WorldHeightFrames -= g_WorldPlayer->flags & ACTOR_MOVED;
        if (g_WorldHeightStep) {
            isHigher = g_WorldPlayer->pos.vy > g_WorldPlayer->previous.vy;
            if (g_WorldHeightStep > 0 ? (isNotHigher = g_WorldPlayer->pos.vy <= g_WorldPlayer->previous.vy) != 0
                                    : isHigher) {
                g_WorldHeightStep = 0;
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
            } else if (g_WorldPlayer->flags & ACTOR_MOVED) {
                if (g_WorldPlayer->pos.vy > g_WorldPlayer->previous.vy) {
                    if (g_WorldHeightStep < g_WorldPlayer->pos.vy - g_WorldPlayer->previous.vy) {
                        g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy + g_WorldHeightStep;
                        g_WorldHeightStep *= 2;
                    } else {
                        g_WorldHeightStep = 0;
                    }
                } else if (g_WorldPlayer->pos.vy - g_WorldPlayer->previous.vy < g_WorldHeightStep) {
                    g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy + g_WorldHeightStep;
                    g_WorldHeightStep *= 2;
                } else {
                    g_WorldHeightStep = 0;
                }
            } else {
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
            }
        } else {
            height = g_WorldPlayer->pos.vy - g_WorldPlayer->previous.vy;
            if (height < -MIN_HEIGHT_CHANGE) {
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
                g_WorldHeightStep = -1;
            } else if (height > MIN_HEIGHT_CHANGE) {
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
                g_WorldHeightStep = 1;
            }
        }
    } else {
        g_WorldHeightStep = 0;
        g_WorldHeightFrames = 0;
    }
}

void WmSetPcEntityY(s32 y) {
    if (g_WorldPlayer) {
        g_WorldPlayer->pos.vy = y;
    }
}

void WorldPlayerSetY(s32 y) {
    if (g_WorldPlayer != NULL) {
        g_WorldPlayer->pos.vy = y;
        g_WorldPlayer->flags |= ACTOR_Y_SET;
    }
}

// Never called
void WorldPlayerSetUnused4E(s16 value) {
    if (g_WorldPlayer) {
        g_WorldPlayer->unused4E = value;
    }
}

void WmGetPosFromActiveEntity(VECTOR* position) {
    if (position != NULL && g_WorldActiveActor != NULL) {
        *position = g_WorldActiveActor->pos;
    }
}

void WmGetPosFromPcEntity(VECTOR* position) {
    if (position != NULL && g_WorldPlayer != NULL) {
        *position = g_WorldPlayer->pos;
    }
}

void WmGetPos2FromActiveEntity(VECTOR* position) {
    if (position != NULL && g_WorldActiveActor != NULL) {
        *position = g_WorldActiveActor->previous;
    }
}

void WmGetPos2FromPcEntity(VECTOR* position) {
    if (position != NULL && g_WorldPlayer != NULL) {
        *position = g_WorldPlayer->previous;
    }
}

void WorldActorStepBack(void) {
    if (g_WorldActiveActor != NULL) {
        if (g_WorldActiveActor->flags & ACTOR_Y_SET) {
            g_WorldActiveActor->pos.vx = g_WorldActiveActor->previous.vx;
            g_WorldActiveActor->pos.vz = g_WorldActiveActor->previous.vz;
        } else {
            g_WorldActiveActor->pos = g_WorldActiveActor->previous;
        }
        g_WorldActiveActor->flags &= ~ACTOR_MOVED;
    }
}

void WorldPlayerStepBack(void) {
    if (g_WorldPlayer != NULL) {
        if (g_WorldPlayer->flags & ACTOR_Y_SET) {
            g_WorldPlayer->pos.vx = g_WorldPlayer->previous.vx;
            g_WorldPlayer->pos.vz = g_WorldPlayer->previous.vz;
        } else {
            g_WorldPlayer->pos = g_WorldPlayer->previous;
        }
        g_WorldPlayer->flags &= ~ACTOR_MOVED;
    }
}

void WorldPlayerHide(void) {
    if (g_WorldPlayer != NULL) {
        g_WorldPlayer->flags &= ~ACTOR_VISIBLE;
    }
}

void WmSetActiveEntityAnimId(s8 animation) {
    if (g_WorldActiveActor) {
        g_WorldActiveActor->animation = animation;
    }
}
