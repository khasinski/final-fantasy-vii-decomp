//! PSYQ=3.5
#include "antlion.h"

void MagicInitPitMesh(void) {
    s32 ring;
    s32 seg;
    s32 i;
    s32 r0;
    s32 r1;
    s32 radius;
    AntlionPitQuad* quad;

    for (ring = 0; ring < 16; ring++) {
        r0 = ring * 4;
        r1 = r0 + 4;
        if (r1 >= 64) {
            r1 = 63;
        }
        for (seg = 0; seg < 16; seg++) {
            quad = &g_MagicPitMesh->quads[ring][seg];
            quad->v[0] = &g_MagicPitMesh->verts[ring][seg];
            quad->v[1] = &g_MagicPitMesh->verts[ring][(seg + 1) % 16];
            quad->v[2] = &g_MagicPitMesh->verts[ring + 1][seg];
            quad->v[3] = &g_MagicPitMesh->verts[ring + 1][(seg + 1) % 16];

            for (i = 0; i < 2; i++) {
                setlen(&quad->bgPrims[i], 12);
                quad->bgPrims[i].tpage = 0x12E;
            }
            for (i = 0; i < 4; i++) {
                setlen(&quad->drawPrims[i], 12);
                quad->drawPrims[i].u0 = ((r0 * rsin(seg * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].v0 = ((r0 * rcos(seg * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].u1 = ((r0 * rsin((seg + 1) * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].v1 = ((r0 * rcos((seg + 1) * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].u2 = ((r1 * rsin(seg * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].v2 = ((r1 * rcos(seg * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].u3 = ((r1 * rsin((seg + 1) * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].v3 = ((r1 * rcos((seg + 1) * 0x100)) >> 11) + 0x80;
                quad->drawPrims[i].tpage = 0xAC;
                quad->drawPrims[i].clut = 0x3FF0;
            }
        }
    }

    for (ring = 0; ring < 17; ring++) {
        radius = (ring < 16) ? (ring * 0x100) : 0xFC0;
        for (seg = 0; seg < 16; seg++) {
            g_MagicPitMesh->verts[ring][seg].vy = 0;
            g_MagicPitMesh->verts[ring][seg].vx = (radius * rsin(seg * 0x100)) >> 12;
            g_MagicPitMesh->verts[ring][seg].vz = (-radius * rcos(seg * 0x100)) >> 12;
        }
        *(u32*)&g_MagicPitMesh->colors[ring] = 0x3C808080;
    }

    g_MagicPitScale = 0;
}

void MagicDeformPitMesh(s32 depth, s32 c0, s32 c1) {
    s32 ring;
    s32 seg;
    s32 ease;
    s32 y;
    s32 ratio;
    s32 c;

    ratio = (depth << 12) / 1000;
    for (ring = 0; ring < 16; ring++) {
        ease = MagicEaseZero((ring << 12) / 15, -1023);
        y = (depth * (0x1000 - ease)) >> 12;
        for (seg = 0; seg < 16; seg++) {
            g_MagicPitMesh->verts[ring][seg].vy = y;
        }
        c = c0 + (((c1 - c0) * ((ratio * ease) >> 12)) >> 12);
        *(u32*)&g_MagicPitMesh->colors[ring] = c | (c << 8) | (c << 16) | 0x3C000000;
    }
}
