//! PSYQ=3.3 COMM=true
#include <libetc.h>
#include "field/field_private.h"

typedef struct {
    u32 size;
    u32 sectionOffset;
} FieldBsxFile;
typedef struct {
    u32 pad;
    u32 modelCount;
    u32 texturesOffset;
    u32 workspaceEndOffset;
} FieldBsxSection;
typedef struct {
    u32 size;
    u8 textureCount;
    u8 tdbOffsetHigh;
    u16 tdbOffsetLow;
} FieldBsxTextures;
typedef struct {
    u16 width;
    u16 height;
    u16 x;
    u16 y;
    u32 dataOffset;
} FieldBsxTexture;
typedef struct {
    u16 modelId;
    u16 scale;
    u32 dataOffset;
    u8 ambientR;
    u8 ambientG;
    u8 ambientB;
    u8 pad;
    u16 light1X;
    u16 light1Y;
    u16 light1Z;
    s8 boneStart;
    u8 boneEnd;
    u8 light1R;
    u8 light1G;
    u8 light1B;
    u8 boneCount;
    u16 light2X;
    u16 light2Y;
    u16 light2Z;
    s8 partStart;
    u8 partsEnd;
    u8 light2R;
    u8 light2G;
    u8 light2B;
    u8 partCount;
    u16 light3X;
    u16 light3Y;
    u16 light3Z;
    s8 animationStart;
    u8 animationEnd;
    u8 light3R;
    u8 light3G;
    u8 light3B;
    u8 animationCount;
} FieldBsxModel;
// FieldTdbEntry.type
enum { TDB_MEMORY, TDB_FACE_TEXTURE, TDB_FACE_PALETTE, TDB_VRAM };

typedef struct {
    u32 type;
    u32 sourceOffset;
    u32 size;
    union {
        void* destination;
        u32 index;
        RECT rect;
    } target;
} FieldTdbEntry;
typedef struct {
    s32 count;
    u32 pad;
} FieldTdbHeader;

static u8* FieldModelCreatePktsAndScale(FieldModel* model, u8* nextFree, s32 modelId);
static u8* FieldModelCreatePktsForPart(FieldModelPart* part, u8* nextFree, s32 relocate, s32 modelId);
static void FieldModelLoadBsxTexToVram(FieldBsxTextures* textures);
static void FieldModelBsxTdbModify(u8* data);
static u8* FieldModelLoadBcx(FieldModelLoaderHeader* header, FieldModelData* models, u8* nextFree, u32 modelIndex);

u8 g_FieldPrimitiveBufferIndex;
FieldFaceTextureHeader* g_FieldFaceTextureData;
FieldSplashEntry* g_FieldKawaiSplashEntries;
u8* g_FieldModelLoadCursor;

