//! PSYQ=3.3 CC1=2.6.3
#include <libetc.h>
#include "field/field_private.h"
#include "field/field_gte.h"

static u8* FieldModelCreatePktsForPart(FieldModelPart* part, FieldModelTexture* textures, u8* buffer);

s16 g_FieldSinCosTable[256][2] = {
    {0, 4096},
    {100, 4094},
    {200, 4091},
    {301, 4084},
    {401, 4076},
    {501, 4065},
    {601, 4051},
    {700, 4035},
    {799, 4017},
    {897, 3996},
    {995, 3973},
    {1092, 3947},
    {1189, 3919},
    {1284, 3889},
    {1379, 3856},
    {1474, 3821},
    {1567, 3784},
    {1659, 3744},
    {1751, 3702},
    {1841, 3658},
    {1930, 3612},
    {2018, 3563},
    {2105, 3513},
    {2191, 3460},
    {2275, 3405},
    {2358, 3348},
    {2439, 3289},
    {2519, 3229},
    {2598, 3166},
    {2675, 3101},
    {2750, 3034},
    {2824, 2966},
    {2896, 2896},
    {2966, 2824},
    {3034, 2750},
    {3101, 2675},
    {3166, 2598},
    {3229, 2519},
    {3289, 2439},
    {3348, 2358},
    {3405, 2275},
    {3460, 2191},
    {3513, 2105},
    {3563, 2018},
    {3612, 1930},
    {3658, 1841},
    {3702, 1751},
    {3744, 1659},
    {3784, 1567},
    {3821, 1474},
    {3856, 1379},
    {3889, 1284},
    {3919, 1189},
    {3947, 1092},
    {3973, 995},
    {3996, 897},
    {4017, 799},
    {4035, 700},
    {4051, 601},
    {4065, 501},
    {4076, 401},
    {4084, 301},
    {4091, 200},
    {4094, 100},
    {4096},
    {4094, -100},
    {4091, -200},
    {4084, -301},
    {4076, -401},
    {4065, -501},
    {4051, -601},
    {4035, -700},
    {4017, -799},
    {3996, -897},
    {3973, -995},
    {3947, -1092},
    {3919, -1189},
    {3889, -1284},
    {3856, -1379},
    {3821, -1474},
    {3784, -1567},
    {3744, -1659},
    {3702, -1751},
    {3658, -1841},
    {3612, -1930},
    {3563, -2018},
    {3513, -2105},
    {3460, -2191},
    {3405, -2275},
    {3348, -2358},
    {3289, -2439},
    {3229, -2519},
    {3166, -2598},
    {3101, -2675},
    {3034, -2750},
    {2966, -2824},
    {2896, -2896},
    {2824, -2966},
    {2750, -3034},
    {2675, -3101},
    {2598, -3166},
    {2519, -3229},
    {2439, -3289},
    {2358, -3348},
    {2275, -3405},
    {2191, -3460},
    {2105, -3513},
    {2018, -3563},
    {1930, -3612},
    {1841, -3658},
    {1751, -3702},
    {1659, -3744},
    {1567, -3784},
    {1474, -3821},
    {1379, -3856},
    {1284, -3889},
    {1189, -3919},
    {1092, -3947},
    {995, -3973},
    {897, -3996},
    {799, -4017},
    {700, -4035},
    {601, -4051},
    {501, -4065},
    {401, -4076},
    {301, -4084},
    {200, -4091},
    {100, -4094},
    {0, -4096},
    {-100, -4094},
    {-200, -4091},
    {-301, -4084},
    {-401, -4076},
    {-501, -4065},
    {-601, -4051},
    {-700, -4035},
    {-799, -4017},
    {-897, -3996},
    {-995, -3973},
    {-1092, -3947},
    {-1189, -3919},
    {-1284, -3889},
    {-1379, -3856},
    {-1474, -3821},
    {-1567, -3784},
    {-1659, -3744},
    {-1751, -3702},
    {-1841, -3658},
    {-1930, -3612},
    {-2018, -3563},
    {-2105, -3513},
    {-2191, -3460},
    {-2275, -3405},
    {-2358, -3348},
    {-2439, -3289},
    {-2519, -3229},
    {-2598, -3166},
    {-2675, -3101},
    {-2750, -3034},
    {-2824, -2966},
    {-2896, -2896},
    {-2966, -2824},
    {-3034, -2750},
    {-3101, -2675},
    {-3166, -2598},
    {-3229, -2519},
    {-3289, -2439},
    {-3348, -2358},
    {-3405, -2275},
    {-3460, -2191},
    {-3513, -2105},
    {-3563, -2018},
    {-3612, -1930},
    {-3658, -1841},
    {-3702, -1751},
    {-3744, -1659},
    {-3784, -1567},
    {-3821, -1474},
    {-3856, -1379},
    {-3889, -1284},
    {-3919, -1189},
    {-3947, -1092},
    {-3973, -995},
    {-3996, -897},
    {-4017, -799},
    {-4035, -700},
    {-4051, -601},
    {-4065, -501},
    {-4076, -401},
    {-4084, -301},
    {-4091, -200},
    {-4094, -100},
    {-4096},
    {-4094, 100},
    {-4091, 200},
    {-4084, 301},
    {-4076, 401},
    {-4065, 501},
    {-4051, 601},
    {-4035, 700},
    {-4017, 799},
    {-3996, 897},
    {-3973, 995},
    {-3947, 1092},
    {-3919, 1189},
    {-3889, 1284},
    {-3856, 1379},
    {-3821, 1474},
    {-3784, 1567},
    {-3744, 1659},
    {-3702, 1751},
    {-3658, 1841},
    {-3612, 1930},
    {-3563, 2018},
    {-3513, 2105},
    {-3460, 2191},
    {-3405, 2275},
    {-3348, 2358},
    {-3289, 2439},
    {-3229, 2519},
    {-3166, 2598},
    {-3101, 2675},
    {-3034, 2750},
    {-2966, 2824},
    {-2896, 2896},
    {-2824, 2966},
    {-2750, 3034},
    {-2675, 3101},
    {-2598, 3166},
    {-2519, 3229},
    {-2439, 3289},
    {-2358, 3348},
    {-2275, 3405},
    {-2191, 3460},
    {-2105, 3513},
    {-2018, 3563},
    {-1930, 3612},
    {-1841, 3658},
    {-1751, 3702},
    {-1659, 3744},
    {-1567, 3784},
    {-1474, 3821},
    {-1379, 3856},
    {-1284, 3889},
    {-1189, 3919},
    {-1092, 3947},
    {-995, 3973},
    {-897, 3996},
    {-799, 4017},
    {-700, 4035},
    {-601, 4051},
    {-501, 4065},
    {-401, 4076},
    {-301, 4084},
    {-200, 4091},
    {-100, 4094},
};

