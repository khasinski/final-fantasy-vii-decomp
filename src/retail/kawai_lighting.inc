#include "kawai_model.h"
#include <gte.h>

// The scaling of a model is the code of the field engine.
#define FieldModelScaleModel KawaiScaleModel
#define FieldModelScalePartVrtxs KawaiScaleVertices
#define FieldModelScaleAnimTranslat KawaiScaleAnimationTranslations
#include "../PREVIEWS/overlays/field/field_model_scale.c"

// Seventh byte of the parameters of KawaiLightModel. KawaiLightPart finds it in the scratchpad.
#define KAWAI_PART_FLAGS (*(s32*)getScratchAddr(128))
#define KAWAI_LIGHT_ALL 1 // also the packets that are in no ordering table

// Adds a colour to the own colours of the model. params: red, green, blue as s16, then the flags.
s32 KawaiLightModel(FieldModel* model, u8* params) {
    FieldModelPart* parts;
    u32 i, count;
    s16 r, g, b;

    count = model->partCount;
    parts = (FieldModelPart*)(model->modelData + model->partsOffset);
    r = KAWAI_READ_S16(params, 0);
    g = KAWAI_READ_S16(params, 2);
    b = KAWAI_READ_S16(params, 4);
    KAWAI_PART_FLAGS = params[6];
    for (i = 0; i < count; i++) {
        KawaiLightPart(&parts[i], r, g, b);
    }
    return 1;
}

// Colour of one vertex: MAC = the light, IR = the colour of the model, the sum goes into the colour FIFO.
#define LIGHT_COLOR(color)                                                                                             \
    gte_LoadMAC(rLight, gLight, bLight);                                                                               \
    gte_ldcv(color);                                                                                                   \
    gte_gpl0()

// Light a packet with one, three or four colours. Its code shares a word with the first colour.
#define LIGHT_FLAT(packet, polygon)                                                                                    \
    code = getcode(packet);                                                                                            \
    LIGHT_COLOR(&(polygon)->color);                                                                                    \
    gte_strgb(&(packet)->r0);                                                                                          \
    setcode(packet, code)
#define LIGHT_THREE_COLORS(packet, polygon)                                                                            \
    LIGHT_COLOR(&(polygon)->colors[0]);                                                                                \
    LIGHT_COLOR(&(polygon)->colors[1]);                                                                                \
    LIGHT_COLOR(&(polygon)->colors[2]);                                                                                \
    gte_stRGB0(&(packet)->r0);                                                                                         \
    gte_stRGB1(&(packet)->r1);                                                                                         \
    gte_strgb(&(packet)->r2)
#define LIGHT_TRIANGLE(packet, polygon)                                                                                \
    code = getcode(packet);                                                                                            \
    LIGHT_THREE_COLORS(packet, polygon);                                                                               \
    setcode(packet, code)
#define LIGHT_QUAD(packet, polygon)                                                                                    \
    code = getcode(packet);                                                                                            \
    LIGHT_THREE_COLORS(packet, polygon);                                                                               \
    LIGHT_COLOR(&(polygon)->colors[3]);                                                                                \
    gte_strgb(&(packet)->r3);                                                                                          \
    setcode(packet, code)

// All packets of one kind. Without KAWAI_LIGHT_ALL only those that are linked into an ordering table.
#define LIGHT_PACKETS(count, Packet, Polygon, LIGHT)                                                                   \
    n = count;                                                                                                         \
    for (i = 0; i < n; i++, packets += sizeof(Packet), polygons += sizeof(Polygon)) {                                  \
        LIGHT((Packet*)packets, (Polygon*)polygons);                                                                   \
    }
#define LIGHT_LINKED_PACKETS(count, Packet, Polygon, LIGHT)                                                            \
    n = count;                                                                                                         \
    for (i = 0; i < n; i++, packets += sizeof(Packet), polygons += sizeof(Polygon)) {                                  \
        if (((Packet*)packets)->tag << 8) {                                                                            \
            LIGHT((Packet*)packets, (Polygon*)polygons);                                                               \
        }                                                                                                              \
    }

// The part has a byte with the number of polygons for each kind. They are read four at a time.
#define LIGHT_ALL_KINDS(PACKETS)                                                                                       \
    counts = *(u32*)&part->polyGT4Count;                                                                               \
    PACKETS(counts & 0xFF, POLY_GT4, FieldModelPolyGT4, LIGHT_QUAD);                                                   \
    PACKETS((counts & 0xFF00) >> 8, POLY_GT3, FieldModelPolyGT3, LIGHT_TRIANGLE);                                      \
    PACKETS((counts >> 16) & 0xFF, POLY_FT4, FieldModelPolyFT4, LIGHT_FLAT);                                           \
    PACKETS(counts >> 24, POLY_FT3, FieldModelPolyFT3, LIGHT_FLAT);                                                    \
    counts = *(u32*)&part->polyF3Count;                                                                                \
    PACKETS(counts & 0xFF, POLY_F3, FieldModelPolyF3, LIGHT_FLAT);                                                     \
    PACKETS((counts & 0xFF00) >> 8, POLY_F4, FieldModelPolyF4, LIGHT_FLAT);                                            \
    PACKETS((counts >> 16) & 0xFF, POLY_G3, FieldModelPolyG3, LIGHT_TRIANGLE);                                         \
    PACKETS(counts >> 24, POLY_G4, FieldModelPolyG4, LIGHT_QUAD)

void KawaiLightPart(FieldModelPart* part, s16 r, s16 g, s16 b) {
    u8* packets;
    u8* polygons;
    u32 counts;
    u32 n;
    u32 i;
    u8 code;
    s32 rLight;
    s32 gLight;
    s32 bLight;

    packets = part->packets;
    polygons = part->data + part->polygonsOffset;
    if (g_KawaiBufferIndex[0]) {
        packets += part->packetBufferSize;
    }
    gte_lddp(16);
    rLight = r << 4;
    gLight = g << 4;
    bLight = b << 4;
    if (KAWAI_PART_FLAGS & KAWAI_LIGHT_ALL) {
        LIGHT_ALL_KINDS(LIGHT_PACKETS);
    } else {
        LIGHT_ALL_KINDS(LIGHT_LINKED_PACKETS);
    }
}
