//! PSYQ=4.0
#include "display.h"
#include "anim.h"

enum { SPRITE_FLIP_X = 0x800000, SPRITE_FLIP_Y = 0x400000 };

#define ONE 4096
#define TEXPAGE_MASK 0x1F

// Both kinds of packet as words. The first word links it into the ordering table.
typedef union {
    struct {
        u32 tag, mode, color, xy, uv, size;
    } box;
    struct {
        u32 tag, color;
        u32 xy0, uv0;
        u32 xy1, uv1;
        u32 xy2, uv2;
        u32 xy3, uv3;
    } quad;
} SpritePacket;

#define UV(sprite, u, v) ((u) | (v) << 8 | (sprite)->clutY << 22 | ((sprite)->clutX << 12 & 0x3F0000))

// Draws a sprite as it is, or as a polygon if it is flipped, scaled or rotated around its center.
void GsSortSprite(GuideSprite* sprite, GsOT* table, u16 depth) {
    u32 attribute = sprite->attribute;
    SpritePacket* packet;
    s32 plain, unchanged;
    MATRIX matrix;
    SVECTOR angles;
    VECTOR vector;
    SVECTOR corners[4];
    long xy0, xy1, xy2, xy3;
    long p, flag;
    s32 left, top;
    u8 u0, v0, u1, v1;

    // The sign bit hides the sprite.
    if ((s32)attribute < 0 || sprite->width == 0 || sprite->height == 0) {
        return;
    }
    packet = (SpritePacket*)g_PacketCursor;
    unchanged = 0;
    plain = attribute >> 27 & 1; // the caller wants no transformation
    if (sprite->scaleX == ONE && sprite->scaleY == ONE && sprite->rotate == 0) {
        if (!(attribute & (SPRITE_FLIP_X | SPRITE_FLIP_Y))) {
            unchanged = 1;
        }
    }
    if (plain | unchanged) {
        s32 x = sprite->x + g_DrawOffsetX;
        s32 y = sprite->y + g_DrawOffsetY;
        u32 blend, kind;

        packet->box.mode =
            0xE1000200 | (sprite->tpage & TEXPAGE_MASK) | (attribute >> 17 & 0x180) | (attribute >> 23 & 0x60);
        blend = attribute >> 5 & 0x2000000;
        kind = (attribute << 18 & 0x1000000) | 0x64000000;
        packet->box.color = blend | kind | sprite->b << 16 | sprite->g << 8 | sprite->r;
        packet->box.xy = ((x - sprite->centerX) & 0xFFFF) | (u32)(y - sprite->centerY) << 16;
        packet->box.uv = UV(sprite, sprite->u, sprite->v);
        packet->box.size = sprite->width | (u32)sprite->height << 16;
        packet = GuideLinkPacket(packet, table, depth, 5);
    } else {
        u32 blend, kind;

        if (sprite->rotate == 0) {
            matrix = g_IdentityMatrix;
        } else {
            angles.vx = 0;
            angles.vy = 0;
            angles.vz = sprite->rotate / 360;
            RotMatrix(&angles, &matrix);
        }
        if (sprite->scaleX != ONE || sprite->scaleY != ONE) {
            vector.vx = sprite->scaleX;
            vector.vy = sprite->scaleY;
            vector.vz = 0;
            ScaleMatrix(&matrix, &vector);
        }
        vector.vx = sprite->x;
        vector.vy = sprite->y;
        vector.vz = ReadGeomScreen();
        TransMatrix(&matrix, &vector);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        left = -sprite->centerX;
        top = -sprite->centerY;
        corners[0].vx = left;
        corners[0].vy = top;
        corners[0].vz = 0;
        corners[1].vx = sprite->width + left;
        corners[1].vy = top;
        corners[1].vz = 0;
        corners[2].vx = left;
        corners[2].vy = sprite->height + top;
        corners[2].vz = 0;
        corners[3].vx = sprite->width + left;
        corners[3].vy = sprite->height + top;
        corners[3].vz = 0;
        RotTransPers4(&corners[0], &corners[1], &corners[2], &corners[3], &xy0, &xy1, &xy2, &xy3, &p, &flag);
        if (attribute & SPRITE_FLIP_X) {
            u0 = sprite->u + sprite->width - 1;
            u1 = sprite->u;
        } else {
            u0 = sprite->u;
            u1 = sprite->u + sprite->width - 1;
        }
        if (attribute & SPRITE_FLIP_Y) {
            v0 = sprite->v + sprite->height - 1;
            v1 = sprite->v;
        } else {
            v0 = sprite->v;
            v1 = sprite->v + sprite->height - 1;
        }
        blend = attribute >> 5 & 0x2000000;
        kind = (attribute << 18 & 0x1000000) | 0x2C000000;
        packet->quad.color = blend | kind | sprite->b << 16 | sprite->g << 8 | sprite->r;
        packet->quad.xy0 = xy0;
        packet->quad.uv0 = UV(sprite, u0, v0);
        packet->quad.xy1 = xy1;
        packet->quad.uv1 = u1 | v0 << 8 | (sprite->tpage & TEXPAGE_MASK) << 16 | (attribute >> 1 & 0x1800000) |
                           (attribute >> 7 & 0x600000);
        packet->quad.xy2 = xy2;
        packet->quad.uv2 = u0 | v1 << 8;
        packet->quad.xy3 = xy3;
        packet->quad.uv3 = u1 | v1 << 8;
        packet = GuideLinkPacket(packet, table, depth, 9);
    }
    g_PacketCursor = (u8*)packet;
}
