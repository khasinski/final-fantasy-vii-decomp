#include "../../../src/retail/chocobo/chocobo_retail.h"
#include <libetc.h>

// The light command stores each signed colour bias as a little-endian pair.
#define SET_MOUNT_LIGHT(color, buffer)                            \
    g_ChocoboLight[0] = (color).r;                                \
    g_ChocoboLight[1] = (s8)(color).r >> 7;                       \
    g_ChocoboLight[2] = (color).g;                                \
    g_ChocoboLight[3] = (s8)(color).g >> 7;                       \
    g_ChocoboLight[4] = (color).b;                                \
    g_ChocoboLight[5] = (s8)(color).b >> 7;                       \
    g_ChocoboLight[6] = 1;                                        \
    g_ChocoboGpuPtr.index = buffer;                               \
    KawaiLightModel(model, g_ChocoboLight)

void ChocoboInitModels(FieldModelData* data, s32 course) {
    FieldModel* model;
    u32 i, id, color;
    ChocoboTrackNode* node;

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
        if (Savemap.memory_bank_3[CHOCOBO_SPECIAL_RIVAL] && i == 1) {
            g_ChocoboLight[0] = -100;
            g_ChocoboLight[1] = -1;
            g_ChocoboLight[2] = -100;
            g_ChocoboLight[3] = -1;
            g_ChocoboLight[4] = -100;
            g_ChocoboLight[5] = -1;
            g_ChocoboLight[6] = 1;
            g_ChocoboGpuPtr.index = 0;
            KawaiLightModel(model, g_ChocoboLight);
            g_ChocoboGpuPtr.index = 1;
            KawaiLightModel(model, g_ChocoboLight);
            g_ChocoboLightColors[1].r = g_ChocoboLightColors[1].g = g_ChocoboLightColors[1].b = 64;
        } else if (g_ChocoboModeFlags.playerRacing && i == 0) {
            color = Savemap.memory_bank_3[CHOCOBO_PLAYER_COLOR];
            g_ChocoboLightColors[0] = g_ChocoboPlayerLight[color];
            SET_MOUNT_LIGHT(g_ChocoboPlayerLight[color], 0);
            SET_MOUNT_LIGHT(g_ChocoboPlayerLightAlt[color], 1);
        } else {
            g_ChocoboLightColors[i] = g_ChocoboMountLight[i];
            SET_MOUNT_LIGHT(g_ChocoboMountLight[i], 0);
            SET_MOUNT_LIGHT(g_ChocoboMountLight[i], 1);
        }
    }

    id = NUM_CHOCOBO;
    if (g_ChocoboModeFlags.playerRacing) {
        g_ChocoboRacers[0].riderModel = Savemap.memory_bank_3[6] + 6;
        model = &data->models[Savemap.memory_bank_3[6] + 6];
    } else {
        g_ChocoboRacers[0].riderModel = 10;
        model = &data->models[10];
    }
    model->scale = 640;
    g_ChocoboNextPacket = KawaiInitModel(model, g_ChocoboNextPacket, id++);
    if (Savemap.memory_bank_3[CHOCOBO_SPECIAL_RIVAL]) {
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
    for (i = 0; i < g_ChocoboTrackHolder.track->nodeCount; i++) {
        node = i + g_ChocoboTrackHolder.track->nodes;
        if (node->flags & 1) {
            model = &data->models[node->model];
            *(u8*)getScratchAddr(0x80) = 0xFF;
            ChocoboSetPacketMode(model, (u8*)getScratchAddr(0x80));
        }
    }
}
#undef SET_MOUNT_LIGHT
