//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field.
#include "../kawai_packets.inc"
#include "world_private.h"

// Copies the images of a file to the video memory
void WorldLoadTexturesToVram(WorldTextures* file) {
    RECT rect;
    WorldTexture* textures;
    u32 count;
    u32 i;

    count = file->header.count;
    textures = file->header.textures;
    for (i = 0; i < count; i++) {
        rect.x = textures[i].x;
        rect.y = textures[i].y;
        rect.w = textures[i].width;
        rect.h = textures[i].height;
        LoadImage(&rect, (u_long*)&file->bytes[textures[i].offset]);
    }
}
