#ifndef RETAIL_SNOW2_SECTIONS_H
#define RETAIL_SNOW2_SECTIONS_H

#define SNOW_SECOND_COURSE
#include "../snobo/props.h"
#include "../snobo/region.h"
#include "../snobo/snow.h"

// Faster runs than these get the extra balloons of a course.
#ifdef SNOW_PAL
#define SNOW_TRIAL_TIME1 0x1180000
#define SNOW_TRIAL_TIME2 0x1450000
#define SNOW_TRIAL_TIME3 0x1540000
#else
#define SNOW_TRIAL_TIME1 0x1050000
#define SNOW_TRIAL_TIME2 0x1200000
#define SNOW_TRIAL_TIME3 0x1350000
#endif

// Where a section places its props, relative to the origin of the section.
#define SNOW_SPOT                                                                                                      \
    s16 angle;                                                                                                         \
    s16 x, y, z

typedef struct {
    SNOW_SPOT;
} SnowSpot;

typedef struct {
    SNOW_SPOT;
    s16 kind;
} SnowKindSpot;

typedef struct {
    SNOW_SPOT;
    s16 model, subModel;
} SnowModelSpot;

typedef struct {
    SNOW_SPOT;
    s16 phase;
    s16 distance; // how far the racer keeps going
} SnowRacerSpot;

typedef struct {
    SNOW_SPOT;
    s16 height;
    s16 large;
    s16 fixed;
    s16 pad0E;
} SnowIcicleSpot;

typedef struct {
    SNOW_SPOT;
    s16 height;
    s16 spin;
    s16 phase;
} SnowHovererSpot;

typedef struct {
    SNOW_SPOT;
    s16 phase;
    s16 turnShift;
    s16 speedShift;
    s16 large;
} SnowRollerSpot;

// The course runs downhill along Z at a constant slope.
#define SNOW_SLOPE_START 45122
#define SNOW_SECTION_AT(z) ((((z) >> 12) - SNOW_SLOPE_START) / 1483 + 142)
#define SNOW_SLOPE_Y(z) (((((z) >> 12) - SNOW_SLOPE_START) * 22629 / 84531 + 68150) << 12)

extern SnowPos g_SnowSectionOrigins[]; // whole world units
extern s16 g_Snow2CurSection;
extern s16 g_Snow2FinishFlag;
extern s16 g_Snow2CourseIdx;
extern u8 g_Snow2BranchSet;
extern u16 g_SnowGoalTimer;

void SnowStartJumpSfx(void);
void SnoboPlayChannelSfx(s32 channel, s32 sound, s32 pan);

void SnowSpawnModel(s16 section, SnowModelSpot* spot);
void SnowSpawnBalloon(s16 section, SnowKindSpot* spot);
void SnowSpawnPillar(s16 section, SnowSpot* spot);
void SnowSpawnLoose(s16 section, SnowKindSpot* spot);
void SnowSpawnMoogle(s16 section, SnowKindSpot* spot);
void SnowSpawnHopper(s16 section, SnowKindSpot* spot);
void SnowSpawnLeftSign(s16 section, SnowKindSpot* spot);
void SnowSpawnRightSign(s16 section, SnowKindSpot* spot);
void SnowSpawnSnowman(s16 section, SnowKindSpot* spot);
void SnowSpawnRock(s16 section, SnowKindSpot* spot);
void SnowSpawnCircler(s16 section, SnowKindSpot* spot);
void SnowSpawnPost(s16 section, SnowSpot* spot);
void SnowSpawnSkierAcross(s16 section, SnowSpot* spot);
void SnowSpawnBoarderAcross(s16 section, SnowSpot* spot);
void SnowSpawnSkier(s16 section, SnowRacerSpot* spot);
void SnowSpawnBoarder(s16 section, SnowRacerSpot* spot);
void SnowSpawnIcicle(s16 section, SnowIcicleSpot* spot);
void SnowSpawnHoverer(s16 section, SnowHovererSpot* spot);
void SnowSpawnRoller(s16 section, SnowRollerSpot* spot);

// Turns and moves a template to a spot of the section.
static inline void SnowPlaceInit(SnowPropInit* init, s16 section, SnowSpot* spot) {
    SnowPos* origin;

    init->rot.vy = spot->angle;
    origin = &g_SnowSectionOrigins[section];
    init->pos.x = (spot->x + origin->x) << 12;
    init->pos.y = (spot->y + origin->y) << 12;
    init->pos.z = (spot->z + origin->z) << 12;
}

// Falling behind a cliff makes the rider scream.
static inline void SnowCheckFall(s32 section) {
    if (g_Snow2CurSection == section && g_SnowRider.state.bytes[0] != 11 &&
        (g_SnowRider.ground - g_SnowRider.position.vy) >> 12 > 0x240) {
        SnowStartJumpSfx();
    }
}

// The rider hits the arch when jumping at the wrong height.
static inline void SnowCheckArch(s32 section) {
    s32 height;
    s32 state;

    if (section == g_Snow2CurSection && (u32)(g_SnowGoalTimer - 24) < 24 && g_SnowRider.state.bytes[0] != 10 &&
        g_SnowRider.state.bytes[0] != 12) {
        height = (g_SnowRider.ground - g_SnowRider.position.vy) >> 12;
        if (height >= 256) {
            if (height < 448) {
                state = 12;
            } else if (height < 456) {
                state = 10;
            } else {
                return;
            }
            g_SnowRider.state.value = state;
            SnoboPlayChannelSfx(2, 0xF0, 0);
        }
    }
}

typedef struct {
    s16 sin, cos;
} SnowSinCos;

extern SnowSinCos g_SnoboSinCosTable[];

static inline void SnowYawMatrix(s16 angle, MATRIX* mat) {
    SnowSinCos* entry;
    s16 sin;
    s16 cos;

    entry = &g_SnoboSinCosTable[angle & 0xFFF];
    sin = entry->sin;
    cos = entry->cos;
    mat->m[0][0] = cos;
    mat->m[0][1] = 0;
    mat->m[0][2] = sin;
    mat->m[1][0] = 0;
    mat->m[1][1] = 0x1000;
    mat->m[1][2] = 0;
    mat->m[2][0] = -sin;
    mat->m[2][1] = 0;
    mat->m[2][2] = cos;
}

#endif
