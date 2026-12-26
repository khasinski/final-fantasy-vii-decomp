//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"
#include "field/field_gte.h"

// KawaiState.mode: compare every vertex with the level, not the average of the polygon.
#define LEVEL_PER_VERTEX 1

// The packet is in an ordering table. Those that are not drawn keep only their length in the top byte of the tag.
#define IS_PACKET_LINKED(packet) (*(u32*)(packet) << 8)

#define FACE_TEXTURE_SIZE 512

static void KawaiAddColorToPart(FieldModelPart* part, s16 r, s16 g, s16 b);
static u32 KawaiAddColorClamped(u32 color, s32 r, s32 g, s32 b);
static void KawaiColorBelowLevelToPart(FieldModelPart* part, s16 level, s16 r, s16 g, s16 b);
static u32 KawaiColorBelowLevelAdd(u32 color, s32 r, s32 g, s32 b);
static void KawaiLoadFaceTexToVram(s32 textureId, s32 slot);
static void KawaiAddColorWrapToPart(FieldModelPart* part, u8 r, u8 g, u8 b);
static u32 KawaiAddColorWrap(u32 color, s32 r, s32 g, s32 b);
static void KawaiLightingApplyToPart(FieldModelPart* part);
static void KawaiScaleColorToPart(FieldModelPart* part, u8 r, u8 g, u8 b);
static u32 KawaiScaleColor(u32 color, u32 r, u32 g, u32 b);

