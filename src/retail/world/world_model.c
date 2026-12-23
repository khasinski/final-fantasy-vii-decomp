//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define PACKET ((u8*)0x1F800000)
#define PACKET_BONES (*(s32*)0x1F800000)

#define WATER_TERRAINS 0x060400FA
enum { KAWAI_NONE = -1, KAWAI_WATER = 12 };

void WmDrawGroundQuad(s16 halfX, s16 halfZ, s16 y, s16 angle, POLY_FT4* prim, s32 offsetY);
void WmSetModelTransformMatrix(FieldModel* model, SVECTOR* rotation, MATRIX* m, s32 isPlayer);
void WmSetCalculateAllPartsLighting(FieldModel* model);
void WmCalculateBoneMatrixes(FieldModel* model, MATRIX* m, s16 animation, s16 frame);
void WmApplyModelWater(FieldModel* model, u8* packet);
void WmCalculateModelLighting(FieldModel* model, u8* packet);
void WmSetGteColourSettings(void);
void WmUpdateModelPacket2(FieldModel* model);

// The higher above the ground, the smaller and lighter the shadow
void WorldActorDrawShadow(WorldActor* actor) {
    POLY_FT4* shadow;
    s32 size;
    s16 width;

    size = 32 - ((actor->pos.vy - actor->unk48) >> 8);
    if (size < 0) {
        size = 0;
    }
    shadow = &actor->shadow[WmGetCurrRenderBufferId()];
    shadow->r0 = shadow->g0 = shadow->b0 = size;
    size = 100 - ((actor->pos.vy - actor->unk48) >> 6);
    switch (actor->model) {
    case 4:
    case 19:
    case 41:
    case 42:
        size = size * 3u / 2;
        width = size;
        break;
    case 3:
        width = size * 2;
        size = size * 6;
        break;
    case 11:
        width = size * 6;
        size = size * 12;
        break;
    default:
        width = size;
        break;
    }
    WmDrawGroundQuad(width, size, actor->unk48, actor->angle + (actor->turn + 0x800) + WorldGetCameraRoll() * 4, shadow,
                     0);
}

// Models 29 and 30 came after the first release
#ifdef RETAIL_JP
#define IS_ALWAYS_WET(model) 0
#define IS_LATER_SUNKEN(model) 0
#else
#define IS_ALWAYS_WET(model) ((model) == 29)
#define IS_LATER_SUNKEN(model) ((model) == 30)
#endif

// Copies word by word, unlike the assignment of the structure
#define COPY_MATRIX(to, from)                                                                                          \
    {                                                                                                                  \
        s32* target = (s32*)(to);                                                                                      \
        s32* source = (s32*)(from);                                                                                    \
        target[0] = source[0];                                                                                         \
        target[1] = source[1];                                                                                         \
        target[2] = source[2];                                                                                         \
        target[3] = source[3];                                                                                         \
        target[4] = source[4];                                                                                         \
        target[5] = source[5];                                                                                         \
        target[6] = source[6];                                                                                         \
        target[7] = source[7];                                                                                         \
    }

void WmUpdateModelByAnimationFrame(FieldModel* model, WorldActor* actor, s16 animation, s16 frame, SVECTOR* rotation) {
    MATRIX m;
    MATRIX identity;
    u8* packet;
    u8 id;
    s32 terrain;
    s32 light;

    packet = PACKET;
    id = 255;
    if (actor != NULL) {
        id = actor->model;
    }
    WmSetModelTransformMatrix(model, rotation, &m, id == WmGetModelIdFromPcEntity());
    terrain = actor != NULL ? actor->walkmesh & 0x1F : 0;
    model->kawaiType = KAWAI_NONE;
    if (((WATER_TERRAINS >> terrain) & 1 && WmGetWmId() != 2 && id != 3 && id != 25) || IS_ALWAYS_WET(id)) {
        model->kawaiType = KAWAI_WATER;
    }
    if (actor != NULL && actor->kawaiType == KAWAI_WATER && model->kawaiType <= 0) {
        WmSetCalculateAllPartsLighting(model);
    }
    if (actor != NULL) {
        actor->kawaiType = model->kawaiType;
    }
    if (model->kawaiType > 0) {
        if (model->kawaiType == 4 || model->kawaiType == 8 || model->kawaiType == 9 || model->kawaiType == 11 ||
            model->kawaiType == 12) {
            identity.m[0][0] = identity.m[1][1] = identity.m[2][2] = 0x1000;
            identity.t[0] = identity.t[1] = identity.t[2] = 0;
            identity.m[0][1] = identity.m[0][2] = identity.m[1][0] = identity.m[1][2] = identity.m[2][0] =
                identity.m[2][1] = 0;
            PACKET_BONES = 3;
            WmCalculateBoneMatrixes(model, &identity, animation, frame);
            COPY_MATRIX(model->partMatrices, &m);
        } else {
            PACKET_BONES = 3;
            WmCalculateBoneMatrixes(model, &m, animation, frame);
        }
    } else {
        PACKET_BONES = 3;
        WmCalculateBoneMatrixes(model, &m, animation, frame);
    }
    if (actor != NULL && model->kawaiType == KAWAI_WATER) {
        packet[0] = 0;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = 0;
        packet[4] = 1;
        packet[5] = 0;
        packet[6] = 0;
        packet[7] = 0;
        KAWAI_WRITE_S16(packet, 8, -((actor->pos.vy - actor->unk42 + actor->offsetY) >> 2));
        WmApplyModelWater(model, packet);
        packet[0] = 1;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = 0;
        packet[4] = 0;
        packet[5] = 0;
        packet[6] = 0;
        packet[7] = 0;
        packet[8] = 0;
        packet[9] = 0;
        WmApplyModelWater(model, packet);
    }
    if (id == 17 || id == 18 || id == 26 || id == 27 || id == 28 || IS_LATER_SUNKEN(id)) {
        light = 255 - ((m.t[2] - 4000) >> 3);
        if (light < 0) {
            light = 0;
        } else if (light > 255) {
            light = 255;
        }
        packet[0] = 32;
        packet[1] = 32;
        packet[2] = 48;
        packet[3] = light;
        packet[4] = light;
        packet[5] = light;
        packet[6] = 0;
        packet[7] = 0;
        packet[8] = 0;
        packet[9] = 0;
        packet[10] = 0;
        packet[11] = 0;
        packet[12] = 0;
        packet[13] = 0;
        packet[14] = 0;
        packet[15] = 0xF0;
        packet[16] = 0;
        packet[17] = 0;
        packet[18] = 0;
        packet[19] = 0;
        packet[20] = 0;
        packet[21] = 0;
        packet[22] = 0;
        packet[23] = 0;
        packet[24] = 0;
        packet[25] = 0;
        packet[26] = 0;
        packet[27] = 0;
        packet[28] = 0;
        packet[29] = 0;
        WmCalculateModelLighting(model, packet);
        WmSetGteColourSettings();
    }
    WmUpdateModelPacket2(model);
}