u8* LoadLocalFieldModelAndInitAll(FieldModelLoaderHeader* header, FieldModelData* models, const u32* options,
                                  void* data) {
    MATRIX identity;
    RECT rect;
    FieldModelLoaderData* loader = (FieldModelLoaderData*)(header + 1);
    u8* workspaceEnd;
    Yamada* fileInfo;
    FieldBsxFile* file;
    FieldBsxSection* section;
    FieldBsxTextures* textures;
    FieldBsxModel* model;
    FieldBsxModel* copyModelSrc;
    FieldBsxModel* copyModelDst;
    FieldModel* entry;
    u32* src;
    u32* copySrc;
    u32* copyDst;
    u32 byteSize;
    u32* bones;
    // The structs as words, assigning them does not match. Word 6 of a part and 3 of an animation is "data".
    u32 (*parts)[8];
    u32 (*anims)[4];
    u8* nextFree;
    u8* params = (u8*)getScratchAddr(0);
    u8* bufferIndex;
    u32 modelCount;
    s32 i, j, k;
    u32 count;
    s32 modelId;
    s32 words;
    s32 wholeWords;
    s32 blocks;
    u32 relocation;
    u_long loaderAddress;

    fileInfo = FIELD_MODEL_SCRATCH->globalModels;
    file = data;
    // The first byte: read the file named in the scratchpad; 0 = data is that file already
    if (*(u8*)options) {
        SysCdromStartLoadLzs(fileInfo->loc, fileInfo->len, (u_long*)file, NULL);
        while (SystemCdromReadChain()) {
        }
    } else {
        copySrc = (u32*)file;
        byteSize = file->size;
        copyDst = (u32*)g_FieldModelLoadCursor;
        wholeWords = byteSize >> 2;
        byteSize &= 3;
        words = wholeWords + (byteSize != 0);
        blocks = words / 4;
        for (k = 0; k < blocks; k++) {
            copyDst[0] = copySrc[0];
            copyDst[1] = copySrc[1];
            copyDst[2] = copySrc[2];
            copyDst[3] = copySrc[3];
            copyDst += 4;
            copySrc += 4;
        }
        for (k = blocks * 4; k < words; k++) {
            *copyDst++ = *copySrc++;
        }
        file = (FieldBsxFile*)g_FieldModelLoadCursor;
    }
    section = (FieldBsxSection*)((u8*)file + file->sectionOffset);
    textures = (FieldBsxTextures*)((u8*)section + section->texturesOffset);
    if (textures->tdbOffsetHigh || textures->tdbOffsetLow) {
        FieldModelBsxTdbModify((u8*)textures + ((textures->tdbOffsetHigh << 16) | textures->tdbOffsetLow));
    }
    FieldModelLoadBsxTexToVram(textures);
    DrawSync(0);

    relocation = (u32)file - 0x80000000;
    modelCount = section->modelCount;
    for (i = 0; i < modelCount; i++) {
        if (loader[i].used) {
            j = 0;
            model = &((FieldBsxModel*)(section + 1))[i];
            entry = &models->models[loader[i].modelEntryIndex];
            entry->scale = model->scale;
            src = (u32*)((u8*)model + model->dataOffset);
            count = model->boneCount;
            bones = (u32*)entry->modelData;
            for (; j < count; j++) {
                bones[model->boneStart + j] = *src++;
            }
            count = model->partCount;
            parts = (u32 (*)[8])(entry->modelData + entry->partsOffset);
            for (j = 0; j < count; j++) {
                parts[model->partStart + j][0] = src[0];
                parts[model->partStart + j][1] = src[1];
                parts[model->partStart + j][2] = src[2];
                parts[model->partStart + j][3] = src[3];
                parts[model->partStart + j][4] = src[4];
                parts[model->partStart + j][5] = src[5];
                parts[model->partStart + j][6] = src[6];
                parts[model->partStart + j][7] = src[7];
                parts[model->partStart + j][6] = relocation + src[6];
                src += 8;
            }
            count = model->animationCount;
            anims = (u32 (*)[4])(entry->modelData + entry->animationOffset);
            for (j = 0; j < count; j++) {
                anims[model->animationStart + j][0] = src[0];
                anims[model->animationStart + j][1] = src[1];
                anims[model->animationStart + j][2] = src[2];
                anims[model->animationStart + j][3] = src[3];
                anims[model->animationStart + j][3] = relocation + src[3];
                src += 4;
            }
        }
    }

    workspaceEnd = (u8*)section + section->workspaceEndOffset;
    copyModelSrc = (FieldBsxModel*)(section + 1);
    copyModelDst = (FieldBsxModel*)workspaceEnd;
    for (i = 0; i < modelCount; i++) {
        u32* modelSrc = (u32*)&copyModelSrc[i];
        u32* modelDst = (u32*)&copyModelDst[i];
        modelDst[0] = modelSrc[0];
        modelDst[1] = modelSrc[1];
        modelDst[2] = modelSrc[2];
        modelDst[3] = modelSrc[3];
        modelDst[4] = modelSrc[4];
        modelDst[5] = modelSrc[5];
        modelDst[6] = modelSrc[6];
        modelDst[7] = modelSrc[7];
        modelDst[8] = modelSrc[8];
        modelDst[9] = modelSrc[9];
        modelDst[10] = modelSrc[10];
        modelDst[11] = modelSrc[11];
    }

    nextFree = (u8*)section;
    for (i = 0; i < modelCount; i++) {
        FieldModelLoaderData* entry = loader;
        model = &((FieldBsxModel*)workspaceEnd)[i];

        // "&loader[i]" does not match
        loaderAddress = (u_long)entry;
        entry = (FieldModelLoaderData*)(i * sizeof(FieldModelLoaderData) + loaderAddress);
        if (entry->used) {
            modelId = entry->modelEntryIndex;
            nextFree = FieldModelCreatePktsAndScale(&models->models[modelId], nextFree, modelId);
            if (models->models[modelId].textureFaceId < NUM_FACES) {
                setRECT(&rect, 320, 480 + modelId, 16, 1);
                LoadImage(&rect, (u_long*)((u8*)g_FieldFaceTextureData + g_FieldFaceTextureData->palettesOffset +
                                           models->models[modelId].textureFaceId * FACE_PALETTE_SIZE));
                params[0] = 0;
                params[1] = 0;
                params[2] = 0;
                params[3] = modelId;
                KawaiLoadEyesMouthTexToVram(&models->models[modelId], params);
            }
            identity.m[0][0] = identity.m[1][1] = identity.m[2][2] = 4096;
            identity.m[0][1] = identity.m[0][2] = identity.m[1][0] = identity.m[1][2] = identity.m[2][0] =
                identity.m[2][1] = identity.t[0] = identity.t[1] = identity.t[2] = 0;
            *(u32*)getScratchAddr(0) = KAWAI_MOVE_BONES;
            FieldModelAnimCalcMtrxs(&models->models[modelId], &identity, 0, 0);
            params[0] = model->ambientR;
            params[1] = model->ambientG;
            params[2] = model->ambientB;
            params[KAWAI_LIGHT_COLOR(0)] = model->light1R;
            params[KAWAI_LIGHT_COLOR(0) + 1] = model->light1G;
            params[KAWAI_LIGHT_COLOR(0) + 2] = model->light1B;
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(0, 0), model->light1X);
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(0, 1), model->light1Y);
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(0, 2), model->light1Z);
            params[KAWAI_LIGHT_COLOR(1)] = model->light2R;
            params[KAWAI_LIGHT_COLOR(1) + 1] = model->light2G;
            params[KAWAI_LIGHT_COLOR(1) + 2] = model->light2B;
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(1, 0), model->light2X);
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(1, 1), model->light2Y);
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(1, 2), model->light2Z);
            params[KAWAI_LIGHT_COLOR(2)] = model->light3R;
            params[KAWAI_LIGHT_COLOR(2) + 1] = model->light3G;
            params[KAWAI_LIGHT_COLOR(2) + 2] = model->light3B;
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(2, 0), model->light3X);
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(2, 1), model->light3Y);
            KAWAI_WRITE_S16(params, KAWAI_LIGHT_DIR(2, 2), model->light3Z);
            params[KAWAI_LIGHT_FORCE] = 0;
            KawaiLightingApplyToModel(&models->models[modelId], params);
            KAWAI_WRITE_S16(params, 0, 0);
            KAWAI_WRITE_S16(params, 2, 0);
            KAWAI_WRITE_S16(params, 4, 0);
            params[6] = KAWAI_LIGHT_ALL;
            KawaiAddColorToModel(&models->models[modelId], params);
            bufferIndex = &g_FieldPrimitiveBufferIndex;
            *bufferIndex ^= 1;
            KAWAI_WRITE_S16(params, 0, 0);
            KAWAI_WRITE_S16(params, 2, 0);
            KAWAI_WRITE_S16(params, 4, 0);
            params[6] = KAWAI_LIGHT_ALL;
            KawaiAddColorToModel(&models->models[modelId], params);
            *bufferIndex ^= 1;
        }
    }

    g_FieldKawaiSplashEntries = (FieldSplashEntry*)workspaceEnd;
    return workspaceEnd;
}

