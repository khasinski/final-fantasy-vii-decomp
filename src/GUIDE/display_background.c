//! PSYQ=4.0
#include "background.h"

#define NO_CELL 0xFFFF
#define TEXPAGE_MASK 0x1F

// Two halves that are also moved as one word of a packet
typedef union {
    u32 word;
    struct {
        u16 x, y;
    } at;
} PacketPoint;

typedef union {
    u32 word;
    struct {
        u16 w, h;
    } of;
} PacketSize;

typedef struct {
    u32 tag, mode, color;
    PacketPoint at;
    u8 u, v;
    u16 clut;
    PacketSize size;
} CellBox;

// The column of a cell that starts at an odd texel. Boxes can only start at even ones.
typedef struct {
    u32 tag, color;
    PacketPoint at0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1; // as in POLY_FT4
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} CellColumn;

// Only the first cell of a row can be cut on the left.
#define NEXT_CELL() \
    cell++; \
    if (cell % columns == 0) { \
        cell -= columns; \
    } \
    u = 0; \
    odd = 0; \
    left += size.of.w; \
    at.at.x += size.of.w; \
    size.of.w = scrollX + width - left; \
    if (size.of.w > cellWidth) { \
        size.of.w = cellWidth; \
    } \
    index = bg->map->index[cell]

// Draws the visible cells of a background. The map repeats in both directions.
void GsSortBg(GsBG* bg, GsOT* table, u16 depth) {
    u32 attribute = bg->attribute;
    GsMAP* map;
    u16 mode;
    u32 boxColor, columnColor;
    u32 blend, kind, boxKind, columnKind, boxMode;
    s32 mapWidth, mapHeight;
    s32 width, height;
    u16 cellWidth, cellHeight, columns;
    s32 x, y;
    s32 scrollX, scrollY;
    s32 left, top;
    s32 u, v;
    s32 cell, odd;
    u16 index;
    PacketPoint at;
    PacketSize size;
    GsCELL* source;
    u8* packet;
    GsOT_TAG* tag;

    if ((s32)attribute < 0) {
        return;
    }
    map = bg->map;
    cellWidth = map->cellw;
    if (cellWidth == 0) {
        cellWidth = 256;
    }
    cellHeight = map->cellh;
    if (cellHeight == 0) {
        cellHeight = 256;
    }
    columns = map->ncellw;
    mapWidth = cellWidth * columns;
    mapHeight = cellHeight * map->ncellh;
    mode = (attribute >> 17 & 0x180) | (attribute >> 23 & 0x60);
    blend = attribute >> 5 & 0x2000000;
    kind = attribute << 18 & 0x1000000;
    boxKind = kind | 0x64000000;
    boxColor = blend | boxKind | bg->r | bg->g << 8 | bg->b << 16;
    columnKind = kind | 0x2C000000;
    columnColor = blend | columnKind | bg->r | bg->g << 8 | bg->b << 16;
    x = bg->x - bg->mx + g_DrawOffsetX;
    y = bg->y - bg->my + g_DrawOffsetY;
    packet = g_PacketCursor;
    width = bg->w;
    height = bg->h;
    scrollX = bg->scrollx % mapWidth;
    if (scrollX < 0) {
        scrollX += mapWidth;
    }
    scrollY = bg->scrolly % mapHeight;
    if (scrollY < 0) {
        scrollY += mapHeight;
    }
    top = scrollY;
    v = top % cellHeight;
    at.at.y = y;
    size.of.h = cellHeight - v;
    if (size.of.h > height) {
        size.of.h = height;
    }
    do {
        left = scrollX;
        u = left % cellWidth;
        at.at.x = x;
        boxMode = mode | 0xE1000200;
        size.of.w = cellWidth - u;
        if (size.of.w > width) {
            size.of.w = width;
        }
        cell = left % mapWidth / cellWidth + top % mapHeight / cellHeight * columns;
        index = bg->map->index[cell];
        if (index != NO_CELL) {
            source = &bg->map->base[index];
            odd = left & 1;
            if (odd) {
                CellColumn* column = (CellColumn*)packet;
                u8* next = (u8*)(column + 1);
                column->tag = (u32)next;
                ((GsOT_TAG*)column)->num = 9;
                column->color = columnColor;
                column->at0 = at;
                column->u0 = source->u + u;
                column->v0 = source->v + v;
                column->clut = source->clut;
                column->x1 = at.at.x + 1;
                column->y1 = at.at.y;
                column->u1 = source->u + u;
                column->v1 = source->v + v;
                column->tpage = mode | (source->tpage & TEXPAGE_MASK);
                column->x2 = at.at.x;
                column->y2 = at.at.y + size.of.h;
                column->u2 = source->u + u;
                column->v2 = source->v + v + size.of.h;
                column->x3 = at.at.x + 1;
                column->y3 = at.at.y + size.of.h;
                column->u3 = source->u + u;
                column->v3 = source->v + v + size.of.h;
                packet = next;
            }
            if (size.of.w & 0xFFFE) {
                CellBox* box = (CellBox*)packet;
                u8* next = (u8*)(box + 1);
                box->tag = (u32)next;
                ((GsOT_TAG*)box)->num = 5;
                box->mode = (source->tpage & TEXPAGE_MASK) | boxMode;
                box->color = boxColor;
                box->at.at.x = at.at.x + odd;
                box->at.at.y = at.at.y;
                box->u = (source->u + u + 1) & ~1;
                box->v = source->v + v;
                box->clut = source->clut;
                box->size.word = size.word & ~1;
                packet = next;
            }
        }
        NEXT_CELL();
        while (left < scrollX + width) {
            if (index != NO_CELL) {
                CellBox* box = (CellBox*)packet;
                u8* next = (u8*)(box + 1);
                source = &bg->map->base[index];
                box->tag = (u32)next;
                ((GsOT_TAG*)box)->num = 5;
                box->mode = (source->tpage & TEXPAGE_MASK) | boxMode;
                box->color = boxColor;
                box->at = at;
                box->u = source->u;
                box->v = source->v + v;
                box->clut = source->clut;
                box->size = size;
                packet = next;
            }
            NEXT_CELL();
        }
        top += size.of.h;
        at.at.y += size.of.h;
        size.of.h = scrollY + height - top;
        if (size.of.h > cellHeight) {
            size.of.h = cellHeight;
        }
        v = 0;
    } while (top < scrollY + height);

    v = depth + table->offset;
    if (v < 0) {
        printf("ps_sort_sprite,bg: z resolution overflow\n");
    }
    if (packet != g_PacketCursor) {
        // The packets are already linked with each other. The last one is taken for a box.
        tag = table->org + v;
        packet -= sizeof(CellBox);
        *(u32*)packet = *(u32*)tag;
        ((GsOT_TAG*)packet)->num = 5;
        packet += sizeof(CellBox);
        *(u32*)tag = (u32)g_PacketCursor;
        tag->num = 0;
    }
    g_PacketCursor = packet;
}
