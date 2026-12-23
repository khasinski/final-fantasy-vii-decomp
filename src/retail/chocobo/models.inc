#include "chocobo_retail.h"
#include <libetc.h>

// The light command stores each signed colour bias as a little-endian pair. The braces are part of the match:
// their notes make GCC keep the constants of the loop in registers.
#define SET_LIGHT_CHANNEL(channel, value)                \
    {                                                    \
        g_ChocoboLightParams[(channel) * 2] = (value);         \
        g_ChocoboLightParams[(channel) * 2 + 1] = (value) >> 8;\
    }
#define SET_MOUNT_LIGHT(red, green, blue)                \
    SET_LIGHT_CHANNEL(0, red)                            \
    SET_LIGHT_CHANNEL(1, green)                          \
    SET_LIGHT_CHANNEL(2, blue)                           \
    g_ChocoboLightParams[6] = 1

// The registers are visible in the builds without optimization.
void ChocoboInitModels(FieldModelData* data, s32 course) {
    register u32 i;
    register FieldModel* model;
    register u32 id;

    if (course) {
        g_ChocoboNextPacket = (u8*)0x801AE000;
    } else {
        g_ChocoboNextPacket = (u8*)0x801AE800;
    }
    *(u32*)getScratchAddr(0) = 3;
    *(u32*)getScratchAddr(0x80) = 1;
    for (i = 0; i < NUM_CHOCOBO; i++) {
        g_ChocoboRacers[i].mountModel = i;
        model = &data->models[i];
        model->scale = 640;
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
            SET_MOUNT_LIGHT(g_ChocoboPlayerLight[color].r, g_ChocoboPlayerLight[color].g, g_ChocoboPlayerLight[color].b);
            g_KawaiBufferIndex[0] = 0;
            KawaiLightModel(model, g_ChocoboLightParams);
            SET_MOUNT_LIGHT(g_ChocoboPlayerLightAlt[color].r, g_ChocoboPlayerLightAlt[color].g, g_ChocoboPlayerLightAlt[color].b);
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
        g_ChocoboRacers[0].riderModel = Savemap.memory_bank_3[6] + 6;
        model = &data->models[Savemap.memory_bank_3[6] + 6];
    } else {
        g_ChocoboRacers[0].riderModel = 10;
        model = &data->models[10];
    }
    model->scale = 640;
    g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL]) {
        g_ChocoboRacers[1].riderModel = 9;
        model = &data->models[9];
    } else {
        g_ChocoboRacers[1].riderModel = 11;
        model = &data->models[11];
    }
    model->scale = 640;
    g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    for (i = 12; i < 16; i++) {
        g_ChocoboRacers[i - 10].riderModel = i;
        model = &data->models[i];
        model->scale = 640;
        g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    }
    for (i = 16; i < data->modelCount; i++) {
        model = &data->models[i];
        model->scale = 640;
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

        if (!(g_ChocoboTrack->props[i].flags & 1)) {
            continue;
        }
        model = &data->models[g_ChocoboTrack->props[i].model];
        parts = (FieldModelPart*)(model->modelData + model->partsOffset); // never used
        *(u8*)getScratchAddr(0x80) = 0xFF;
        ChocoboSetSemiTrans(model, (u8*)getScratchAddr(0x80));
    }
}
#undef SET_MOUNT_LIGHT
#undef SET_LIGHT_CHANNEL
