//! PSYQ=4.0
#include "display.h"

// The bits of a polygon code
enum { POLY_TEXTURED = 4, POLY_FOUR_CORNERS = 8, POLY_SHADED = 0x10 };

typedef union {
    u32 all;
    struct {
        u8 r, g, b, code;
    } color;
    struct {
        s16 x, y;
    } corner;
} PolyWord;

// The corners stay at the same place of the word pointers, which move on by every texture word and color between them.
#define COPY_CORNER(index)                                                   \
    packet[index].corner.x = source[index].corner.x + g_DrawOffsetX;        \
    packet[index].corner.y = source[index].corner.y + g_DrawOffsetY

#define COPY_WORD(index)                     \
    packet[index].all = source[index].all;   \
    source++;                                \
    packet++;                                \
    length++

// Copies any polygon packet of libgpu to the packets of the frame, moved by the drawing offset.
void GuideSortPrimitive(void* primitive, GsOT* table, u16 depth) {
    PolyWord* source = primitive;
    PolyWord* packet = (PolyWord*)g_PacketCursor;
    s32 code = source[1].color.code;
    s32 shaded = code & POLY_SHADED;
    s32 fourCorners = code & POLY_FOUR_CORNERS;
    s32 textured = code & POLY_TEXTURED;
    s32 length = 4;

    packet[1].all = source[1].all;
    COPY_CORNER(2);
    if (textured) {
        COPY_WORD(3);
    }
    if (shaded) {
        COPY_WORD(3);
    }
    COPY_CORNER(3);
    if (textured) {
        COPY_WORD(4);
    }
    if (shaded) {
        COPY_WORD(4);
    }
    COPY_CORNER(4);
    if (textured) {
        COPY_WORD(5);
    }
    if (fourCorners) {
        if (shaded) {
            COPY_WORD(5);
        }
        COPY_CORNER(5);
        length++;
        if (textured) {
            packet[6].all = source[6].all;
            length++;
        }
    }
    g_PacketCursor = GuideLinkPacket(g_PacketCursor, table, depth, length);
}