SVECTOR g_FieldNormals[240] = {
    {4012, -69, 818, 0},
    {4012, -700, 428, 0},
    {4012, 700, -428, 0},
    {4012, 69, -818, 0},
    {4011, 705, 435, 0},
    {4011, -705, -435, 0},
    {3853, -1181, -730, 0},
    {3853, 1181, 730, 0},
    {3727, 69, -1696, 0},
    {3727, -1486, 821, 0},
    {3727, -69, 1696, 0},
    {3727, 1486, -821, 0},
    {3546, 1181, 1673, 0},
    {3546, -1181, -1673, 0},
    {3546, -2025, -308, 0},
    {3546, 2025, 308, 0},
    {3501, 705, 2005, 0},
    {3501, -705, -2005, 0},
    {3501, -2108, 265, 0},
    {3501, 2108, -265, 0},
    {3498, 1486, -1526, 0},
    {3498, 700, -2011, 0},
    {3498, -700, 2011, 0},
    {3498, -1486, 1526, 0},
    {3050, 2547, 991, 0},
    {3050, 2025, 1835, 0},
    {3050, -2547, -991, 0},
    {3050, -2025, -1835, 0},
    {2994, -2733, 583, 0},
    {2994, 700, 2705, 0},
    {2994, 2733, -583, 0},
    {2994, -700, -2705, 0},
    {2988, -705, 2710, 0},
    {2988, 705, -2710, 0},
    {2988, -2108, 1843, 0},
    {2988, 2108, -1843, 0},
    {2765, 69, 3020, 0},
    {2765, -69, -3020, 0},
    {2765, -2733, 1288, 0},
    {2765, 2733, -1288, 0},
    {2687, -2025, 2334, 0},
    {2687, -1181, 2855, 0},
    {2687, 1181, -2855, 0},
    {2687, 2025, -2334, 0},
    {2676, 2108, 2273, 0},
    {2676, 2976, 869, 0},
    {2676, -2976, -869, 0},
    {2676, -2108, -2273, 0},
    {2532, -3218, -52, 0},
    {2532, 3218, 52, 0},
    {2532, -1486, -2855, 0},
    {2532, 1486, 2855, 0},
    {2079, 2733, 2231, 0},
    {2079, 3218, 1446, 0},
    {2079, -3218, -1446, 0},
    {2079, -2733, -2231, 0},
    {2018, -3218, 1531, 0},
    {2018, 69, 3563, 0},
    {2018, -69, -3563, 0},
    {2018, 3218, -1531, 0},
    {1932, 1486, 3291, 0},
    {1932, -1486, -3291, 0},
    {1932, 3608, -142, 0},
    {1932, -3608, 142, 0},
    {1885, -1181, 3438, 0},
    {1885, 1181, -3438, 0},
    {1885, -2547, 2594, 0},
    {1885, 2547, -2594, 0},
    {1654, 705, -3680, 0},
    {1654, -2976, 2276, 0},
    {1654, 2976, -2276, 0},
    {1654, -705, 3680, 0},
    {1647, -700, -3683, 0},
    {1647, -3608, 1020, 0},
    {1647, 700, 3683, 0},
    {1647, 3608, -1020, 0},
    {1480, -2733, -2667, 0},
    {1480, 2733, 2667, 0},
    {1480, 3608, 1251, 0},
    {1480, -3608, -1251, 0},
    {1389, 2025, -3277, 0},
    {1389, -2025, 3277, 0},
    {1334, 2108, 3247, 0},
    {1334, -2108, -3247, 0},
    {1334, -3848, -433, 0},
    {1334, 3848, 433, 0},
    {832, 3218, -2392, 0},
    {832, -3218, 2392, 0},
    {832, 700, -3948, 0},
    {832, -700, 3948, 0},
    {829, 2108, -3412, 0},
    {829, -2108, 3412, 0},
    {824, 3848, -1135, 0},
    {824, -3848, 1135, 0},
    {824, 705, 3949, 0},
    {824, -705, -3949, 0},
    {802, -4008, -260, 0},
    {802, 4008, 260, 0},
    {802, 2025, 3468, 0},
    {802, -2025, -3468, 0},
    {732, -3608, -1794, 0},
    {732, -3218, -2425, 0},
    {732, 3608, 1794, 0},
    {732, 3218, 2425, 0},
    {496, -4008, 682, 0},
    {496, 4008, -682, 0},
    {496, 1181, 3890, 0},
    {496, -1181, -3890, 0},
    {461, 69, -4069, 0},
    {461, -69, 4069, 0},
    {461, 3608, -1882, 0},
    {461, -3608, 1882, 0},
    {370, 2733, -3028, 0},
    {370, 1486, -3798, 0},
    {370, -2733, 3028, 0},
    {370, -1486, 3798, 0},
    {0, -2976, -2814, 0},
    {0, -2547, -3207, 0},
    {0, 2547, 3207, 0},
    {0, 2976, 2814, 0},
    {0, 3848, 1403, 0},
    {0, 4008, 843, 0},
    {0, -4008, -843, 0},
    {0, -3848, -1403, 0},
    {-370, -1486, 3798, 0},
    {-370, 1486, -3798, 0},
    {-370, -2733, 3028, 0},
    {-370, 2733, -3028, 0},
    {-461, 3608, -1882, 0},
    {-461, -3608, 1882, 0},
    {-461, -69, 4069, 0},
    {-461, 69, -4069, 0},
    {-496, 1181, 3890, 0},
    {-496, 4008, -682, 0},
    {-496, -4008, 682, 0},
    {-496, -1181, -3890, 0},
    {-732, 3218, 2425, 0},
    {-732, 3608, 1794, 0},
    {-732, -3608, -1794, 0},
    {-732, -3218, -2425, 0},
    {-802, -2025, -3468, 0},
    {-802, 2025, 3468, 0},
    {-802, 4008, 260, 0},
    {-802, -4008, -260, 0},
    {-824, 705, 3949, 0},
    {-824, -705, -3949, 0},
    {-824, 3848, -1135, 0},
    {-824, -3848, 1135, 0},
    {-829, -2108, 3412, 0},
    {-829, 2108, -3412, 0},
    {-832, -700, 3948, 0},
    {-832, 700, -3948, 0},
    {-832, -3218, 2392, 0},
    {-832, 3218, -2392, 0},
    {-1334, 3848, 433, 0},
    {-1334, -3848, -433, 0},
    {-1334, 2108, 3247, 0},
    {-1334, -2108, -3247, 0},
    {-1389, -2025, 3277, 0},
    {-1389, 2025, -3277, 0},
    {-1479, 3608, 1251, 0},
    {-1480, -3608, -1251, 0},
    {-1480, 2733, 2667, 0},
    {-1480, -2733, -2667, 0},
    {-1647, -3608, 1020, 0},
    {-1647, 3608, -1020, 0},
    {-1647, 700, 3683, 0},
    {-1647, -700, -3683, 0},
    {-1654, -2976, 2276, 0},
    {-1654, 2976, -2276, 0},
    {-1654, -705, 3680, 0},
    {-1654, 705, -3680, 0},
    {-1885, -2547, 2594, 0},
    {-1885, 2547, -2594, 0},
    {-1885, -1181, 3438, 0},
    {-1885, 1181, -3438, 0},
    {-1932, 3608, -142, 0},
    {-1932, -3608, 142, 0},
    {-1932, 1486, 3291, 0},
    {-1932, -1486, -3291, 0},
    {-2018, -3218, 1531, 0},
    {-2018, 3218, -1531, 0},
    {-2018, 69, 3563, 0},
    {-2018, -69, -3563, 0},
    {-2079, 2733, 2231, 0},
    {-2079, -2733, -2231, 0},
    {-2079, -3218, -1446, 0},
    {-2079, 3218, 1446, 0},
    {-2532, 1486, 2855, 0},
    {-2532, -3218, -52, 0},
    {-2532, -1486, -2855, 0},
    {-2532, 3218, 52, 0},
    {-2676, 2108, 2273, 0},
    {-2676, -2108, -2273, 0},
    {-2676, -2976, -869, 0},
    {-2676, 2976, 869, 0},
    {-2687, -1181, 2855, 0},
    {-2687, 2025, -2334, 0},
    {-2687, -2025, 2334, 0},
    {-2687, 1181, -2855, 0},
    {-2765, 69, 3020, 0},
    {-2765, -2733, 1288, 0},
    {-2765, 2733, -1288, 0},
    {-2765, -69, -3020, 0},
    {-2988, -705, 2710, 0},
    {-2988, -2108, 1843, 0},
    {-2988, 2108, -1843, 0},
    {-2988, 705, -2710, 0},
    {-2994, -2733, 583, 0},
    {-2994, 2733, -583, 0},
    {-2994, -700, -2705, 0},
    {-2994, 700, 2705, 0},
    {-3050, -2025, -1835, 0},
    {-3050, 2025, 1835, 0},
    {-3050, 2547, 991, 0},
    {-3050, -2547, -991, 0},
    {-3498, 700, -2011, 0},
    {-3498, 1486, -1526, 0},
    {-3498, -700, 2011, 0},
    {-3498, -1486, 1526, 0},
    {-3501, 705, 2005, 0},
    {-3501, -705, -2005, 0},
    {-3501, -2108, 265, 0},
    {-3501, 2108, -265, 0},
    {-3546, 2025, 308, 0},
    {-3546, -2025, -308, 0},
    {-3546, 1181, 1673, 0},
    {-3546, -1181, -1673, 0},
    {-3727, -1486, 821, 0},
    {-3727, 1486, -821, 0},
    {-3727, 69, -1696, 0},
    {-3727, -69, 1696, 0},
    {-3853, 1181, 730, 0},
    {-3853, -1181, -730, 0},
    {-4011, 705, 435, 0},
    {-4011, -705, -435, 0},
    {-4012, -69, 818, 0},
    {-4012, -700, 428, 0},
    {-4012, 700, -428, 0},
    {-4012, 69, -818, 0},
};
FieldEyeTextures g_FieldEyeTextures[8][7] = {
    {
        {0, 1},
        {2, 1},
        {0, 3},
        {2, 3},
        {4, 5},
        {6, 7},
        {-1, -1},
    },
    {
        {8, 9},
        {10, 9},
        {8, 11},
        {10, 11},
        {12, 13},
        {14, 15},
        {-1, -1},
    },
    {
        {16, 17},
        {18, 17},
        {16, 19},
        {18, 19},
        {20, 21},
        {22, 23},
        {-1, -1},
    },
    {
        {32, 33},
        {32, 33},
        {32, 33},
        {32, 33},
        {32, 33},
        {32, 33},
        {-1, -1},
    },
    {
        {34, 35},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
    },
    {
        {36, 37},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
    },
    {
        {38, 39},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
    },
    {
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
        {-1, -1},
    },
};
s8 g_FieldMouthTextures[8][2] = {
    {63, 24},
    {63, 25},
    {63, 26},
    {63, 40},
    {63, 41},
    {63, 42},
    {63, 43},
    {63, 63},
};
// Not used
static MATRIX s_IdentityMatrix = {
    {
        {4096, 0, 0},
        {0, 4096, 0},
        {0, 0, 4096},
    },
    {0, 0, 0},
};

