//! PSYQ=4.0
#include "display.h"
#include "window.h"

typedef struct {
    u32 tag;
    u32 mode;
    u8 r, g, b, code;
    s16 x, y;
    u16 w, h;
} BoxPacket;

void* GuideLinkPacket(void* packet, GsOT* table, u16 depth, u8 words);

void GuideDrawBorder(GuideBorder* border, GsOT* table, u16 depth) {
    s32 attribute = border->attribute;
    BoxPacket* packet;

    if (attribute < 0) {
        return;
    }
    packet = (BoxPacket*)g_PacketCursor;
    packet->mode = 0xE1000200 | ((attribute >> 17) & 0x180) | ((attribute >> 23) & 0x60);
    packet->r = border->r;
    packet->g = border->g;
    packet->b = border->b;
    packet->code = ((attribute >> 29) & 2) | 0x60;
    packet->x = border->x + g_DrawOffset.x;
    packet->y = border->y + g_DrawOffset.y;
    packet->w = border->width;
    packet->h = border->height;
    g_PacketCursor = GuideLinkPacket(packet, table, depth, 4);
}

// Puts the packet in the table and returns the address behind it.
void* GuideLinkPacket(void* packet, GsOT* table, u16 depth, u8 words) {
    s32 index = depth - table->offset;
    GsOT_TAG* tag;

    if (index < 0) {
        printf("ps_sort_sprite,bg: z resolution overflow\n");
    }
    tag = table->org + index;
    *(u32*)packet = *(u32*)tag;
    ((GsOT_TAG*)packet)->num = words;
    *(u32*)tag = (u32)packet;
    tag->num = 0;
    return (u32*)packet + (words + 1);
}
