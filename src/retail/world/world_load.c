//! PSYQ=3.3 CC1=2.6.3
// Loads the models: one of the leader, a set for each state of the map, and the other members when they are needed.
#include "world_private.h"

#define CHARACTER_PACKETS ((u8*)0x8014FC00)
#define MODEL_PACKETS ((u8*)0x80117000)
#define PACKETS_END ((u8*)0x801BD7FF)
#define NOT_LOADED -1
#define MEMBERS_FILE 3      // follows those of the leaders
#define FIRST_MEMBER 13     // numbers above are of the members
#define FIRST_LIT_MEMBER 41 // these get a light of their own
#define MODEL_TRANSPARENT 24
#define PACKET ((u8*)0x1F800000)
#define PACKET_BONES (*(s32*)0x1F800000)
#define CLEAR_LIGHT()                                                                                                  \
    KAWAI_WRITE_S16(packet, 0, 0);                                                                                     \
    KAWAI_WRITE_S16(packet, 2, 0);                                                                                     \
    KAWAI_WRITE_S16(packet, 4, 0);                                                                                     \
    packet[6] = 1

typedef struct {
    u8 count;
    FieldModel* models;
} WorldModelFile;

typedef struct {
    /* 0x00 */ u32 size;
    /* 0x04 */ u32 file;     // offsets from here
    /* 0x08 */ u32 textures; // a size, then the images
    /* 0x0C */ WorldModelFile header;
} WorldModelPack;

#define CHARACTER_FILE ((WorldModelPack*)WORLD_CHARACTER_FILE)
#define MODEL_FILE ((WorldModelFile*)0x8013A800)

extern WorldModelPack* g_WorldMemberModels;
extern u8* g_WorldMemberPackets;
extern s8 g_WorldModelIndexes[NUM_WORLD_MODELS];
extern s8 g_WorldModelsUnpacked[NUM_WORLD_MODELS];
extern s8 g_WorldModelNumbers[][NUM_VEHICLE_MODELS]; // for each set
extern s32 g_WorldModelSet;
extern s32 g_WorldModelsReady;
extern s32 g_WorldMembersReady;
extern s32 g_WorldModelsUnused; // only cleared
extern s32 g_WorldMapDelay;     // until the blocks of the map take the memory again
extern s32 g_WorldCharacterReady;
extern s32 g_WorldCharacterModel;
extern s32 g_WorldCharacterLoading; // or of the members
extern s32 g_WorldHighwindRefitted;
extern u8 g_WorldKawaiBufferIndex[1];
extern void* g_WorldKawaiClippedVertices;
extern u8 g_WorldClippedVertices[];

void WmAbortMapLoading(void);
void WmApplyModelLightingById(s16 id, s16 light);
void WmApplyModelLightingToPacket(FieldModel* model, u8* packet);
void WmCalculateBoneMatrixes(FieldModel* model, MATRIX* m, s16 animation, s16 frame);
void WmCalculateModelLighting(FieldModel* model, u8* packet);
s32 WmGetModelTotalRenderPacketSize(FieldModel* model);
void WmInitLoadMapFileStruct(void);
u8* WmLoadModelPacketAndScale(FieldModel* model, u8* packets, s32 index);
void WmLoadPcCharModelFile(s16 model);
void WmLoadTexturesToVram(u32* textures);
void WmPackModelLoadFileCallback(void);
void WmPcCharModelLoadFileCallback(void);
void WmRemoveMutexPriority(s16 priority);
s32 WmReserveMapBuffer(s16 slot);
void WmUpdatePartTransparency(FieldModelPart* part, s32 on);
s32 WorldHasVehicles(void);

void WmInitModelVariablesAndArray(void) {
    s32 i;

    for (i = 0; i < NUM_WORLD_MODELS; i++) {
        g_WorldModelIndexes[i] = NOT_LOADED;
        g_WorldModelsUnpacked[i] = 0;
    }
    g_WorldMemberModels = NULL;
    g_WorldMemberPackets = NULL;
    g_WorldMembersReady = 0;
    g_WorldModelsReady = 0;
    g_WorldCharacterReady = 0;
    g_WorldModelsUnused = 0;
    g_WorldMapDelay = 0;
    g_WorldCharacterModel = 0;
    g_WorldCharacterLoading = 0;
    g_WorldModelSet = 0;
    g_WorldHighwindRefitted = 0;
    g_WorldKawaiClippedVertices = g_WorldClippedVertices;
}