// Sets the packets to the source colours of the model plus the colour of g_KawaiState, clamped.
void KawaiAddColorToModel(FieldModel* model) {
    u32 i;

    if (model->visible) {
        for (i = 0; i < model->partCount; i++) {
            if (model->parts[i].visible) {
                KawaiAddColorToPart(&model->parts[i], g_KawaiState.r, g_KawaiState.g, g_KawaiState.b);
            }
        }
    }
}

static void KawaiAddColorToPart(FieldModelPart* part, s16 r, s16 g, s16 b) {
    u8* packets = part->packets[g_KawaiState.bufferIndex];
    u32 i;
    s32 gShifted = g << 8;
    s32 bShifted = b << 16;

    {
        POLY_GT4* poly = (POLY_GT4*)packets;
        u32 count = part->polyGT4Count;
        FieldModelPolyGT4* polygons = part->polyGT4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorClamped(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorClamped(polygons[i].colors[2], r, gShifted, bShifted);
                *(u32*)&poly[i].r3 = KawaiAddColorClamped(polygons[i].colors[3], r, gShifted, bShifted);
                setcode(&poly[i], code | 0x3C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT4* poly = (POLY_FT4*)packets;
        u32 count = part->polyFT4Count;
        FieldModelPolyFT4* polygons = part->polyFT4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].color, r, gShifted, bShifted);
                setcode(&poly[i], code | 0x2C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_GT3* poly = (POLY_GT3*)packets;
        u32 count = part->polyGT3Count;
        FieldModelPolyGT3* polygons = part->polyGT3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorClamped(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorClamped(polygons[i].colors[2], r, gShifted, bShifted);
                setcode(&poly[i], code | 0x34);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT3* poly = (POLY_FT3*)packets;
        u32 count = part->polyFT3Count;
        FieldModelPolyFT3* polygons = part->polyFT3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].color, r, gShifted, bShifted);
                setcode(&poly[i], code | 0x24);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F3* poly = (POLY_F3*)packets;
        u32 count = part->polyF3Count;
        FieldModelPolyF3* polygons = part->polyF3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].color, r, gShifted, bShifted);
                setcode(&poly[i], code | 0x20);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G3* poly = (POLY_G3*)packets;
        u32 count = part->polyG3Count;
        FieldModelPolyG3* polygons = part->polyG3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorClamped(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorClamped(polygons[i].colors[2], r, gShifted, bShifted);
                setcode(&poly[i], code | 0x30);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F4* poly = (POLY_F4*)packets;
        u32 count = part->polyF4Count;
        FieldModelPolyF4* polygons = part->polyF4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].color, r, gShifted, bShifted);
                setcode(&poly[i], code | 0x28);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G4* poly = (POLY_G4*)packets;
        u32 count = part->polyG4Count;
        FieldModelPolyG4* polygons = part->polyG4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u8 code = poly[i].code & 0x83;

                *(u32*)&poly[i].r0 = KawaiAddColorClamped(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorClamped(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorClamped(polygons[i].colors[2], r, gShifted, bShifted);
                *(u32*)&poly[i].r3 = KawaiAddColorClamped(polygons[i].colors[3], r, gShifted, bShifted);
                setcode(&poly[i], code | 0x38);
            }
        }
    }
}

