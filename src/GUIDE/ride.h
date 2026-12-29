#ifndef GUIDE_RIDE_H
#define GUIDE_RIDE_H

#include "actor.h"
#include "monster.h"

// The page that shows the vehicles of the game as models that the reader can turn
typedef struct {
    GuideActor* actor; // the template
    u16 flags;
    s32 x, y, z;
    s16 angleX, angleY, angleZ;
    s32 projection;
    GuideLight lights[3];
    s32 ambient[3];
    u32 attribute;
    s32 nearest, farthest;
} RideInfo;

extern s16 g_Ride;
extern RideInfo g_Rides[];

extern GuideActor g_Actors[];
extern GuideObject g_ActorObjects[];
extern DisplayModel g_ActorModels[];
extern DisplayNode g_ActorNodes[];
extern DisplayNodeParam g_ActorParams[];

// The models are unpacked to g_BankBody. The motion of a vehicle follows its model.
#define RIDE_MOTION(offset) ((u32*)(g_BankBody + (offset)))

void GuideSetActorLight(GuideActor* actor, s32 index, s32 x, s32 y, s32 z, u8 brightness);
void GuideSetRideLights(u8 r, u8 g, u8 b);
void GuideCreateRide(void);
void GuideUseTexturedRoutines(void);
void GuideUseUnlitRoutines(void);
void GuideUseAllRoutines(void);

#endif