void WmCalculateBonesAndLighting(FieldModel* model) {
    MATRIX m;
    u8* packet;
    u8* buffer;

    packet = PACKET;
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
    m.t[0] = m.t[1] = m.t[2] = 0;
    m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
    PACKET_BONES = 1;
    WmCalculateBoneMatrixes(model, &m, 0, 0);
    // Three colours, then the background, then the directions
    packet[0] = 64;
    packet[1] = 64;
    packet[2] = 64;
    packet[3] = 110;
    packet[4] = 110;
    packet[5] = 110;
    packet[6] = 170;
    packet[7] = 170;
    packet[8] = 170;
    packet[9] = 60;
    packet[10] = 60;
    packet[11] = 60;
    KAWAI_WRITE_S16(packet, 12, -659);
    KAWAI_WRITE_S16(packet, 14, 411);
    KAWAI_WRITE_S16(packet, 16, 4034);
    KAWAI_WRITE_S16(packet, 18, 1536);
    KAWAI_WRITE_S16(packet, 20, -3349);
    KAWAI_WRITE_S16(packet, 22, -1839);
    KAWAI_WRITE_S16(packet, 24, -2920);
    KAWAI_WRITE_S16(packet, 26, -1474);
    KAWAI_WRITE_S16(packet, 28, -2484);
    packet[30] = 0;
    WmCalculateModelLighting(model, packet);
    CLEAR_LIGHT();
    WmApplyModelLightingToPacket(model, packet);
    buffer = g_WorldKawaiBufferIndex;
    CLEAR_LIGHT();
    *buffer ^= 1;
    WmApplyModelLightingToPacket(model, packet);
    *buffer ^= 1;
    WmSetGteColourSettings();
}

void WmLoadPcCharModelFile(s16 model) {
    if (!g_WorldCharacterLoading && WmAddMutexPriority(2)) {
        g_WorldCharacterReady = 0;
        SysCdromStartLoadLzs(g_WorldCharacterFiles[model * 2 + FILE_SECTOR],
                             g_WorldCharacterFiles[model * 2 + FILE_SIZE], WORLD_CHARACTER_FILE,
                             WmPcCharModelLoadFileCallback);
        SystemCdromReadChain();
        g_WorldCharacterLoading = 1;
    }
    g_WorldCharacterModel = model;
}

void WmLoadPcCharModelIntoMemory(void) {
    FieldModel* model;

    WmLoadTexturesToVram((u32*)CHARACTER_FILE + (CHARACTER_FILE->textures >> 2) + 1);
    model = CHARACTER_FILE->header.models;
    WmLoadModelPacketAndScale(model, CHARACTER_PACKETS, 0);
    WmCalculateBonesAndLighting(model);
    g_WorldCharacterReady = 1;
    g_WorldModelIndexes[MODEL_CLOUD] = g_WorldModelIndexes[MODEL_TIFA] = g_WorldModelIndexes[MODEL_CID] = NOT_LOADED;
    g_WorldModelIndexes[g_WorldCharacterModel] = 0;
}

void WmPcCharModelLoadFileCallback(void) {
    if (g_WorldCharacterLoading) {
        g_WorldCharacterLoading = 0;
        WmRemoveMutexPriority(LOADS_MODEL);
        WmLoadPcCharModelIntoMemory();
    }
}

void WmLoadModelPacketsForSet(s16 set) {
    u8* packets;
    s32 i;
    s32 j;
    s8 index;
    FieldModel* model;
    FieldModelPart* parts;

    packets = MODEL_PACKETS;
    for (i = 0; i < MODEL_FILE->count; i++) {
        packets = WmLoadModelPacketAndScale(&MODEL_FILE->models[i], packets, i);
    }
    for (i = MODEL_HIGHWIND; i < NUM_VEHICLE_MODELS; i++) {
        index = g_WorldModelNumbers[g_WorldModelSet][i];
        g_WorldModelIndexes[i] = index;
        if (index >= 0 && i == MODEL_TRANSPARENT) {
            model = &MODEL_FILE->models[g_WorldModelIndexes[MODEL_TRANSPARENT] - 1];
            parts = (FieldModelPart*)(model->partsOffset + model->modelData);
            for (j = 0; j < model->partCount; j++) {
                WmUpdatePartTransparency(&parts[j], 1);
            }
        }
    }
    g_WorldModelsReady = 1;
}