// Adds an offset to each channel of a packed colour. The offsets of g and b are shifted to their place.
static u32 KawaiAddColorClamped(u32 color, s32 r, s32 g, s32 b) {
    s32 value;

    value = (color & 0xFF) + r;
    if (value > 0xFF) {
        color |= 0xFF;
    } else if (value < 0) {
        color &= ~0xFF;
    } else {
        color = (color & ~0xFF) | (value & 0xFF);
    }
    value = (color & 0xFF00) + g;
    if (value > 0xFFFF) {
        color |= 0xFF00;
    } else if (value < 0) {
        color &= ~0xFF00;
    } else {
        color = (color & ~0xFF00) | (value & 0xFF00);
    }
    value = (color & 0xFF0000) + b;
    if (value > 0xFFFFFF) {
        color |= 0xFF0000;
    } else if (value < 0) {
        color &= ~0xFF0000;
    } else {
        color = (color & ~0xFF0000) | (value & 0xFF0000);
    }
    return color;
}

// Compares the z of the vertices, after the matrix of the part, with the level of g_KawaiState. Despite the name the
// colour is added below the level only in the gouraud polygons with a texture, and only with LEVEL_PER_VERTEX. The ones
// without a texture get it above the level. The other textured polygons above the level lose the address of the next
// packet, as if they were not in the ordering table.
void KawaiColorBelowLevelToModel(FieldModel* model) {
    u32 i;

    if (model->visible) {
        for (i = 0; i < model->partCount; i++) {
            if (model->parts[i].visible) {
                gte_SetRotMatrix(&model->partMatrices[model->parts[i].boneIndex]);
                gte_SetTransMatrix(&model->partMatrices[model->parts[i].boneIndex]);
                KawaiColorBelowLevelToPart(&model->parts[i], g_KawaiState.level, g_KawaiState.r, g_KawaiState.g,
                                           g_KawaiState.b);
            }
        }
    }
}

