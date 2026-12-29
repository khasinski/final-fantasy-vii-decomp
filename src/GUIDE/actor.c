//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "actor.h"

#define TMD_OBJECT_WORDS 7

// GuideInitObjects without the trace, for a model file that may be missing: one empty object then.
s32 GuideCreateObjects(GuideObject* object, DisplayModel* model, DisplayNode* node, DisplayNodeParam* param, u32* tmd) {
    s32 count;
    u32* shapes;
    s32 i, j;

    if (tmd) {
        tmd++;
        GsMapModelingData(tmd);
        tmd++;
        count = *tmd++;
    } else {
        count = 1;
    }
    shapes = tmd;
    for (i = 0; i < count; i++) {
        if (tmd) {
            GsLinkObject4(shapes, model, i);
        }
        for (j = 0; j < 9; j++) {
            ((s32*)object->rotation.m)[j] = 0;
        }
        object->model = model;
        object->count = count;
        if (tmd) {
            model->tmd = tmd;
        }
        model->attribute = 0;
        model->node = node;
        if (param) {
            node->param = param;
        }
        GsInitCoordinate2(NULL, model->node);
        object->draw = GuideDrawObject;
        object->setPosition = GuideSetObjectPosition;
        object->setAngles = GuideSetObjectAngles;
        object->move = GuideMoveObject;
        object->addAngles = GuideAddObjectAngles;
        object->addAnglesYXZ = GuideAddObjectAnglesYXZ;
        object->turn = GuideTurnObject;
        object->turnLocal = GuideTurnObjectLocal;
        object->tmd = GuideObjectTmd;
        object->setMatrix = GuideSetObjectMatrix;
        object->setPosition(object, 0, 0, 512);
        object->setAngles(object, 0, 0, 0);
        if (tmd) {
            tmd += TMD_OBJECT_WORDS;
        }
        object++;
        model++;
        node++;
        if (param) {
            param++;
        }
    }
    return i;
}

void GuideInitActor(GuideActor* actor, u16 index, u16 firstObject, GuideObject* objects, DisplayModel* models,
                    DisplayNode* nodes, DisplayNodeParam* params, u32* tmd) {
    s32 i;

    GuideCreateObjects(objects, models, nodes, params, tmd);
    objects->setPosition(objects, actor->x, actor->y, actor->z);
    objects->setAngles(objects, 0, 0, 0);
    objects->addAngles(objects, actor->angleX, actor->angleY, actor->angleZ);
    actor->objects = objects;
    actor->models = models;
    actor->nodes = nodes;
    actor->params = params;
    actor->index = index;
    actor->firstObject = firstObject;
    actor->pad02 = 0;
    GuideSetProjection(actor->projection);
    for (i = 0; i < 3; i++) {
        g_DirectionalLights[i].x = actor->lights[i].x;
        g_DirectionalLights[i].y = actor->lights[i].y;
        g_DirectionalLights[i].z = actor->lights[i].z;
        g_DirectionalLights[i].r = actor->lights[i].r;
        g_DirectionalLights[i].g = actor->lights[i].g;
        g_DirectionalLights[i].b = actor->lights[i].b;
        GuideSetLight(i, &g_DirectionalLights[i]);
    }
    GuideSetAmbient(actor->ambient[0], actor->ambient[1], actor->ambient[2]);
}

void GuideTurnActor(GuideActor* actor) {
    actor->angleX += actor->turnX;
    actor->angleY += actor->turnY;
    actor->angleZ += actor->turnZ;
    actor->angleX = (actor->angleX + 0x1000) % 0x1000;
    actor->angleY = (actor->angleY + 0x1000) % 0x1000;
    actor->angleZ = (actor->angleZ + 0x1000) % 0x1000;
    actor->objects->addAngles(actor->objects, actor->turnX, actor->turnY, actor->turnZ);
}

void GuideShiftActor(GuideActor* actor) {
    actor->x += actor->speedX;
    actor->y += actor->speedY;
    actor->z += actor->speedZ;
    actor->objects->setPosition(actor->objects, actor->x, actor->y, actor->z);
}

void GuideMoveActor(GuideActor* actor) {
    GuideTurnActor(actor);
    GuideShiftActor(actor);
}

void GuideResetActor(GuideActor* actor) {
    actor->angleX = 0;
    actor->angleY = 0;
    actor->angleZ = 0;
    actor->turnZ = 0;
    actor->turnY = 0;
    actor->turnX = 0;
    actor->speedZ = 0;
    actor->z = 0;
    actor->speedY = 0;
    actor->y = 0;
    actor->speedX = 0;
    actor->x = 0;
    actor->objects->setAngles(actor->objects, actor->angleX, actor->angleY, actor->angleZ);
    actor->objects->setPosition(actor->objects, actor->x, actor->y, actor->z);
}