void FieldModelLoadBsxTexToVram(FieldModelTexture* textures, u32 count) {
    RECT imageRect;
    RECT clutRect;
    u32 i;

    for (i = 0; i < count; i++) {
        imageRect.x = textures[i].x;
        imageRect.y = textures[i].y;
        imageRect.w = textures[i].width;
        imageRect.h = textures[i].height;
        clutRect.x = textures[i].clutX;
        clutRect.y = textures[i].clutY;
        clutRect.w = textures[i].clutWidth;
        clutRect.h = textures[i].clutHeight;
        LoadImage(&imageRect, textures[i].image);
        LoadImage(&clutRect, textures[i].clut);
    }
}

// Sine and cosine of an angle as one word.
#define SIN_COS(angle) (*(s32*)&sinCos[angle])

#define SIN(sinCosWord) ((sinCosWord) << 16 >> 16)

#define COS(sinCosWord) (((sinCosWord) & ~0xFFFF) >> 16)

// Builds the matrices of the bones for a frame in the scratchpad and copies those of the bones that carry a part.
void FieldModelAnimCalcMtrxs(FieldModel* model, MATRIX* camera, s32 animationId, s32 frame) {
    s16 (*sinCos)[2] = g_FieldSinCosTable;
    MATRIX* matrices = (MATRIX*)getScratchAddr(0); // the model, then its bones
    FieldModelAnimation* animation;
    u32 i;
    s32 boneCount;
    s32 frameCount;
    s32 sinCosX;

    if (model->visible) {
        s32 sinX, cosX, sinY, cosY, sinZ, cosZ, sinXsinY, sinXcosY;

        animation = &model->animations[animationId];
        frameCount = animation->frameCount;
        matrices->t[0] = model->translationX;
        matrices->t[1] = model->translationY;
        matrices->t[2] = model->translationZ;
        sinCosX = SIN_COS(model->rotationX);
        cosX = COS(sinCosX);
        sinY = SIN(SIN_COS(model->rotationY));
        sinX = SIN(sinCosX);
        cosY = COS(SIN_COS(model->rotationY));
        sinXsinY = ((sinX * sinY << 4) & ~0xFFFF) >> 16;
        sinXcosY = ((sinX * cosY << 4) & ~0xFFFF) >> 16;
        sinZ = SIN(SIN_COS(model->rotationZ));
        cosZ = COS(SIN_COS(model->rotationZ));
        matrices->m[1][1] = sinCosX;
        matrices->m[0][0] = (sinXsinY * sinZ + cosY * cosZ) >> 12;
        matrices->m[1][0] = cosX * sinZ >> 12;
        matrices->m[2][0] = (sinXcosY * sinZ - sinY * cosZ) >> 12;
        matrices->m[0][2] = (sinXsinY * cosZ - cosY * sinZ) >> 12;
        matrices->m[1][2] = cosX * cosZ >> 12;
        matrices->m[2][2] = (sinXcosY * cosZ + sinY * sinZ) >> 12;
        matrices->m[0][1] = -cosX * sinY >> 12;
        matrices->m[2][1] = -cosX * cosY >> 12;
        if (model->parentId == -1) {
            gte_SetRotMatrix(camera);
            gte_SetTransMatrix(camera);
            gte_ldlv0(matrices->t);
            gte_rt();
            gte_stlvl(matrices->t);
            gte_ldclmv(matrices);
            gte_rtir();
            gte_stclmv(matrices);
            gte_ldclmv(&matrices->m[0][1]);
            gte_rtir();
            gte_stclmv(&matrices->m[0][1]);
            gte_ldclmv(&matrices->m[0][2]);
            gte_rtir();
            gte_stclmv(&matrices->m[0][2]);
        }

        boneCount = model->boneCount;
        for (i = 0; i < boneCount; i++) {
            u32 rotationX = 0;
            u32 rotationY = 0;
            u32 rotationZ = 0;
            FieldModelTrack* track = &animation->tracks[i];
            u8* rotations = &animation->rotations[frame];
            FieldModelBone* bone = &model->bones[i];
            MATRIX* matrix = &matrices[i + 1];
            MATRIX* parent;
            MATRIX* partMatrix;
            s32 translationTracks = *(s32*)&track->translationX;
            s32 rotationTracks = *(s32*)track; // the highest byte is translationZ
            s8 trackX = rotationTracks;
            s8 trackY = track->rotationY;
            s8 trackZ = track->rotationZ;

            if (trackX != -1) {
                rotationX = rotations[trackX * frameCount];
            }
            if (trackY != -1) {
                rotationY = rotations[trackY * frameCount];
            }
            if (trackZ != -1) {
                rotationZ = rotations[trackZ * frameCount];
            }
            parent = &matrices[bone->parentIndex + 1];
            if (bone->hasPart) {
                partMatrix = &model->partMatrices[i];
            } else {
                partMatrix = NULL;
            }
            gte_SetRotMatrix(parent);
            gte_SetTransMatrix(parent);
            if (rotationTracks >> 24 != -1) {
                matrix->t[2] =
                    bone->length + animation->translations[(rotationTracks >> 24) * animation->frameCount + frame];
            } else {
                matrix->t[2] = bone->length;
            }
            if ((s8)translationTracks != -1) {
                matrix->t[0] = animation->translations[((s8)translationTracks) * animation->frameCount + frame];
            } else {
                matrix->t[0] = 0;
            }
            if ((s8)(translationTracks >> 8) != -1) {
                matrix->t[1] = animation->translations[((s8)(translationTracks >> 8)) * animation->frameCount + frame];
            } else {
                matrix->t[1] = 0;
            }
            gte_ldlv0(matrix->t);
            gte_rt();
            gte_stlvl(matrix->t);
            sinCosX = SIN_COS(rotationX);
            {
                s32 cosX = COS(sinCosX);
                s32 sinY = SIN(SIN_COS(rotationY));
                s32 sinX = SIN(sinCosX);
                s32 cosY = COS(SIN_COS(rotationY));
                s32 sinZ = SIN(SIN_COS(rotationZ));
                s32 cosZ = COS(SIN_COS(rotationZ));
                s32 sinXsinY = (sinX * sinY << 4) >> 16;
                s32 sinXcosY = (sinX * cosY << 4) >> 16;

                matrix->m[0][0] = (sinXsinY * sinZ + cosY * cosZ) >> 12;
                matrix->m[1][0] = cosX * sinZ >> 12;
                matrix->m[2][0] = (sinXcosY * sinZ - cosZ * sinY) >> 12;
                gte_ldclmv(matrix);
                gte_rtir();
                if (partMatrix != NULL) {
                    partMatrix->t[0] = matrix->t[0];
                    partMatrix->t[1] = matrix->t[1];
                    partMatrix->t[2] = matrix->t[2];
                }
                gte_stclmv(matrix);
                matrix->m[0][1] = (sinXsinY * cosZ - cosY * sinZ) >> 12;
                matrix->m[1][1] = cosX * cosZ >> 12;
                matrix->m[2][1] = (sinXcosY * cosZ + sinY * sinZ) >> 12;
                gte_ldclmv(&matrix->m[0][1]);
                gte_rtir();
                if (partMatrix != NULL) {
                    partMatrix->m[0][0] = matrix->m[0][0];
                    partMatrix->m[1][0] = matrix->m[1][0];
                    partMatrix->m[2][0] = matrix->m[2][0];
                }
                gte_stclmv(&matrix->m[0][1]);
                matrix->m[0][2] = cosX * sinY >> 12;
                matrix->m[1][2] = -sinCosX;
                matrix->m[2][2] = cosX * cosY >> 12;
                gte_ldclmv(&matrix->m[0][2]);
                gte_rtir();
                if (partMatrix != NULL) {
                    partMatrix->m[0][1] = matrix->m[0][1];
                    partMatrix->m[1][1] = matrix->m[1][1];
                    partMatrix->m[2][1] = matrix->m[2][1];
                    gte_stclmv(&partMatrix->m[0][2]);
                }
                gte_stclmv(&matrix->m[0][2]);
            }
        }
        // The matrices are without the camera then, so it goes into matrix 0; FieldModelPrepareRender applies it.
        // Word by word: assigning the MATRIX gives other code.
        if (model->parentId != -1) {
            s32* dst = (s32*)model->partMatrices;
            s32* src = (s32*)camera;

            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = src[3];
            dst[4] = src[4];
            dst[5] = src[5];
            dst[6] = src[6];
            dst[7] = src[7];
        }
    }
}

