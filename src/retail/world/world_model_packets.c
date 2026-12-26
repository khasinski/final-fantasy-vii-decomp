//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field with names of the world map.
#define KawaiInitModel WmLoadModelPacketAndScale
#define KawaiCreatePartPackets WmCreatePacketForModelPart
#define KawaiScaleModel WmScaleModelAll
#include "../kawai_packets.inc"
#include "world_private.h"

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