static void KawaiColorBelowLevelToPart(FieldModelPart* part, s16 level, s16 r, s16 g, s16 b) {
    s32* levels = (s32*)getScratchAddr(4);
    VECTOR* pos = (VECTOR*)getScratchAddr(0);
    u8* packets = part->packets[g_KawaiState.bufferIndex];
    s32 gShifted = g << 8;
    s32 bShifted = b << 16;
    s32 mode = g_KawaiState.mode;

    {
        u32 count = part->vertexCount;
        SVECTOR* vertices = part->vertices;
        u32 i;

        for (i = 0; i < count; i++) {
            gte_ldv0(&vertices[i]);
            gte_rt();
            gte_stlvnl(pos);
            levels[i] = pos->vz;
        }
    }

    {
        FieldModelPolyGT4* polygons;
        POLY_GT4* poly;
        u32 count;
        u32 i;

        poly = (POLY_GT4*)packets;
        count = part->polyGT4Count;
        polygons = part->polyGT4;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color;

                if (mode == LEVEL_PER_VERTEX) {
                    color = polygons[i].colors[0];
                    if (levels[vertices & 0xFF] < level) {
                        *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r0 = color;
                    }
                    color = polygons[i].colors[1];
                    if (levels[(vertices & 0xFF00) >> 8] < level) {
                        *(u32*)&poly[i].r1 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r1 = color;
                    }
                    color = polygons[i].colors[2];
                    if (levels[(vertices & 0xFF0000) >> 16] < level) {
                        *(u32*)&poly[i].r2 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r2 = color;
                    }
                    color = polygons[i].colors[3];
                    if (levels[(vertices & 0xFF000000) >> 24] < level) {
                        *(u32*)&poly[i].r3 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r3 = color;
                    }
                } else if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                            levels[(vertices & 0xFF0000) >> 16] + levels[(vertices & 0xFF000000) >> 24]) /
                               4 >
                           level) {
                    poly[i].tag &= 0xFF000000;
                } else {
                    *(u32*)&poly[i].r0 = polygons[i].colors[0];
                    *(u32*)&poly[i].r1 = polygons[i].colors[1];
                    *(u32*)&poly[i].r2 = polygons[i].colors[2];
                    *(u32*)&poly[i].r3 = polygons[i].colors[3];
                }
                setcode(&poly[i], 0x3C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        FieldModelPolyFT4* polygons;
        POLY_FT4* poly;
        u32 count;
        u32 i;

        poly = (POLY_FT4*)packets;
        count = part->polyFT4Count;
        polygons = part->polyFT4;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color = polygons[i].color;

                if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                     levels[(vertices & 0xFF0000) >> 16] + levels[(vertices & 0xFF000000) >> 24]) /
                        4 >
                    level) {
                    poly[i].tag &= 0xFF000000;
                } else {
                    *(u32*)&poly[i].r0 = color;
                }
                setcode(&poly[i], 0x2C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        FieldModelPolyGT3* polygons;
        POLY_GT3* poly;
        u32 count;
        u32 i;

        poly = (POLY_GT3*)packets;
        count = part->polyGT3Count;
        polygons = part->polyGT3;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color;

                if (mode == LEVEL_PER_VERTEX) {
                    color = polygons[i].colors[0];
                    if (levels[vertices & 0xFF] < level) {
                        *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r0 = color;
                    }
                    color = polygons[i].colors[1];
                    if (levels[(vertices & 0xFF00) >> 8] < level) {
                        *(u32*)&poly[i].r1 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r1 = color;
                    }
                    color = polygons[i].colors[2];
                    if (levels[(vertices & 0xFF0000) >> 16] < level) {
                        *(u32*)&poly[i].r2 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r2 = color;
                    }
                } else if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                            levels[(vertices & 0xFF0000) >> 16]) /
                               3 >
                           level) {
                    poly[i].tag &= 0xFF000000;
                } else {
                    *(u32*)&poly[i].r0 = polygons[i].colors[0];
                    *(u32*)&poly[i].r1 = polygons[i].colors[1];
                    *(u32*)&poly[i].r2 = polygons[i].colors[2];
                }
                setcode(&poly[i], 0x34);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        FieldModelPolyFT3* polygons;
        POLY_FT3* poly;
        u32 count;
        u32 i;

        poly = (POLY_FT3*)packets;
        count = part->polyFT3Count;
        polygons = part->polyFT3;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color = polygons[i].color;

                if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                     levels[(vertices & 0xFF0000) >> 16]) /
                        3 >
                    level) {
                    poly[i].tag &= 0xFF000000;
                } else {
                    *(u32*)&poly[i].r0 = color;
                }
                setcode(&poly[i], 0x24);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        FieldModelPolyF3* polygons;
        POLY_F3* poly;
        u32 count;
        u32 i;

        poly = (POLY_F3*)packets;
        count = part->polyF3Count;
        polygons = part->polyF3;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color = polygons[i].color;

                if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                     levels[(vertices & 0xFF0000) >> 16]) /
                        3 >
                    level) {
                    *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                } else {
                    *(u32*)&poly[i].r0 = color;
                }
                setcode(&poly[i], 0x20);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        FieldModelPolyG3* polygons;
        POLY_G3* poly;
        u32 count;
        u32 i;

        poly = (POLY_G3*)packets;
        count = part->polyG3Count;
        polygons = part->polyG3;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color;

                if (mode == LEVEL_PER_VERTEX) {
                    color = polygons[i].colors[0];
                    if (level < levels[vertices & 0xFF]) {
                        *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r0 = color;
                    }
                    color = polygons[i].colors[1];
                    if (level < levels[(vertices & 0xFF00) >> 8]) {
                        *(u32*)&poly[i].r1 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r1 = color;
                    }
                    color = polygons[i].colors[2];
                    if (level < levels[(vertices & 0xFF0000) >> 16]) {
                        *(u32*)&poly[i].r2 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r2 = color;
                    }
                } else if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                            levels[(vertices & 0xFF0000) >> 16]) /
                               3 >
                           level) {
                    *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(polygons[i].colors[0], r, gShifted, bShifted);
                    *(u32*)&poly[i].r1 = KawaiColorBelowLevelAdd(polygons[i].colors[1], r, gShifted, bShifted);
                    *(u32*)&poly[i].r2 = KawaiColorBelowLevelAdd(polygons[i].colors[2], r, gShifted, bShifted);
                } else {
                    *(u32*)&poly[i].r0 = polygons[i].colors[0];
                    *(u32*)&poly[i].r1 = polygons[i].colors[1];
                    *(u32*)&poly[i].r2 = polygons[i].colors[2];
                }
                setcode(&poly[i], 0x30);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        FieldModelPolyF4* polygons;
        POLY_F4* poly;
        u32 count;
        u32 i;

        poly = (POLY_F4*)packets;
        count = part->polyF4Count;
        polygons = part->polyF4;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color = polygons[i].color;

                if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                     levels[(vertices & 0xFF0000) >> 16] + levels[(vertices & 0xFF000000) >> 24]) /
                        4 >
                    level) {
                    *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                } else {
                    *(u32*)&poly[i].r0 = color;
                }
                setcode(&poly[i], 0x28);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        FieldModelPolyG4* polygons;
        POLY_G4* poly;
        u32 count;
        u32 i;

        poly = (POLY_G4*)packets;
        count = part->polyG4Count;
        polygons = part->polyG4;
        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32 vertices = polygons[i].vertices.packed;
                u32 color;

                if (mode == LEVEL_PER_VERTEX) {
                    color = polygons[i].colors[0];
                    if (level < levels[vertices & 0xFF]) {
                        *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r0 = color;
                    }
                    color = polygons[i].colors[1];
                    if (level < levels[(vertices & 0xFF00) >> 8]) {
                        *(u32*)&poly[i].r1 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r1 = color;
                    }
                    color = polygons[i].colors[2];
                    if (level < levels[(vertices & 0xFF0000) >> 16]) {
                        *(u32*)&poly[i].r2 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r2 = color;
                    }
                    color = polygons[i].colors[3];
                    if (level < levels[(vertices & 0xFF000000) >> 24]) {
                        *(u32*)&poly[i].r3 = KawaiColorBelowLevelAdd(color, r, gShifted, bShifted);
                    } else {
                        *(u32*)&poly[i].r3 = color;
                    }
                } else if ((levels[vertices & 0xFF] + levels[(vertices & 0xFF00) >> 8] +
                            levels[(vertices & 0xFF0000) >> 16] + levels[(vertices & 0xFF000000) >> 24]) /
                               4 >
                           level) {
                    *(u32*)&poly[i].r0 = KawaiColorBelowLevelAdd(polygons[i].colors[0], r, gShifted, bShifted);
                    *(u32*)&poly[i].r1 = KawaiColorBelowLevelAdd(polygons[i].colors[1], r, gShifted, bShifted);
                    *(u32*)&poly[i].r2 = KawaiColorBelowLevelAdd(polygons[i].colors[2], r, gShifted, bShifted);
                    *(u32*)&poly[i].r3 = KawaiColorBelowLevelAdd(polygons[i].colors[3], r, gShifted, bShifted);
                } else {
                    *(u32*)&poly[i].r0 = polygons[i].colors[0];
                    *(u32*)&poly[i].r1 = polygons[i].colors[1];
                    *(u32*)&poly[i].r2 = polygons[i].colors[2];
                    *(u32*)&poly[i].r3 = polygons[i].colors[3];
                }
                setcode(&poly[i], 0x38);
            }
        }
    }
}

