//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "actor.h"

enum { MOTION_NO_OBJECT = -1 };

enum { MOTION_ATTRIBUTE, MOTION_TRANSFORM, MOTION_SHAPE, MOTION_PARENT, MOTION_LIGHT = 6, MOTION_USE = 8 };

// The flags of MOTION_TRANSFORM tell which values follow. A light has its place under 2 and its color under 4.
enum { MOTION_RELATIVE = 1, MOTION_ANGLES = 2, MOTION_SCALE = 4, MOTION_PLACE = 8 };

void GuideInitMotion(GuideMotion* motion, GuideObject* objects, u32* file, s32* shapeIds, s32 capacity, u32* tmd) {
    s32 i;

    motion->mode = 0;
    motion->time = 0;
    motion->count = 0;
    motion->capacity = capacity;
    motion->interval = ((u16*)file)[1];
    file++;
    motion->length = *file++;
    motion->time = motion->start = ((MotionStep*)file)->time;
    motion->steps = (MotionStep*)file;
    motion->step = (MotionStep*)file;
    motion->objects = objects;
    if (tmd) {
        tmd++;
        GsMapModelingData(tmd);
        tmd++;
        motion->shapeCount = *tmd;
        tmd++;
    }
    motion->shapes = (TmdModel*)tmd;
    motion->shapeIds = shapeIds;
    for (i = 0; i < motion->capacity; i++) {
        objects->model->attribute = 0x80000000;
        objects->model->id = MOTION_NO_OBJECT;
        objects++;
    }
}

GuideObject* GuideFindMotionObject(GuideMotion* motion, s32 id) {
    s32 i;
    GuideObject* object = motion->objects;

    for (i = 0; i < motion->count; i++) {
        if (id == object->model->id) {
            break;
        }
        object++;
    }
    return i != motion->count ? object : NULL;
}

void GuideAddMotionObject(GuideMotion* motion, s32 id) {
    s32 i;
    GuideObject* object = motion->objects;
    DisplayModel* model;

    for (i = 0; i < motion->count; i++) {
        model = object->model;
        if (model->id == MOTION_NO_OBJECT) {
            break;
        }
        object++;
    }
    model = object->model;
    if (i < motion->count) {
        model->id = id;
        model->attribute = 0x80000000;
        GsInitCoordinate2(NULL, model->node);
        model->tmd = NULL;
    } else if (i < motion->capacity) {
        model->id = id;
        model->attribute = 0x80000000;
        GsInitCoordinate2(NULL, model->node);
        model->tmd = NULL;
        motion->count++;
    }
}

// The disc searches for the first empty slot, ignoring id. A full list stays unchanged.
void GuideRemoveMotionObject(GuideMotion* motion, s32 id) {
    GuideObject* object = motion->objects;
    s32 i;
    DisplayModel* model;

    for (i = 0; i < motion->count; i++) {
        model = object->model;
        if (model->id == MOTION_NO_OBJECT) {
            break;
        }
        object++;
    }
    if (i < motion->count) {
        model->id = MOTION_NO_OBJECT;
        if (i == motion->count - 1) {
            do {
                object--;
                motion->count--;
                model = object->model;
            } while (model->id == MOTION_NO_OBJECT);
        }
    }
}

TmdModel* GuideFindMotionShape(GuideMotion* motion, s32 id) {
    s32 left = motion->shapeCount;
    TmdModel* shape = motion->shapes;
    s32* shapeId = motion->shapeIds;

    while (left > 0) {
        if (id == *shapeId) {
            break;
        }
        shape++;
        left--;
        shapeId++;
    }
    return left ? shape : NULL;
}

void GuideUpdateMotion(GuideMotion* motion) {
    u32* command = (u32*)motion->step;
    u16 count = ((MotionStep*)command)->count;
    u16 time = ((MotionStep*)command)->time;
    s32 i;

    if (motion->time < time) {
        motion->time++;
        if (motion->length < motion->time) {
            motion->time = motion->start;
            motion->step = motion->steps;
        }
    } else {
        command = ((MotionStep*)command)->commands;
        for (i = 0; i < count; i++) {
            command += GuideRunMotionCommand(motion, command);
        }
        motion->step = (MotionStep*)command;
    }
}

