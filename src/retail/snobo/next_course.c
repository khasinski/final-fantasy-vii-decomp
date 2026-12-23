//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ u8* tileTypes;
    /* 0x0C */ u8* flags;
    /* 0x10 */ u8 pad10[0x08];
    /* 0x18 */ s16* headings;
    /* 0x1C */ SnowPoint* points;
} SnowCourseEntry;

typedef struct {
    /* 0x000 */ u8 raw[884];
} SnowCourseTile;

typedef struct {
    /* 0x00 */ s16 courseId;
    /* 0x02 */ s16 segment;
    /* 0x04 */ s16 polyIdx;
    /* 0x06 */ u8 pad06[0x0A];
    /* 0x10 */ SnowCourseEntry* course;
    /* 0x14 */ MATRIX mat;
    /* 0x34 */ SVECTOR local;
    /* 0x3C */ SnowCourseTile* tile;
    /* 0x40 */ VECTOR worldPos;
    /* 0x50 */ u8 pad50[0x13];
    /* 0x63 */ u8 courseState;
} SnowCourseWork;

typedef struct {
    u16 sin;
    u16 cos;
} SnowSinCos;

extern SnowCourseEntry g_SnowCourses[];
extern SnowCourseTile g_SnowTrackTiles[];
extern SnowSinCos g_SnowSinCos[4096];
extern s16 g_SnowCourseId;
extern s16 g_SnowPolyIdx;
extern SnowCourseEntry* g_SnowTrackCourse;
extern u8 g_SnowCourseState;

s32 SnowFindSurfacePoly(SVECTOR* local, SnowCourseTile* tile, SnowCourseWork* work);

s32 SnowEnterNextCourse(SnowCourseWork* work) {
    u8 type;
    s32 angle;
    s32 sinVal;
    s32 cosVal;
    SnowSinCos* sc;
    SnowPoint* point;

    work->course = &g_SnowCourses[work->courseId];
    work->segment = 0;

    type = work->course->tileTypes[0];
    work->tile = &g_SnowTrackTiles[type];

    angle = -work->course->headings[0];
    sc = &g_SnowSinCos[angle & 0xfff];
    sinVal = sc->sin;
    cosVal = sc->cos;

    work->mat.m[1][1] = 0x1000;
    work->mat.m[0][1] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][2] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[0][2] = sinVal;
    sinVal = -sinVal;
    work->mat.m[0][0] = cosVal;
    work->mat.m[2][0] = sinVal;
    work->mat.m[2][2] = cosVal;

    point = work->course->points;
    work->local.vx = work->worldPos.vx - point->x;
    work->local.vz = work->worldPos.vz - point->z;
    ApplyMatrixSV(&work->mat, &work->local, &work->local);

    work->polyIdx = SnowFindSurfacePoly(&work->local, work->tile, work);
    if (work->polyIdx < 0) {
        return 1;
    }

    g_SnowCourseId = work->courseId;
    g_SnowSegment = work->segment;
    g_SnowPolyIdx = work->polyIdx;
    g_SnowTrackCourse = work->course;
    g_SnowCourseState = work->courseState;
    return 0;
}
