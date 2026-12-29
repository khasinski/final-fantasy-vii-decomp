//! PSYQ=4.0
#include "display.h"
#include "window.h"

typedef struct {
    u32 tag;
    u32 mode;
    u8 r, g, b, code;
    s16 x0, y0, x1, y1;
} LinePacket;

void* GuideLinkPacket(void* packet, GsOT* table, u16 depth, u8 words);

void GuideSortLine(GuideStroke* line, GsOT* table, u16 depth) {
    s32 attribute = line->attribute;
    LinePacket* packet;

    if (attribute < 0) {
        return;
    }
    packet = (LinePacket*)g_PacketCursor;
    packet->mode = 0xE1000200 | ((attribute >> 23) & 0x60);
    packet->r = line->r;
    packet->g = line->g;
    packet->b = line->b;
    packet->code = ((attribute >> 29) & 2) | 0x40;
    packet->x0 = line->x0 + g_DrawOffsetX;
    packet->y0 = line->y0 + g_DrawOffsetY;
    packet->x1 = line->x1 + g_DrawOffsetX;
    packet->y1 = line->y1 + g_DrawOffsetY;
    g_PacketCursor = GuideLinkPacket(packet, table, depth, 4);
}