// The same as KawaiAddColorClamped.
static u32 KawaiColorBelowLevelAdd(u32 color, s32 r, s32 g, s32 b) {
    s32 value;

    value = (color & 0xFF) + r;
    if (value > 0xFF) {
        color |= 0xFF;
    } else if (value < 0) {
        color &= ~0xFF;
    } else {
        color = (color & ~0xFF) | (value & 0xFF);
    }
    value = (color & 0xFF00) + g;
    if (value > 0xFFFF) {
        color |= 0xFF00;
    } else if (value < 0) {
        color &= ~0xFF00;
    } else {
        color = (color & ~0xFF00) | (value & 0xFF00);
    }
    value = (color & 0xFF0000) + b;
    if (value > 0xFFFFFF) {
        color |= 0xFF0000;
    } else if (value < 0) {
        color &= ~0xFF0000;
    } else {
        color = (color & ~0xFF0000) | (value & 0xFF0000);
    }
    return color;
}

// Loads the pictures of the eyes and of the mouth. The lowest byte of faces picks the eyes, the third byte
// the mouth.
void KawaiLoadEyesMouthTexToVram(s32 modelId, u32 faces) {
    s32 textureId;

    textureId = g_FieldEyeTextures[modelId][faces & 0xFF].left;
    if (textureId != -1) {
        KawaiLoadFaceTexToVram(textureId, modelId < 3 ? modelId * 8 : modelId * 2 + 26);
    }
    textureId = g_FieldEyeTextures[modelId][faces & 0xFF].right;
    if (textureId != -1) {
        KawaiLoadFaceTexToVram(textureId, modelId < 3 ? modelId * 8 + 1 : modelId * 2 + 27);
    }
    textureId = g_FieldMouthTextures[modelId][(faces >> 16) & 0xFF];
    if (textureId != -1) {
        KawaiLoadFaceTexToVram(textureId, modelId < 3 ? modelId + 24 : modelId + 37);
    }
}

static void KawaiLoadFaceTexToVram(s32 textureId, s32 slot) {
    RECT* rect = (RECT*)getScratchAddr(0);

    rect->x = (slot % 8) * 8 + 768;
    rect->y = (slot / 8) * 32 + 256;
    rect->w = 8;
    rect->h = 32;
    LoadImage(rect, (u_long*)(g_FieldFaceTextureData + textureId * FACE_TEXTURE_SIZE));
}

// Like KawaiAddColorToModel, but the channels wrap around.
void KawaiAddColorWrapToModel(FieldModel* model) {
    u32 i;

    if (model->visible) {
        for (i = 0; i < model->partCount; i++) {
            if (model->parts[i].visible) {
                KawaiAddColorWrapToPart(&model->parts[i], g_KawaiState.r, g_KawaiState.g, g_KawaiState.b);
            }
        }
    }
}

static void KawaiAddColorWrapToPart(FieldModelPart* part, u8 r, u8 g, u8 b) {
    u8* packets = part->packets[g_KawaiState.bufferIndex];
    u32 i;
    s32 gShifted = g << 8;
    s32 bShifted = b << 16;

    {
        POLY_GT4* poly = (POLY_GT4*)packets;
        u32 count = part->polyGT4Count;
        FieldModelPolyGT4* polygons = part->polyGT4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorWrap(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorWrap(polygons[i].colors[2], r, gShifted, bShifted);
                *(u32*)&poly[i].r3 = KawaiAddColorWrap(polygons[i].colors[3], r, gShifted, bShifted);
                setcode(&poly[i], 0x3C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT4* poly = (POLY_FT4*)packets;
        u32 count = part->polyFT4Count;
        FieldModelPolyFT4* polygons = part->polyFT4;

        for (i = 0; i < count; i++) {
            *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].color, r, gShifted, bShifted);
            setcode(&poly[i], 0x2C);
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_GT3* poly = (POLY_GT3*)packets;
        u32 count = part->polyGT3Count;
        FieldModelPolyGT3* polygons = part->polyGT3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorWrap(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorWrap(polygons[i].colors[2], r, gShifted, bShifted);
                setcode(&poly[i], 0x34);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT3* poly = (POLY_FT3*)packets;
        u32 count = part->polyFT3Count;
        FieldModelPolyFT3* polygons = part->polyFT3;

        for (i = 0; i < count; i++) {
            *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].color, r, gShifted, bShifted);
            setcode(&poly[i], 0x24);
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F3* poly = (POLY_F3*)packets;
        u32 count = part->polyF3Count;
        FieldModelPolyF3* polygons = part->polyF3;

        for (i = 0; i < count; i++) {
            *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].color, r, gShifted, bShifted);
            setcode(&poly[i], 0x20);
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G3* poly = (POLY_G3*)packets;
        u32 count = part->polyG3Count;
        FieldModelPolyG3* polygons = part->polyG3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorWrap(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorWrap(polygons[i].colors[2], r, gShifted, bShifted);
                setcode(&poly[i], 0x30);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F4* poly = (POLY_F4*)packets;
        u32 count = part->polyF4Count;
        FieldModelPolyF4* polygons = part->polyF4;

        for (i = 0; i < count; i++) {
            *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].color, r, gShifted, bShifted);
            setcode(&poly[i], 0x28);
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G4* poly = (POLY_G4*)packets;
        u32 count = part->polyG4Count;
        FieldModelPolyG4* polygons = part->polyG4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiAddColorWrap(polygons[i].colors[0], r, gShifted, bShifted);
                *(u32*)&poly[i].r1 = KawaiAddColorWrap(polygons[i].colors[1], r, gShifted, bShifted);
                *(u32*)&poly[i].r2 = KawaiAddColorWrap(polygons[i].colors[2], r, gShifted, bShifted);
                *(u32*)&poly[i].r3 = KawaiAddColorWrap(polygons[i].colors[3], r, gShifted, bShifted);
                setcode(&poly[i], 0x38);
            }
        }
    }
}

