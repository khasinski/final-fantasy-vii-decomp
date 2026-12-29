//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "ride.h"

// The vehicle of the ride page: the pad turns and shifts it, and a button starts its wheels or propellers.

s16 g_RideSpeed;

s32 g_RideAngle = 0;
s32 g_RideKick = 0;
s32 g_RideKickSpeed = 0;

const char g_VehicleStartText[] = "Start Func\n";
const char g_VehicleEndText[] = "End Func\n";
const char g_VehicleName[] = "モデリングテスト"; // Modeling test

extern s32 g_ActorCount;
extern s32 g_ActorObjectCount;
extern u16 g_Pad1;
extern s16 g_GuideVab;
extern u8 g_BankBody[];
extern s32 g_RideShapes0[], g_RideShapes1[], g_RideShapes2[], g_RideShapes3[], g_RideShapes4[], g_RideShapes6[];
extern s32 g_RideShapes8[], g_RideShapes9[];

enum { RIDE_MODELS = 24 };

void GuideCreateVehicle(GuideActor* actor, u32* tmd) {
    s32 i;
    s32 count = RIDE_MODELS;

    GuideInitActor(actor, g_ActorCount, g_ActorObjectCount, &g_ActorObjects[g_ActorObjectCount],
                   &g_ActorModels[g_ActorObjectCount], &g_ActorNodes[g_ActorObjectCount],
                   &g_ActorParams[g_ActorObjectCount], NULL);
    for (i = 0; i < count; i++) {
        GuideCreateObjects(&g_ActorObjects[i], &g_ActorModels[i], &g_ActorNodes[i], &g_ActorParams[i], NULL);
    }
    g_ActorCount++;
    switch (g_Ride) {
    case 0:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x24BE0), g_RideShapes0, count, tmd);
        break;
    case 1:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x1FB1C), g_RideShapes1, count, tmd);
        break;
    case 2:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x189AC), g_RideShapes2, count, tmd);
        break;
    case 3:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x25F18), g_RideShapes3, count, tmd);
        break;
    case 4:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x11EEC), g_RideShapes4, count, tmd);
        break;
    case 6:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x1A470), g_RideShapes6, count, tmd);
        break;
    case 8:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x228B4), g_RideShapes8, count, tmd);
        break;
    case 9:
        GuideInitMotion(&actor->motion, actor->objects, RIDE_MOTION(0x17D9C), g_RideShapes9, count, tmd);
        break;
    }
    actor->motion.time = 0;
    actor->motion.step = actor->motion.steps;
    GuideUpdateMotion(&actor->motion);
    actor->objects->count = actor->motion.count;
    actor->objects->setPosition(actor->objects, actor->x, actor->y, actor->z);
    actor->objects->setAngles(actor->objects, actor->angleX, actor->angleY, actor->angleZ);
    actor->flags = 0x100 | ACTOR_RUN;
    g_RideSpeed = 0;
}

void GuideStartVehicle(GuideActor* actor, s32 unused) {
    actor->flags = 0x100 | ACTOR_RUN;
    FntPrint(g_VehicleStartText);
}

#define RIDE_SOUND(program, note) SsUtKeyOn(g_GuideVab, program, 0, note, 0, 127, 127)

// Counts the turns made and plays the sound of the vehicle at every one.
#define RIDE_TURNED(length, program)                        \
    g_RideAngle += g_RideSpeed;                             \
    if (g_RideAngle > (length)) {                           \
        g_RideAngle -= (length);                            \
        RIDE_SOUND(program, 44 + g_RideSpeed / 32);         \
    }