#include "field_model_packets.inc"

static void FieldModelLoadBsxTexToVram(FieldBsxTextures* textures) {
    RECT rect;
    u32 i;
    u32 count = textures->textureCount;
    FieldBsxTexture* texture = (FieldBsxTexture*)(textures + 1);

    for (i = 0; i < count; i++) {
        setRECT(&rect, texture[i].x, texture[i].y, texture[i].width, texture[i].height);
        LoadImage(&rect, (u_long*)((u8*)textures + texture[i].dataOffset));
    }
}

static void FieldModelBsxTdbModify(u8* data) {
    FieldTdbHeader* header = (FieldTdbHeader*)data;
    FieldTdbEntry* entries;
    s32 count;
    s32 i;

    if (header && (count = header->count)) {
        entries = (FieldTdbEntry*)(header + 1);
        for (i = 0; i < count; i++) {
            switch (entries[i].type) {
            case TDB_MEMORY:
                memcpy(entries[i].target.destination, data + entries[i].sourceOffset, entries[i].size);
                break;
            case TDB_FACE_TEXTURE:
                if (entries[i].target.index < g_FieldFaceTextureData->textureCount) {
                    memcpy((u8*)g_FieldFaceTextureData + g_FieldFaceTextureData->texturesOffset +
                               entries[i].target.index * FACE_TEXTURE_SIZE,
                           data + entries[i].sourceOffset, FACE_TEXTURE_SIZE);
                }
                break;
            case TDB_FACE_PALETTE:
                if (entries[i].target.index < g_FieldFaceTextureData->paletteCount) {
                    memcpy((u8*)g_FieldFaceTextureData + g_FieldFaceTextureData->palettesOffset +
                               entries[i].target.index * FACE_PALETTE_SIZE,
                           data + entries[i].sourceOffset, FACE_PALETTE_SIZE);
                }
                break;
            case TDB_VRAM:
                LoadImage(&entries[i].target.rect, (u_long*)(data + entries[i].sourceOffset));
                break;
            }
        }
    }
}