// Runs one command and returns its length in words.
s32 GuideRunMotionCommand(GuideMotion* motion, u32* command) {
    u32 word = *command++;
    s32 id = word & 0xFFFF;
    s32 kind = word >> 16 & 0xF;
    s32 flags = word >> 20 & 0xF;
    s32 size = word >> 24;
    GuideObject* object = GuideFindMotionObject(motion, id);
    DisplayModel* model;
    DisplayNodeParam* param;
    GuideObject noObject;
    DisplayModel noModel;
    DisplayNode noNode;
    DisplayNodeParam noParam;

    if (!object) {
        noObject.model = &noModel;
        noModel.tmd = NULL;
        noModel.attribute = 0;
        noModel.node = &noNode;
        noNode.param = &noParam;
        GsInitCoordinate2(NULL, &noNode);
        object = &noObject;
    }
    model = object->model;
    param = model->node->param;
    switch (kind) {
    case MOTION_ATTRIBUTE:
        model->attribute = (model->attribute & command[0]) | command[1];
        break;
    case MOTION_TRANSFORM:
        if (flags & MOTION_RELATIVE) {
            if (flags & MOTION_ANGLES) {
                object->turnLocal(object, (s32)command[0] / 360, (s32)command[1] / 360, (s32)command[2] / 360);
                command += 3;
            }
            if (flags & MOTION_SCALE) {
                param->scale.vx = param->scale.vx * ((s16*)command)[0] / 4096;
                param->scale.vy = param->scale.vy * ((s16*)command)[1] / 4096;
                param->scale.vz = param->scale.vz * ((s16*)command)[2] / 4096;
                ScaleMatrix(&model->node->local, &param->scale);
                command += 2;
            }
            if (flags & MOTION_PLACE) {
                object->move(object, command[0], command[1], command[2]);
            }
        } else {
            if (flags & MOTION_ANGLES) {
                object->setAngles(object, (s32)command[0] / 360, (s32)command[1] / 360, (s32)command[2] / 360);
                command += 3;
            }
            if (flags & MOTION_SCALE) {
                param->scale.vx = ((s16*)command)[0];
                param->scale.vy = ((s16*)command)[1];
                param->scale.vz = ((s16*)command)[2];
                command += 2;
                if (!(flags & MOTION_ANGLES)) {
                    RotMatrix(&param->rotation, &model->node->local);
                }
                ScaleMatrix(&model->node->local, &param->scale);
            }
            if (flags & MOTION_PLACE) {
                object->setPosition(object, command[0], command[1], command[2]);
            }
        }
        break;
    case MOTION_SHAPE:
        if (motion->shapes) {
            GsLinkObject4((u32*)GuideFindMotionShape(motion, *(u16*)command), model, 0);
            model->attribute &= 0x7FFFFFFF;
            object->model = model;
        }
        break;
    case MOTION_PARENT:
        if (motion->mode != 2) {
            if (*command == 0 || *command == 0xFFFF) {
                model->node->parent = NULL;
            } else {
                model->node->parent = GuideFindMotionObject(motion, *command)->model->node;
            }
        }
        break;
    case MOTION_USE:
        if (motion) {
            switch (flags) {
            case 0:
                GuideAddMotionObject(motion, id);
                break;
            case 1:
                GuideRemoveMotionObject(motion, id);
                break;
            }
        }
        break;
    case MOTION_LIGHT:
        if (flags & 2) {
            if (flags & MOTION_RELATIVE) {
                g_DirectionalLights[id].x += command[0];
                g_DirectionalLights[id].y += command[1];
                g_DirectionalLights[id].z += command[2];
            } else {
                g_DirectionalLights[id].x = command[0];
                g_DirectionalLights[id].y = command[1];
                g_DirectionalLights[id].z = command[2];
            }
            command += 3;
        }
        if (flags & 4) {
            if (flags & MOTION_RELATIVE) {
                g_DirectionalLights[id].r += ((u8*)command)[0];
                g_DirectionalLights[id].g += ((u8*)command)[1];
                g_DirectionalLights[id].b += ((u8*)command)[2];
            } else {
                g_DirectionalLights[id].r = ((u8*)command)[0];
                g_DirectionalLights[id].g = ((u8*)command)[1];
                g_DirectionalLights[id].b = ((u8*)command)[2];
            }
        }
        GuideSetLight(id, &g_DirectionalLights[id]);
        break;
    case 9:
        break;
    }
    return size;
}