void GuideUpdateVehicle(GuideActor* actor, s32 unused) {
    s32 i;

    actor->speedZ = 0;
    actor->speedY = 0;
    actor->speedX = 0;
    actor->turnZ = 0;
    actor->turnY = 0;
    actor->turnX = 0;
    if (g_Pad1 & 0x2000) {
        actor->turnY = -16;
    }
    if (g_Pad1 & 0x8000) {
        actor->turnY = 16;
    }
    if (g_Pad1 & 0x1000) {
        actor->turnX = -16;
    }
    if (g_Pad1 & 0x4000) {
        actor->turnX = 16;
    }
    if (g_Pad1 & 4) {
        actor->turnZ = -16;
    }
    if (g_Pad1 & 8) {
        actor->turnZ = 16;
    }
    if (g_Pad1 & 2 && actor->z > g_Rides[g_Ride].nearest) {
        actor->speedZ = -16;
    }
    if (g_Pad1 & 1 && actor->z < g_Rides[g_Ride].farthest) {
        actor->speedZ = 16;
    }
    GuideMoveActor(actor);
    if (g_RideSpeed < 512 && g_Pad1 & 0x20) {
        if (g_RideSpeed == 0) {
            g_RideAngle = 0;
            switch (g_Ride) {
            case 0:
                RIDE_SOUND(20, 44);
                break;
            case 1:
                RIDE_SOUND(27, 44);
                if (!g_RideKick) {
                    g_RideKick = 1;
                }
                break;
            case 2:
                RIDE_SOUND(24, 44);
                if (!g_RideKick) {
                    g_RideKick = 1;
                }
                break;
            case 3:
                RIDE_SOUND(23, 44);
                break;
            case 4:
                RIDE_SOUND(26, 44);
                if (!g_RideKick) {
                    g_RideKick = 1;
                }
                break;
            case 6:
                RIDE_SOUND(21, 44);
                break;
            case 8:
                RIDE_SOUND(22, 44);
                break;
            case 9:
                RIDE_SOUND(25, 44);
                break;
            }
        }
        g_RideSpeed += 2;
    } else if (g_RideSpeed) {
        g_RideSpeed -= 2;
    }
    switch (g_Ride) {
    case 0:
        actor->objects[1].turnLocal(&actor->objects[1], g_RideSpeed, 0, 0);
        actor->objects[2].turnLocal(&actor->objects[2], 0, g_RideSpeed, 0);
        RIDE_TURNED(2048, 20);
        break;
    case 1:
        if (g_RideKick > 0) {
            g_RideKickSpeed = 3 - abs(256 - g_RideSpeed) / 128;
            actor->objects[1].move(&actor->objects[1], 0, g_RideKickSpeed, 0);
            g_RideKick = -1;
            g_RideKickSpeed = -g_RideKickSpeed;
        } else if (g_RideKick < 0) {
            actor->objects[1].move(&actor->objects[1], 0, g_RideKickSpeed, 0);
            if (g_RideSpeed) {
                g_RideKick = 1;
            } else {
                g_RideKick = 0;
                g_RideKickSpeed = 0;
            }
        }
        for (i = 5; i < 7; i++) {
            actor->objects[i].turnLocal(&actor->objects[i], 0, g_RideSpeed, 0);
        }
        RIDE_TURNED(1364, 27);
        break;
    case 2:
        if (g_RideKick > 0) {
            g_RideKickSpeed = 1 - abs(256 - g_RideSpeed) / 256;
            actor->objects[0].move(&actor->objects[0], 0, g_RideKickSpeed, 0);
            g_RideKick = -1;
            g_RideKickSpeed = -g_RideKickSpeed;
        } else if (g_RideKick < 0) {
            actor->objects[0].move(&actor->objects[0], 0, g_RideKickSpeed, 0);
            if (g_RideSpeed) {
                g_RideKick = 1;
            } else {
                g_RideKick = 0;
                g_RideKickSpeed = 0;
            }
        }
        actor->objects[1].turnLocal(&actor->objects[1], g_RideSpeed, 0, 0);
        actor->objects[2].turnLocal(&actor->objects[2], g_RideSpeed, 0, 0);
        RIDE_TURNED(2048, 24);
        break;
    case 3:
        for (i = 1; i < 3; i++) {
            actor->objects[i].turnLocal(&actor->objects[i], 0, 0, -g_RideSpeed);
        }
        RIDE_TURNED(1364, 23);
        break;
    case 4:
        if (g_RideKick > 0) {
            g_RideKickSpeed = 5 - abs(256 - g_RideSpeed) / 64;
            actor->objects[1].move(&actor->objects[1], 0, g_RideKickSpeed, 0);
            g_RideKick = -1;
            g_RideKickSpeed = -g_RideKickSpeed;
        } else if (g_RideKick < 0) {
            actor->objects[1].move(&actor->objects[1], 0, g_RideKickSpeed, 0);
            if (g_RideSpeed) {
                g_RideKick = 1;
            } else {
                g_RideKick = 0;
                g_RideKickSpeed = 0;
            }
        }
        actor->objects[10].turnLocal(&actor->objects[10], -g_RideSpeed, 0, 0);
        for (i = 11; i < 15; i++) {
            actor->objects[i].turnLocal(&actor->objects[i], 0, g_RideSpeed, 0);
        }
        for (i = 15; i < 19; i++) {
            actor->objects[i].turnLocal(&actor->objects[i], 0, -g_RideSpeed, 0);
        }
        RIDE_TURNED(1364, 26);
        break;
    case 6:
        actor->objects[1].turnLocal(&actor->objects[1], 0, g_RideSpeed, 0);
        actor->objects[2].turnLocal(&actor->objects[2], 0, -g_RideSpeed, 0);
        RIDE_TURNED(2048, 21);
        break;
    case 8:
        actor->objects[1].turnLocal(&actor->objects[1], -g_RideSpeed, 0, 0);
        actor->objects[2].turnLocal(&actor->objects[2], 0, 0, -g_RideSpeed);
        actor->objects[3].turnLocal(&actor->objects[3], 0, 0, -g_RideSpeed);
        actor->objects[4].turnLocal(&actor->objects[4], g_RideSpeed / 2, 0, 0);
        RIDE_TURNED(2048, 22);
        break;
    case 9:
        actor->objects[4].turnLocal(&actor->objects[4], -g_RideSpeed, 0, 0);
        RIDE_TURNED(2048, 25);
        break;
    }
}

