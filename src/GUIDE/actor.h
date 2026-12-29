#ifndef GUIDE_ACTOR_H
#define GUIDE_ACTOR_H

#include "light.h"
#include "object.h"

// The commands of a motion that belong to one point in time
typedef struct {
    u16 pad00;
    u16 count;
    u32 time;
    u32 commands[1];
} MotionStep;

// Plays a motion file: a word with the interval in its upper half, a word with the length, then the steps.
// The commands name objects and shapes by number.
typedef struct {
    s32 mode;
    s32 time;
    u16 interval;
    s32 start;
    s32 length;
    s16 count;    // objects in use
    s16 capacity; // objects there is room for
    s16 shapeCount;
    MotionStep* steps;
    MotionStep* step;
    GuideObject* objects;
    TmdModel* shapes;
    s32* shapeIds;
} GuideMotion;

// The flags of an actor
enum { ACTOR_IDLE, ACTOR_START, ACTOR_RUN, ACTOR_END, ACTOR_STATE = 0xF, ACTOR_VISIBLE = 0xF00 };

// A model on a page: its place, how it is lit and the functions that move it
typedef struct GuideActor {
    u16 flags;
    s16 pad02;
    s32 x, y, z;
    s16 angleX, angleY, angleZ;
    s16 speedX, speedY, speedZ;
    s16 turnX, turnY, turnZ;
    s16 pad22;
    s32 projection;
    GuideLight lights[3];
    s32 ambient[3];
    GuideMotion motion;
    u16 index;
    u16 firstObject;
    GuideObject* objects;
    DisplayModel* models;
    DisplayNode* nodes;
    DisplayNodeParam* params;
    void (*create)(struct GuideActor*, u32* tmd);
    void (*start)(struct GuideActor*, s32);
    void (*update)(struct GuideActor*, s32);
    void (*end)(struct GuideActor*, s32);
    void (*draw)(struct GuideActor*, s32);
    char* name;
} GuideActor;

s32 GuideCreateObjects(GuideObject* object, DisplayModel* model, DisplayNode* node, DisplayNodeParam* param, u32* tmd);
void GuideInitActor(GuideActor* actor, u16 index, u16 firstObject, GuideObject* objects, DisplayModel* models,
                    DisplayNode* nodes, DisplayNodeParam* params, u32* tmd);
void GuideTurnActor(GuideActor* actor);
void GuideShiftActor(GuideActor* actor);
void GuideMoveActor(GuideActor* actor);
void GuideResetActor(GuideActor* actor);

void GuideInitMotion(GuideMotion* motion, GuideObject* objects, u32* file, s32* shapeIds, s32 capacity, u32* tmd);
void GuideUpdateMotion(GuideMotion* motion);
s32 GuideRunMotionCommand(GuideMotion* motion, u32* command);

extern GuideLight g_DirectionalLights[3];

#endif