static u32 KawaiAddColorWrap(u32 color, s32 r, s32 g, s32 b) {
    return ((color + r) & 0xFF) | ((color + g) & 0xFF00) | ((color + b) & 0xFF0000);
}

// Sets the packets to the source colours of the model, lit by the lights of g_KawaiState.
// Matrix 0 is taken for the camera, which it is only in a model with a parent.
void KawaiLightingApplyToModel(FieldModel* model) {
    MATRIX* partMatrix = (MATRIX*)getScratchAddr(0);
    MATRIX* lightMatrix = (MATRIX*)getScratchAddr(8);
    u32 i;

    if (model->visible) {
        gte_SetBackColor(g_KawaiState.backColor[0], g_KawaiState.backColor[1], g_KawaiState.backColor[2]);
        gte_SetColorMatrix(&g_KawaiState.lightColor);
        for (i = 0; i < model->partCount; i++) {
            if (model->parts[i].visible) {
                gte_CompMatrix(&model->partMatrices[0], &model->partMatrices[model->parts[i].boneIndex], partMatrix);
                gte_CompMatrix(&g_KawaiState.light, partMatrix, lightMatrix);
                gte_SetLightMatrix(lightMatrix);
                KawaiLightingApplyToPart(&model->parts[i]);
            }
        }
    }
}

static void KawaiLightingApplyToPart(FieldModelPart* part) {
    SVECTOR* normals = g_FieldNormals;
    u8* packets = part->packets[g_KawaiState.bufferIndex];
    u32 i;

    {
        POLY_GT4* poly = (POLY_GT4*)packets;
        u32 count = part->polyGT4Count;
        FieldModelPolyGT4* polygons = part->polyGT4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32* color;

                color = &polygons[i].colors[0];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_nccs();
                color = &polygons[i].colors[1];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r0);
                gte_nccs();
                color = &polygons[i].colors[2];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r1);
                gte_nccs();
                color = &polygons[i].colors[3];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r2);
                gte_nccs();
                setcode(&poly[i], 0x3C);
                gte_strgb(&poly[i].r3);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT4* poly = (POLY_FT4*)packets;
        u32 count = part->polyFT4Count;
        FieldModelPolyFT4* polygons = part->polyFT4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                gte_ldv0(&normals[((u8*)&polygons[i].color)[3]]);
                gte_ldrgb(&polygons[i].color);
                gte_nccs();
                gte_strgb(&poly[i].r0);
                setcode(&poly[i], 0x2C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_GT3* poly = (POLY_GT3*)packets;
        u32 count = part->polyGT3Count;
        FieldModelPolyGT3* polygons = part->polyGT3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32* color;

                color = &polygons[i].colors[0];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_nccs();
                color = &polygons[i].colors[1];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r0);
                gte_nccs();
                color = &polygons[i].colors[2];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r1);
                gte_nccs();
                setcode(&poly[i], 0x34);
                gte_strgb(&poly[i].r2);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT3* poly = (POLY_FT3*)packets;
        u32 count = part->polyFT3Count;
        FieldModelPolyFT3* polygons = part->polyFT3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                gte_ldv0(&normals[((u8*)&polygons[i].color)[3]]);
                gte_ldrgb(&polygons[i].color);
                gte_nccs();
                gte_strgb(&poly[i].r0);
                setcode(&poly[i], 0x24);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F3* poly = (POLY_F3*)packets;
        u32 count = part->polyF3Count;
        FieldModelPolyF3* polygons = part->polyF3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                gte_ldv0(&normals[((u8*)&polygons[i].color)[3]]);
                gte_ldrgb(&polygons[i].color);
                gte_nccs();
                gte_strgb(&poly[i].r0);
                setcode(&poly[i], 0x20);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G3* poly = (POLY_G3*)packets;
        u32 count = part->polyG3Count;
        FieldModelPolyG3* polygons = part->polyG3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32* color;

                color = &polygons[i].colors[0];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_nccs();
                color = &polygons[i].colors[1];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r0);
                gte_nccs();
                color = &polygons[i].colors[2];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r1);
                gte_nccs();
                setcode(&poly[i], 0x30);
                gte_strgb(&poly[i].r2);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F4* poly = (POLY_F4*)packets;
        u32 count = part->polyF4Count;
        FieldModelPolyF4* polygons = part->polyF4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                gte_ldv0(&normals[((u8*)&polygons[i].color)[3]]);
                gte_ldrgb(&polygons[i].color);
                gte_nccs();
                gte_strgb(&poly[i].r0);
                setcode(&poly[i], 0x28);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G4* poly = (POLY_G4*)packets;
        u32 count = part->polyG4Count;
        FieldModelPolyG4* polygons = part->polyG4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                u32* color;

                color = &polygons[i].colors[0];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_nccs();
                color = &polygons[i].colors[1];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r0);
                gte_nccs();
                color = &polygons[i].colors[2];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r1);
                gte_nccs();
                color = &polygons[i].colors[3];
                gte_ldv0(&normals[((u8*)color)[3]]);
                gte_ldrgb(color);
                gte_strgb(&poly[i].r2);
                gte_nccs();
                setcode(&poly[i], 0x38);
                gte_strgb(&poly[i].r3);
            }
        }
    }
}