void GuideEndVehicle(GuideActor* actor, s32 unused) { FntPrint(g_VehicleEndText); }

void GuideDrawVehicle(GuideActor* actor, s32 unused) {}

void GuideCreateScene(GuideActor* actor, u32* tmd) {
    GuideInitActor(actor, g_ActorCount, g_ActorObjectCount, &g_ActorObjects[g_ActorObjectCount],
                   &g_ActorModels[g_ActorObjectCount], &g_ActorNodes[g_ActorObjectCount],
                   &g_ActorParams[g_ActorObjectCount], tmd);
    actor->flags = 0x100 | ACTOR_RUN;
    g_ActorCount++;
}

void GuideStartScene(GuideActor* actor, s32 unused) { FntPrint(g_VehicleStartText); }

void GuideUpdateScene(GuideActor* actor, s32 unused) {
    actor->speedZ = 0;
    actor->speedY = 0;
    actor->speedX = 0;
    actor->turnZ = 0;
    actor->turnY = 0;
    actor->turnX = 0;
    if (g_Pad1 & 0x2000) {
        actor->turnY = -16;
    }
    if (g_Pad1 & 0x8000) {
        actor->turnY = 16;
    }
    if (g_Pad1 & 0x1000) {
        actor->turnX = -16;
    }
    if (g_Pad1 & 0x4000) {
        actor->turnX = 16;
    }
    if (g_Pad1 & 4) {
        actor->turnZ = -16;
    }
    if (g_Pad1 & 8) {
        actor->turnZ = 16;
    }
    if (g_Pad1 & 2 && actor->z > g_Rides[g_Ride].nearest) {
        actor->speedZ = -16;
    }
    if (g_Pad1 & 1 && actor->z < g_Rides[g_Ride].farthest) {
        actor->speedZ = 16;
    }
    GuideMoveActor(actor);
}

void GuideEndScene(GuideActor* actor, s32 unused) { FntPrint(g_VehicleEndText); }

void GuideDrawScene(GuideActor* actor, s32 unused) {}