// Lays out the matrices and the packets of a model in the buffer. Returns the end of what it used.
u8* FieldModelCreatePktsAndMtrxs(FieldModel* model, u8* buffer) {
    u32 i;

    model->partMatrices = (MATRIX*)buffer;
    buffer += model->boneCount * sizeof(MATRIX);
    for (i = 0; i < model->partCount; i++) {
        buffer = FieldModelCreatePktsForPart(&model->parts[i], model->textures, buffer);
    }
    return buffer;
}

static u8* FieldModelCreatePktsForPart(FieldModelPart* part, FieldModelTexture* textures, u8* buffer) {
    u32 bufferIndex;
    s32 size;
    u8* packets;
    u32 i;
    FieldModelTexture* texture;

    bufferIndex = 0;
    part->packets[0] = buffer;
    size = part->polyF3Count * sizeof(POLY_F3) + part->polyG3Count * sizeof(POLY_G3) +
           part->polyFT3Count * sizeof(POLY_FT3) + part->polyGT3Count * sizeof(POLY_GT3) +
           part->polyF4Count * sizeof(POLY_F4) + part->polyG4Count * sizeof(POLY_G4) +
           part->polyFT4Count * sizeof(POLY_FT4) + part->polyGT4Count * sizeof(POLY_GT4);
    part->packets[1] = buffer + size;
    do {
        packets = part->packets[bufferIndex];

        {
            POLY_GT4* poly = (POLY_GT4*)packets;
            u32 count = part->polyGT4Count;
            FieldModelPolyGT4* polygons = part->polyGT4;

            for (i = 0; i < count; i++) {
                texture = &textures[polygons[i].texture];
                *(u32*)&poly[i].r0 = polygons[i].colors[0];
                *(u32*)&poly[i].r1 = polygons[i].colors[1];
                *(u32*)&poly[i].r2 = polygons[i].colors[2];
                *(u32*)&poly[i].r3 = polygons[i].colors[3];
                *(u16*)&poly[i].u0 = polygons[i].texCoords[0];
                *(u16*)&poly[i].u1 = polygons[i].texCoords[1];
                *(u16*)&poly[i].u2 = polygons[i].texCoords[2];
                *(u16*)&poly[i].u3 = polygons[i].texCoords[3];
                poly[i].clut = getClut(texture->clutX, texture->clutY);
                poly[i].tpage = getTPage(texture->tp, texture->abr, texture->x, texture->y);
                setPolyGT4(&poly[i]);
            }
            packets = (u8*)(poly + count);
        }

        {
            POLY_FT4* poly = (POLY_FT4*)packets;
            u32 count = part->polyFT4Count;
            FieldModelPolyFT4* polygons = part->polyFT4;

            for (i = 0; i < count; i++) {
                texture = &textures[polygons[i].texture];
                *(u32*)&poly[i].r0 = polygons[i].color;
                *(u16*)&poly[i].u0 = polygons[i].texCoords[0];
                *(u16*)&poly[i].u1 = polygons[i].texCoords[1];
                *(u16*)&poly[i].u2 = polygons[i].texCoords[2];
                *(u16*)&poly[i].u3 = polygons[i].texCoords[3];
                poly[i].clut = getClut(texture->clutX, texture->clutY);
                poly[i].tpage = getTPage(texture->tp, texture->abr, texture->x, texture->y);
                setPolyFT4(&poly[i]);
            }
            packets = (u8*)(poly + count);
        }

        {
            POLY_GT3* poly = (POLY_GT3*)packets;
            u32 count = part->polyGT3Count;
            FieldModelPolyGT3* polygons = part->polyGT3;

            for (i = 0; i < count; i++) {
                //! @bug takes the texture of the first two polygons, should be polygons[i]
                texture = &textures[polygons[bufferIndex].vertices.index[3]];
                *(u32*)&poly[i].r0 = polygons[i].colors[0];
                *(u32*)&poly[i].r1 = polygons[i].colors[1];
                *(u32*)&poly[i].r2 = polygons[i].colors[2];
                *(u16*)&poly[i].u0 = polygons[i].texCoords[0];
                *(u16*)&poly[i].u1 = polygons[i].texCoords[1];
                *(u16*)&poly[i].u2 = polygons[i].texCoords[2];
                poly[i].clut = getClut(texture->clutX, texture->clutY);
                poly[i].tpage = getTPage(texture->tp, texture->abr, texture->x, texture->y);
                setPolyGT3(&poly[i]);
            }
            packets = (u8*)(poly + count);
        }

        {
            POLY_FT3* poly = (POLY_FT3*)packets;
            u32 count = part->polyFT3Count;
            FieldModelPolyFT3* polygons = part->polyFT3;

            for (i = 0; i < count; i++) {
                texture = &textures[polygons[i].vertices.index[3]];
                *(u32*)&poly[i].r0 = polygons[i].color;
                *(u16*)&poly[i].u0 = polygons[i].texCoords[0];
                *(u16*)&poly[i].u1 = polygons[i].texCoords[1];
                *(u16*)&poly[i].u2 = polygons[i].texCoords[2];
                poly[i].clut = getClut(texture->clutX, texture->clutY);
                poly[i].tpage = getTPage(texture->tp, texture->abr, texture->x, texture->y);
                setPolyFT3(&poly[i]);
            }
            packets = (u8*)(poly + count);
        }

        {
            POLY_F3* poly = (POLY_F3*)packets;
            u32 count = part->polyF3Count;
            FieldModelPolyF3* polygons = part->polyF3;

            for (i = 0; i < count; i++) {
                *(u32*)&poly[i].r0 = polygons[i].color;
                setPolyF3(&poly[i]);
            }
            packets = (u8*)(poly + count);
        }

        {
            POLY_G3* poly = (POLY_G3*)packets;
            u32 count = part->polyG3Count;
            FieldModelPolyG3* polygons = part->polyG3;

            for (i = 0; i < count; i++) {
                *(u32*)&poly[i].r0 = polygons[i].colors[0];
                *(u32*)&poly[i].r1 = polygons[i].colors[1];
                *(u32*)&poly[i].r2 = polygons[i].colors[2];
                setPolyG3(&poly[i]);
            }
            packets = (u8*)(poly + count);
        }

        {
            POLY_F4* poly = (POLY_F4*)packets;
            u32 count = part->polyF4Count;
            FieldModelPolyF4* polygons = part->polyF4;

            for (i = 0; i < count; i++) {
                *(u32*)&poly[i].r0 = polygons[i].color;
                setPolyF4(&poly[i]);
            }
            packets = (u8*)(poly + count);
        }

        {
            POLY_G4* poly = (POLY_G4*)packets;
            u32 count = part->polyG4Count;
            FieldModelPolyG4* polygons = part->polyG4;

            for (i = 0; i < count; i++) {
                *(u32*)&poly[i].r0 = polygons[i].colors[0];
                *(u32*)&poly[i].r1 = polygons[i].colors[1];
                *(u32*)&poly[i].r2 = polygons[i].colors[2];
                *(u32*)&poly[i].r3 = polygons[i].colors[3];
                setPolyG4(&poly[i]);
            }
        }
    } while (++bufferIndex < 2);
    return part->packets[1] + size;
}