// Sets the packets to the source colours of the model times the colour of g_KawaiState, 256 = 1.0.
void KawaiScaleColorToModel(FieldModel* model) {
    u32 i;

    if (model->visible) {
        for (i = 0; i < model->partCount; i++) {
            if (model->parts[i].visible) {
                KawaiScaleColorToPart(&model->parts[i], g_KawaiState.r, g_KawaiState.g, g_KawaiState.b);
            }
        }
    }
}

static void KawaiScaleColorToPart(FieldModelPart* part, u8 r, u8 g, u8 b) {
    u8* packets = part->packets[g_KawaiState.bufferIndex];
    u32 i;

    {
        POLY_GT4* poly = (POLY_GT4*)packets;
        u32 count = part->polyGT4Count;
        FieldModelPolyGT4* polygons = part->polyGT4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].colors[0], r, g, b);
                *(u32*)&poly[i].r1 = KawaiScaleColor(polygons[i].colors[1], r, g, b);
                *(u32*)&poly[i].r2 = KawaiScaleColor(polygons[i].colors[2], r, g, b);
                *(u32*)&poly[i].r3 = KawaiScaleColor(polygons[i].colors[3], r, g, b);
                setcode(&poly[i], 0x3C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT4* poly = (POLY_FT4*)packets;
        u32 count = part->polyFT4Count;
        FieldModelPolyFT4* polygons = part->polyFT4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].color, r, g, b);
                setcode(&poly[i], 0x2C);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_GT3* poly = (POLY_GT3*)packets;
        u32 count = part->polyGT3Count;
        FieldModelPolyGT3* polygons = part->polyGT3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].colors[0], r, g, b);
                *(u32*)&poly[i].r1 = KawaiScaleColor(polygons[i].colors[1], r, g, b);
                *(u32*)&poly[i].r2 = KawaiScaleColor(polygons[i].colors[2], r, g, b);
                setcode(&poly[i], 0x34);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_FT3* poly = (POLY_FT3*)packets;
        u32 count = part->polyFT3Count;
        FieldModelPolyFT3* polygons = part->polyFT3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].color, r, g, b);
                setcode(&poly[i], 0x24);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F3* poly = (POLY_F3*)packets;
        u32 count = part->polyF3Count;
        FieldModelPolyF3* polygons = part->polyF3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].color, r, g, b);
                setcode(&poly[i], 0x20);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G3* poly = (POLY_G3*)packets;
        u32 count = part->polyG3Count;
        FieldModelPolyG3* polygons = part->polyG3;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].colors[0], r, g, b);
                *(u32*)&poly[i].r1 = KawaiScaleColor(polygons[i].colors[1], r, g, b);
                *(u32*)&poly[i].r2 = KawaiScaleColor(polygons[i].colors[2], r, g, b);
                setcode(&poly[i], 0x30);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_F4* poly = (POLY_F4*)packets;
        u32 count = part->polyF4Count;
        FieldModelPolyF4* polygons = part->polyF4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].color, r, g, b);
                setcode(&poly[i], 0x28);
            }
        }
        packets = (u8*)(poly + count);
    }

    {
        POLY_G4* poly = (POLY_G4*)packets;
        u32 count = part->polyG4Count;
        FieldModelPolyG4* polygons = part->polyG4;

        for (i = 0; i < count; i++) {
            if (IS_PACKET_LINKED(&poly[i])) {
                *(u32*)&poly[i].r0 = KawaiScaleColor(polygons[i].colors[0], r, g, b);
                *(u32*)&poly[i].r1 = KawaiScaleColor(polygons[i].colors[1], r, g, b);
                *(u32*)&poly[i].r2 = KawaiScaleColor(polygons[i].colors[2], r, g, b);
                *(u32*)&poly[i].r3 = KawaiScaleColor(polygons[i].colors[3], r, g, b);
                setcode(&poly[i], 0x38);
            }
        }
    }
}

static u32 KawaiScaleColor(u32 color, u32 r, u32 g, u32 b) {
    return (((color & 0xFF) * r >> 8) & 0xFF) | (((color & 0xFF00) * g >> 8) & 0xFF00) |
           (((color & 0xFF0000) * b >> 8) & 0xFF0000);
}
