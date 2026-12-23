//! PSYQ=4.0 CC1=2.7.2

#include "chocobo_retail.h"
#include <libetc.h>

#define MODEL_SCALE 640

// The model file holds the six birds, the riders, and the props of the course.
enum ChocoboModel {
    MODEL_PLAYER = 6, // Cloud, Tifa and Cid
    MODEL_JOE = 9,
    MODEL_JOCKEY = 10, // Six of them
    MODEL_PROPS = 16
};

// Prepares the models and tints the birds. The registers are visible in the builds without optimization.
void ChocoboInitModels(FieldModelData* data, s32 course) {
    register u32 i;
    register FieldModel* model;
    register u32 id;

    if (course) {
        g_ChocoboNextPacket = (u8*)0x801AE000;
    } else {
        g_ChocoboNextPacket = (u8*)0x801AE800;
    }
    *getScratchAddr(0) = KAWAI_MOVE_BONES | KAWAI_PLACE_MODEL;
    *(u32*)getScratchAddr(0x80) = 1;
    for (i = 0; i < NUM_CHOCOBO; i++) {
        g_ChocoboRacers[i].mountModel = i;
        model = &data->models[i];
        model->scale = MODEL_SCALE;
        g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, i);
        if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL] && i == 1) {
            SET_MOUNT_LIGHT(-100, -100, -100);
            g_KawaiBufferIndex[0] = 0;
            KawaiLightModel(model, g_ChocoboLightParams);
            g_KawaiBufferIndex[0] = 1;
            KawaiLightModel(model, g_ChocoboLightParams);
            g_ChocoboLightColors[i].r = g_ChocoboLightColors[i].g = g_ChocoboLightColors[i].b = 64;
        } else if (g_ChocoboPlayerRacing && i == 0) {
            s32 color = Savemap.memory_bank_3[CHOCOBO_VAR_COLOR];
            g_ChocoboLightColors[i] = g_ChocoboPlayerLight[color];
            SET_MOUNT_LIGHT(g_ChocoboPlayerLight[color].r, g_ChocoboPlayerLight[color].g,
                            g_ChocoboPlayerLight[color].b);
            g_KawaiBufferIndex[0] = 0;
            KawaiLightModel(model, g_ChocoboLightParams);
            SET_MOUNT_LIGHT(g_ChocoboPlayerLightAlt[color].r, g_ChocoboPlayerLightAlt[color].g,
                            g_ChocoboPlayerLightAlt[color].b);
            g_KawaiBufferIndex[0] = 1;
            KawaiLightModel(model, g_ChocoboLightParams);
        } else {
            g_ChocoboLightColors[i] = g_ChocoboMountLight[i];
            SET_MOUNT_LIGHT(g_ChocoboMountLight[i].r, g_ChocoboMountLight[i].g, g_ChocoboMountLight[i].b);
            g_KawaiBufferIndex[0] = 0;
            KawaiLightModel(model, g_ChocoboLightParams);
            SET_MOUNT_LIGHT(g_ChocoboMountLight[i].r, g_ChocoboMountLight[i].g, g_ChocoboMountLight[i].b);
            g_KawaiBufferIndex[0] = 1;
            KawaiLightModel(model, g_ChocoboLightParams);
        }
    }

    id = NUM_CHOCOBO;
    if (g_ChocoboPlayerRacing) {
        g_ChocoboRacers[0].riderModel = Savemap.memory_bank_3[CHOCOBO_VAR_RIDER] + MODEL_PLAYER;
        model = &data->models[Savemap.memory_bank_3[CHOCOBO_VAR_RIDER] + MODEL_PLAYER];
    } else {
        g_ChocoboRacers[0].riderModel = MODEL_JOCKEY;
        model = &data->models[MODEL_JOCKEY];
    }
    model->scale = MODEL_SCALE;
    g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL]) {
        g_ChocoboRacers[1].riderModel = MODEL_JOE;
        model = &data->models[MODEL_JOE];
    } else {
        g_ChocoboRacers[1].riderModel = MODEL_JOCKEY + 1;
        model = &data->models[MODEL_JOCKEY + 1];
    }
    model->scale = MODEL_SCALE;
    g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    for (i = MODEL_JOCKEY + 2; i < MODEL_PROPS; i++) {
        g_ChocoboRacers[i - MODEL_JOCKEY].riderModel = i;
        model = &data->models[i];
        model->scale = MODEL_SCALE;
        g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    }
    for (i = MODEL_PROPS; i < data->modelCount; i++) {
        model = &data->models[i];
        model->scale = MODEL_SCALE;
        g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    }
    for (i = 0; i < data->modelCount; i++) {
        model = &data->models[i];
        model->rotationX = 0xC0;
        model->translationY = 0;
        model->rotationZ = 0x80;
    }
    for (i = 0; i < g_ChocoboTrack->propCount; i++) {
        FieldModelPart* parts;

        if (!(g_ChocoboTrack->props[i].flags & PROP_SEMI_TRANS)) {
            continue;
        }
        model = &data->models[g_ChocoboTrack->props[i].model];
        parts = (FieldModelPart*)(model->modelData + model->partsOffset); // never used
        *(u8*)getScratchAddr(0x80) = 0xFF;
        ChocoboSetSemiTrans(model, (u8*)getScratchAddr(0x80));
    }
}