u8* FieldModelStructInit(FieldModelLoaderHeader* header, FieldModelData* modelData) {
    FieldModelLoaderData* loaders;
    FieldModel* entry;
    u8* buffer;
    s16 partsOffset;
    u32 i;

    buffer = (u8*)modelData;
    modelData->modelCount = 0;
    loaders = (FieldModelLoaderData*)(header + 1);
    for (i = 0; i < header->modelCount; i++) {
        if (loaders[i].used) {
            loaders[i].modelEntryIndex = modelData->modelCount;
            modelData->modelCount++;
        } else {
            loaders[i].modelEntryIndex = NO_MODEL;
        }
    }

    modelData->reserved1 = 0;
    modelData->reserved0 = 0;
    modelData->models = (FieldModel*)(modelData + 1);
    modelData->reserved2 = NULL;
    buffer += sizeof(FieldModelData) + modelData->modelCount * sizeof(FieldModel);
    for (i = 0; i < header->modelCount; i++) {
        if (loaders[i].used) {
            if (loaders[i].globalModelId >= GLOBAL_MODEL_CLOUD && loaders[i].globalModelId <= GLOBAL_MODEL_VINCENT &&
                loaders[i].animationCount < 3) {
                loaders[i].animationCount = 3;
            }
            entry = &modelData->models[loaders[i].modelEntryIndex];
            entry->visible = 1;
            entry->kawaiType = KAWAI_NONE;
            entry->boneCount = loaders[i].boneCount;
            entry->partCount = loaders[i].partCount;
            entry->animationCount = loaders[i].animationCount;
            entry->rotationZ = 0;
            entry->rotationY = 0;
            entry->rotationX = 0;
            entry->translationZ = 0;
            entry->translationY = 0;
            entry->translationX = 0;
            entry->globalModelId = loaders[i].globalModelId;
            entry->textureFaceId = loaders[i].textureFaceId;
            entry->scale = 4096;
            partsOffset = loaders[i].boneCount * sizeof(FieldModelBone);
            entry->partsOffset = partsOffset;
            entry->animationOffset = partsOffset + loaders[i].partCount * sizeof(FieldModelPart);
            entry->modelData = buffer;
            entry->partMatrices = NULL;
            buffer += loaders[i].boneCount * sizeof(FieldModelBone) + loaders[i].partCount * sizeof(FieldModelPart) +
                      loaders[i].animationCount * sizeof(FieldModelAnimation);
        }
    }
    g_FieldModelLoadCursor = NULL;
    return buffer;
}

