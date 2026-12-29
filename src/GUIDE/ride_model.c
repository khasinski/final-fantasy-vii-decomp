//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "ride.h"

s32 g_ActorCount;
s32 g_ActorObjectCount;

extern u8 g_BankBody[];

void GuideSetActorLight(GuideActor* actor, s32 index, s32 x, s32 y, s32 z, u8 brightness) {
    actor->lights[index].x = x;
    actor->lights[index].y = y;
    actor->lights[index].z = z;
    actor->lights[index].r = actor->lights[index].g = actor->lights[index].b = brightness;
}

void GuideSetRideLights(u8 r, u8 g, u8 b) {
    g_DirectionalLights[0].x = 2;
    g_DirectionalLights[0].y = 1;
    g_DirectionalLights[0].z = 1;
    g_DirectionalLights[0].r = r;
    g_DirectionalLights[0].g = g;
    g_DirectionalLights[0].b = b;
    GuideSetLight(0, &g_DirectionalLights[0]);
    g_DirectionalLights[1].x = 0;
    g_DirectionalLights[1].y = 1;
    g_DirectionalLights[1].z = 0;
    g_DirectionalLights[1].r = r;
    g_DirectionalLights[1].g = g;
    g_DirectionalLights[1].b = b;
    GuideSetLight(1, &g_DirectionalLights[1]);
    g_DirectionalLights[2].x = -20;
    g_DirectionalLights[2].y = 20;
    g_DirectionalLights[2].z = 100;
    g_DirectionalLights[2].r = r;
    g_DirectionalLights[2].g = g;
    g_DirectionalLights[2].b = b;
    GuideSetLight(2, &g_DirectionalLights[2]);
}

// Creates the actor of the chosen vehicle from the file in g_BankBody.
void GuideCreateRide(void) {
    s32 ride = g_Ride;
    GuideActor* actor;
    s32 i;

    g_ActorCount = 0;
    g_ActorObjectCount = 0;
    g_Actors[0] = *g_Rides[ride].actor;
    actor = &g_Actors[g_ActorCount];
    actor->flags = g_Rides[ride].flags;
    actor->projection = g_Rides[ride].projection;
    for (i = 0; i < 3; i++) {
        actor->lights[i] = g_Rides[ride].lights[i];
        actor->ambient[i] = g_Rides[ride].ambient[i];
    }
    actor->x = g_Rides[ride].x;
    actor->y = g_Rides[ride].y;
    actor->z = g_Rides[ride].z;
    actor->angleX = g_Rides[ride].angleX;
    actor->angleY = g_Rides[ride].angleY;
    actor->angleZ = g_Rides[ride].angleZ;
    g_Actors[g_ActorCount].create(&g_Actors[g_ActorCount], (u32*)g_BankBody);
    for (i = g_ActorCount - 1; i < g_Actors[g_ActorCount - 1].motion.count; i++) {
        g_ActorModels[i].attribute |= g_Rides[ride].attribute;
    }
}
