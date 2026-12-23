//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/rider_model.h"
#include "../snobo/tmd.h"

#ifdef SNOW_VARIABLE_POSE
extern SnowBone g_SnowCloudBones[];
extern SnowBone g_SnowTifaBones[];
extern SnowBone g_SnowCidBones[];

s16 g_SnowBoneCounts[SNOW_RIDER_COUNT] = {19, 21, 19};
SnowBone* g_SnowSkeletons[SNOW_RIDER_COUNT] = {g_SnowCloudBones, g_SnowTifaBones, g_SnowCidBones};

// The models of the three riders and their boards, from the first one that is drawn.
SnowBodyPart g_SnowCloudParts[] = {
    {0xE, SNOW_DRAW_FT3, 2, 1},
    {0xD, SNOW_DRAW_G3, 14, 13},
    {0xC, SNOW_DRAW_G3, 0, -1},
    {0xB, SNOW_DRAW_G3, 1, 0},
    {0x0, SNOW_DRAW_G3, 2, 1},
    {0x4, SNOW_DRAW_G3, 5, 4},
    {0x2, SNOW_DRAW_G3, 9, 8},
    {0x3, SNOW_DRAW_G3, 6, 5},
    {0x1, SNOW_DRAW_G3, 10, 9},
    {0xA, SNOW_DRAW_G3, 12, 11},
    {0x7, SNOW_DRAW_G3, 16, 15},
    {0x9, SNOW_DRAW_G3, 13, 12},
    {0x6, SNOW_DRAW_G3, 17, 16},
    {0x8, SNOW_DRAW_G3, 14, 13},
    {0x5, SNOW_DRAW_G3, 18, 17},
    {-1, -1, -1, -1},
};
SnowBodyPart g_SnowTifaParts[] = {
    {0x108, SNOW_DRAW_FT3, 2, 1},
    {0x107, SNOW_DRAW_G3, 14, 13},
    {0x105, SNOW_DRAW_G3, 0, -1},
    {0x104, SNOW_DRAW_G3, 1, 0},
    {0xF9, SNOW_DRAW_G3, 2, 1},
    {0xFD, SNOW_DRAW_G3, 5, 4},
    {0xFB, SNOW_DRAW_G3, 9, 8},
    {0xFC, SNOW_DRAW_G3, 6, 5},
    {0xFA, SNOW_DRAW_G3, 10, 9},
    {0x103, SNOW_DRAW_G3, 12, 11},
    {0x100, SNOW_DRAW_G3, 16, 15},
    {0x102, SNOW_DRAW_G3, 13, 12},
    {0xFF, SNOW_DRAW_G3, 17, 16},
    {0x101, SNOW_DRAW_G3, 14, 13},
    {0xFE, SNOW_DRAW_G3, 18, 17},
    {0x106, SNOW_DRAW_G3, 20, 19},
    {-1, -1, -1, -1},
};
SnowBodyPart g_SnowCidParts[] = {
    {0x117, SNOW_DRAW_FT3, 2, 1},
    {0x116, SNOW_DRAW_G3, 14, 13},
    {0x115, SNOW_DRAW_G3, 0, -1},
    {0x114, SNOW_DRAW_G3, 1, 0},
    {0x109, SNOW_DRAW_G3, 2, 1},
    {0x10D, SNOW_DRAW_G3, 5, 4},
    {0x10B, SNOW_DRAW_G3, 9, 8},
    {0x10C, SNOW_DRAW_G3, 6, 5},
    {0x10A, SNOW_DRAW_G3, 10, 9},
    {0x113, SNOW_DRAW_G3, 12, 11},
    {0x110, SNOW_DRAW_G3, 16, 15},
    {0x112, SNOW_DRAW_G3, 13, 12},
    {0x10F, SNOW_DRAW_G3, 17, 16},
    {0x111, SNOW_DRAW_G3, 14, 13},
    {0x10E, SNOW_DRAW_G3, 18, 17},
    {-1, -1, -1, -1},
};

SnowBodyPart* g_SnowBodies[SNOW_RIDER_COUNT] = {g_SnowCloudParts, g_SnowTifaParts, g_SnowCidParts};
#endif