u8* FieldModelLoadGlobalModels(FieldModelLoaderHeader* header, FieldModelData* modelData, u8* buffer,
                               s32 loadTextures) {
    Yamada* request;
    Yamada* globalModels;
    u32 i;

    globalModels = FIELD_MODEL_SCRATCH->globalModels;
    request = FIELD_MODEL_SCRATCH->faceTexture;
    for (i = 0; i < header->modelCount; i++) {
        FIELD_MODEL_SCRATCH->globalModels = globalModels;
        buffer = FieldModelLoadBcx(header, modelData, buffer, i);
    }
    if (loadTextures) {
        SysCdromStartLoadLzs(request->loc, request->len, (u_long*)g_FieldFaceTextureData, NULL);
        while (SystemCdromReadChain()) {
        }
    }
    return buffer;
}

static u8* FieldModelLoadBcx(FieldModelLoaderHeader* header, FieldModelData* models, u8* nextFree, u32 modelIndex) {
    FieldModelLoaderData* loader = (FieldModelLoaderData*)(header + 1);
    // "&loader[modelIndex]" does not match
    FieldModelLoaderData* entry = (FieldModelLoaderData*)(modelIndex * sizeof(FieldModelLoaderData) + (u32)loader);
    Yamada* fileInfo = FIELD_MODEL_SCRATCH->globalModels;
    s32 globalModelId;
    u32 relocation;
    u32 i, j;
    u32 count;
    u32 copyCount;
    u32 existingIndex;
    FieldModel* source;
    FieldModel* model;
    u32* sourceBones;
    u32* bones;
    // The structs as words, assigning them does not match. Word 6 of a part and 3 of an animation is "data".
    u32 (*partSrc)[8];
    u32 (*partDst)[8];
    u32 (*animationSrc)[4];
    u32 (*animationDst)[4];

    if (entry->used) {
        globalModelId = entry->globalModelId;
        if (globalModelId >= GLOBAL_MODEL_CLOUD && globalModelId <= GLOBAL_MODEL_VINCENT) {
            if (!entry->globalModelLoaded) {
                switch (globalModelId) {
                case GLOBAL_MODEL_CLOUD:
                    SysCdromStartLoadLzs(fileInfo[0].loc, fileInfo[0].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_AERITH:
                    SysCdromStartLoadLzs(fileInfo[1].loc, fileInfo[1].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_BARRET:
                    SysCdromStartLoadLzs(fileInfo[2].loc, fileInfo[2].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_TIFA:
                    SysCdromStartLoadLzs(fileInfo[3].loc, fileInfo[3].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_RED:
                    SysCdromStartLoadLzs(fileInfo[4].loc, fileInfo[4].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_CID:
                    SysCdromStartLoadLzs(fileInfo[5].loc, fileInfo[5].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_YUFFIE:
                    SysCdromStartLoadLzs(fileInfo[6].loc, fileInfo[6].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_CAITSITH:
                    SysCdromStartLoadLzs(fileInfo[7].loc, fileInfo[7].len, (u_long*)nextFree, NULL);
                    break;
                case GLOBAL_MODEL_VINCENT:
                    SysCdromStartLoadLzs(fileInfo[8].loc, fileInfo[8].len, (u_long*)nextFree, NULL);
                    break;
                }
                while (SystemCdromReadChain()) {
                }
                for (i = 0; i < header->modelCount; i++) {
                    if (loader[i].globalModelId == globalModelId) {
                        loader[i].globalModelLoaded = 1;
                    }
                }
                model = &models->models[loader[modelIndex].modelEntryIndex];
                source = (FieldModel*)(nextFree + ((FieldBsxFile*)nextFree)->sectionOffset);
                relocation = (u32)nextFree - 0x80000000;
                count = source->boneCount;
                source->modelData = (u8*)(relocation + (u32)source->modelData);
                sourceBones = (u32*)source->modelData;
                bones = (u32*)model->modelData;
                for (i = 0; i < count; i++) {
                    bones[i] = sourceBones[i];
                }
                count = source->partCount;
                partDst = (u32 (*)[8])(model->modelData + model->partsOffset);
                partSrc = (u32 (*)[8])(source->modelData + source->partsOffset);
                for (i = 0; i < count; i++) {
                    partDst[i][0] = partSrc[i][0];
                    partDst[i][1] = partSrc[i][1];
                    partDst[i][2] = partSrc[i][2];
                    partDst[i][3] = partSrc[i][3];
                    partDst[i][4] = partSrc[i][4];
                    partDst[i][5] = partSrc[i][5];
                    partDst[i][6] = partSrc[i][6];
                    partDst[i][7] = partSrc[i][7];

                    partDst[i][6] = relocation + partSrc[i][6];
                }
                count = source->animationCount;
                animationDst = (u32 (*)[4])(model->modelData + model->animationOffset);
                animationSrc = (u32 (*)[4])(source->modelData + source->animationOffset);
                for (i = 0; i < count; i++) {
                    animationDst[i][0] = animationSrc[i][0];
                    animationDst[i][1] = animationSrc[i][1];
                    animationDst[i][2] = animationSrc[i][2];
                    animationDst[i][3] = animationSrc[i][3];

                    animationDst[i][3] = relocation + animationSrc[i][3];
                }
                g_FieldModelLoadCursor = (u8*)source;
                return (u8*)source;
            }
            for (existingIndex = 0; existingIndex < modelIndex; existingIndex++) {
                if (loader[existingIndex].globalModelId == globalModelId) {
                    model = &models->models[loader[modelIndex].modelEntryIndex];
                    // Bug: this should be the modelEntryIndex, which is lower if a model before it is not used.
                    source = &models->models[existingIndex];
                    bones = (u32*)model->modelData;
                    copyCount = source->boneCount;
                    sourceBones = (u32*)source->modelData;
                    for (j = 0; j < copyCount; j++) {
                        bones[j] = sourceBones[j];
                    }
                    copyCount = source->partCount;
                    partDst = (u32 (*)[8])(model->modelData + model->partsOffset);
                    partSrc = (u32 (*)[8])(source->modelData + source->partsOffset);
                    for (j = 0; j < copyCount; j++) {
                        partDst[j][0] = partSrc[j][0];
                        partDst[j][1] = partSrc[j][1];
                        partDst[j][2] = partSrc[j][2];
                        partDst[j][3] = partSrc[j][3];
                        partDst[j][4] = partSrc[j][4];
                        partDst[j][5] = partSrc[j][5];
                        partDst[j][6] = partSrc[j][6];
                        partDst[j][7] = partSrc[j][7];
                    }
                    copyCount = source->animationCount;
                    animationDst = (u32 (*)[4])(model->modelData + model->animationOffset);
                    animationSrc = (u32 (*)[4])(source->modelData + source->animationOffset);
                    for (j = 0; j < copyCount; j++) {
                        animationDst[j][0] = animationSrc[j][0];
                        animationDst[j][1] = animationSrc[j][1];
                        animationDst[j][2] = animationSrc[j][2];
                        animationDst[j][3] = animationSrc[j][3];
                    }
                    break;
                }
            }
            g_FieldModelLoadCursor = nextFree;
        }
    }
    return nextFree;
}
