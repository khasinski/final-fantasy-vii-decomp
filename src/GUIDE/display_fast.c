//! PSYQ=4.0
#include "display_sprite.h"

// Fast sprites use the top-left corner directly. Even a flipped or rotated sprite produces a box.
void GsSortFastSprite(GuideSprite* sprite, GsOT* table, u16 depth) {
    u32 attribute = sprite->attribute;
    SpriteBox* packet;
    u32* tag;
    u32 blend, kind;
    s32 x, y;
    u32 r, g, b;

    if ((s32)attribute < 0 || sprite->width == 0 || sprite->height == 0) {
        return;
    }
    packet = (SpriteBox*)g_PacketCursor;
    x = (u16)sprite->x + (u16)g_DrawOffsetX;
    y = (u16)sprite->y + (u16)g_DrawOffsetY;
    packet->mode = SPRITE_MODE(sprite, attribute);
    b = sprite->b;
    g = sprite->g;
    r = sprite->r;
    packet->xy = (x & 0xFFFF) | (u32)y << 16;
    blend = attribute >> 5 & 0x2000000;
    kind = (attribute << 18 & 0x1000000) | 0x64000000;
    packet->color = blend | kind | b << 16 | g << 8 | r;
    packet->uv = SPRITE_UV(sprite, sprite->u, sprite->v);
    packet->size = sprite->width | (u32)sprite->height << 16;

    // Link directly into the ordering table without the depth check in GuideLinkPacket.
    tag = (u32*)table->org + depth - table->offset;
    packet->tag = *tag + 0x05000000;
    *tag = (u32)packet & 0xFFFFFF;
    g_PacketCursor = (u8*)(packet + 1);
}