void WorldMembersLoad(void) {
    if (g_WorldCharacterLoading) {
        return;
    }
    WmAbortMapLoading();
    g_WorldMemberModels = (WorldModelPack*)WmReserveMapBuffer(2);
    if (WmAddMutexPriority(LOADS_MODEL)) {
        g_WorldCharacterLoading = 1;
        g_WorldMembersReady = 0;
        SysCdromStartLoadLzs(g_WorldCharacterFiles[MEMBERS_FILE * 2 + FILE_SECTOR],
                             g_WorldCharacterFiles[MEMBERS_FILE * 2 + FILE_SIZE], (u_long*)g_WorldMemberModels,
                             WmPackModelLoadFileCallback);
        SystemCdromReadChain();
    }
}

void WmLoadPackModelsIntoMemory(void) {
    WorldModelPack* pack = g_WorldMemberModels;
    s32 i;
    s32 offset;

    g_WorldMembersReady = 1;
    offset = ((pack->textures >> 2) << 2) + 4;
    g_WorldMemberPackets = (u8*)(offset + (s32)pack);
    for (i = MODEL_MEMBERS; i < NUM_WORLD_MODELS; i++) {
        g_WorldModelIndexes[i] = i - MODEL_MEMBERS + FIRST_MEMBER;
        if (g_WorldModelIndexes[i] >= 0 && i >= FIRST_LIT_MEMBER && i < NUM_WORLD_MODELS) {
            WmApplyModelLightingById(i, 0);
        }
    }
}

void WmPackModelLoadFileCallback(void) {
    if (g_WorldCharacterLoading) {
        g_WorldCharacterLoading = 0;
        WmRemoveMutexPriority(LOADS_MODEL);
        WmLoadPackModelsIntoMemory();
    }
}

void WorldMembersRemove(void) {
    s32 i;

    if (g_WorldMembersReady) {
        g_WorldMembersReady = 0;
        g_WorldMapDelay = 3;
        for (i = 0; i < NUM_WORLD_MODELS; i++) {
            g_WorldModelsUnpacked[i] = 0;
        }
        for (i = MODEL_MEMBERS; i < NUM_WORLD_MODELS; i++) {
            g_WorldModelIndexes[i] = NOT_LOADED;
        }
    }
}

void WorldUpdateLoading(void) {
    if (g_WorldCharacterLoading) {
        SystemCdromReadChain();
    }
    if (g_WorldMembersReady && WorldHasVehicles() == 0) {
        WorldMembersRemove();
    }
    if (g_WorldMapDelay && --g_WorldMapDelay == 0) {
        WmInitLoadMapFileStruct();
    }
}

FieldModel* WmGetModelDataByModelId(s16 id) {
    FieldModel* model;
    s32 index;

    if (id < 0 || id >= NUM_WORLD_MODELS) {
        id = 0;
    }
    if (g_WorldModelIndexes[id] < 0) {
        if (id < MODEL_HIGHWIND) {
            WmLoadPcCharModelFile(id);
        } else if (id < NUM_VEHICLE_MODELS) {
            return NULL;
        }
    }
    if (id < MODEL_HIGHWIND) {
        return g_WorldCharacterReady ? CHARACTER_FILE->header.models : NULL;
    }
    if (id < NUM_VEHICLE_MODELS) {
        return g_WorldModelsReady ? &MODEL_FILE->models[g_WorldModelIndexes[id] - 1] : NULL;
    }
    if (g_WorldMembersReady) {
        index = g_WorldModelIndexes[id] - FIRST_MEMBER;
        if (!g_WorldModelsUnpacked[id]) {
            model = &g_WorldMemberModels->header.models[index];
            if (WmGetModelTotalRenderPacketSize(model) + g_WorldMemberPackets > PACKETS_END) {
                WmDebugError(8);
            }
            g_WorldMemberPackets = WmLoadModelPacketAndScale(model, g_WorldMemberPackets, index);
            if (id < FIRST_LIT_MEMBER) {
                WmCalculateBonesAndLighting(model);
            }
            g_WorldModelsUnpacked[id] = 1;
        }
        return &g_WorldMemberModels->header.models[index];
    }
    return NULL;
}

void WorldModelsLoad(s16 set) {
    g_WorldModelSet = set;
    WmLoadModelPacketsForSet(set);
}
