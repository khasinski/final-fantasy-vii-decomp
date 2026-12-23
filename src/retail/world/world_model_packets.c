//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field with names of the world map.
#define KawaiInitModel WmLoadModelPacketAndScale
#define KawaiCreatePartPackets WmCreatePacketForModelPart
#define KawaiScaleModel WmScaleModelAll
#include "../kawai_packets.inc"

typedef struct {
    u16 width;
    u16 height;
    u16 x;
    u16 y;
    s32 offset;
} WorldTexture;

typedef struct {
    s32 size;
    u8 count;
    WorldTexture textures[1];
} WorldTextures;

#define SET_TRANSPARENCY(number, type)                                                                                 \
    count = number;                                                                                                    \
    for (j = 0; j < count; j++, packet += sizeof(type)) {                                                              \
        setSemiTrans(packet, on);                                                                                      \
        setShadeTex(packet, on);                                                                                       \
    }

// Copies the images of a file to the video memory
void WmLoadTexturesToVram(WorldTextures* file) {
    RECT rect;
    WorldTexture* textures;
    u32 count;
    u32 i;

    count = file->count;
    textures = file->textures;
    for (i = 0; i < count; i++) {
        rect.x = textures[i].x;
        rect.y = textures[i].y;
        rect.w = textures[i].width;
        rect.h = textures[i].height;
        LoadImage(&rect, (u_long*)((u8*)file + textures[i].offset));
    }
}

void WmUpdatePartTransparency(FieldModelPart* part, s32 on) {
    u8* packet;
    u32 count;
    u32 i;
    u32 j;

    for (i = 0; i < 2; i++) {
        packet = part->packets;
        if (i) {
            packet += part->packetBufferSize;
        }
        SET_TRANSPARENCY(part->polyGT4Count, POLY_GT4);
        SET_TRANSPARENCY(part->polyGT3Count, POLY_GT3);
        SET_TRANSPARENCY(part->polyFT4Count, POLY_FT4);
        SET_TRANSPARENCY(part->polyFT3Count, POLY_FT3);
        SET_TRANSPARENCY(part->polyF3Count, POLY_F3);
        SET_TRANSPARENCY(part->polyF4Count, POLY_F4);
        SET_TRANSPARENCY(part->polyG3Count, POLY_G3);
        SET_TRANSPARENCY(part->polyG4Count, POLY_G4);
    }
}
