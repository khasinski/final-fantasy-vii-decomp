//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "tile.h"
#include <inline_o.h>

#ifndef gte_ldsxy3
#define gte_ldsxy3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $13,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $14,%0" : : "r"(r2) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("mtc2  $12,$12" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $14,$14" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $13,$13" : : : "$12", "$13", "$14", "$15", "memory");                                  \
    }
#endif

// Work area in the scratchpad while the rider is kept on the course.
typedef struct {
    /* 0x00 */ s16 courseId;
    /* 0x02 */ s16 segment;
    /* 0x04 */ s16 poly;
    /* 0x06 */ s16 result;
    /* 0x08 */ s16 tries;
    /* 0x0A */ s16 pad0A;
    /* 0x0C */ s32 side;
    /* 0x10 */ SnowCourse* course;
    /* 0x14 */ MATRIX mat;
    /* 0x34 */ SVECTOR local;
    /* 0x3C */ SnowTile* tile;
    /* 0x40 */ VECTOR world;
    /* 0x50 */ VECTOR previous;
    /* 0x60 */ u8 vertices[3];
    /* 0x63 */ u8 surface;
} SnowTrackWork;

#define SNOW_TRACK_WORK ((SnowTrackWork*)0x1F800000)

typedef struct {
    u16 sin;
    u16 cos;
} SnowSinCos;

// What the zones around a tile lead to.
enum {
    SNOW_TRACK_INSIDE,
    SNOW_TRACK_OUTSIDE,
#ifdef SNOW_SECOND_COURSE
    SNOW_TRACK_END,
    SNOW_TRACK_LEFT_CLOSED,
    SNOW_TRACK_RIGHT_CLOSED
#else
    SNOW_TRACK_LEFT_WALL,
    SNOW_TRACK_RIGHT_WALL
#endif
};

extern SnowSinCos g_SnowSinCos[4096];
extern s16 g_SnowCourseId;
extern s16 g_SnowPolyIdx;
extern u8 g_SnowCourseState;
extern u8 g_SnowGoalReady;
extern s16 g_SnoboTrackYaw;
extern s16 g_SnowLocalX;
extern s16 g_SnowLocalZ;
extern u8 g_SnowTileZones[];
extern s32 (*g_SnowZoneHandlers[])(SnowTrackWork* work);

void SnowHandleCollision(SnowRider* rider, s32 impact);

void SnowTransformToSegment(SnowTrackWork* work, s16 segment);
void SnowHitTrackSide(SnowTrackWork* work, VECTOR* position, VECTOR* previous);
s32 SnowTurnFromSide(SnowTrackWork* work);

// Keeps the rider on the course after a move. A move that leaves it is undone.
void SnowFollowTrack(VECTOR* position, VECTOR* previous) {
    SnowTrackWork* work = SNOW_TRACK_WORK;
    SVECTOR* limits;
    s32 column;
    s32 row;
    s32 value; // position, then the handler of the zone

    work->tries = 0;
    work->courseId = g_SnowCourseId;
    work->segment = g_SnowSegment;
    work->course = g_SnowCourse;
    work->world.vx = position->vx >> 12;
    work->world.vz = position->vz >> 12;
    work->previous.vx = previous->vx >> 12;
    work->previous.vz = previous->vz >> 12;
    SnowTransformToSegment(work, g_SnowSegment);

    limits = work->tile->verts;
    value = work->local.vx;
    for (column = 0; column < 3; column++) {
        if (value < limits[column].pad) {
            break;
        }
    }
    value = work->local.vz;
    for (row = 0; row < 3; row++) {
        if (value > limits[row + 3].pad) {
            break;
        }
    }
    value = g_SnowTileZones[((row << 2) + column) + (work->tile->kind << 4)];
    work->result = g_SnowZoneHandlers[value](work);
    if (work->result && ++work->tries < 4) {
        *position = *previous;
        SnowHitTrackSide(work, position, previous);
    } else {
        g_SnowLocalX = work->local.vx;
        g_SnowLocalZ = work->local.vz;
    }
}

// Whether the rider has to be put on the edge of the next tile. The first release has the test the wrong way round.
#if defined(RETAIL_JP) && !defined(SNOW_SECOND_COURSE)
#define SNOW_BEFORE_EDGE(z) ((z) < 8)
#else
#define SNOW_BEFORE_EDGE(z) ((z) > 0)
#endif

static inline void SnowEnterSegment(SnowTrackWork* work, s16 segment) {
    u8 type;
    s32 angle;
    s32 sinVal;
    s32 cosVal;
    SnowSinCos* sc;
    SnowPoint* point;

    type = work->course->tiles[segment];
    work->tile = &g_SnowTiles[type];

    angle = -work->course->headings[segment];
    sc = &g_SnowSinCos[angle & 0xfff];
    sinVal = sc->sin;
    cosVal = sc->cos;

    work->mat.m[0][1] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][1] = 0x1000;
    work->mat.m[1][2] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[0][2] = sinVal;
    sinVal = -sinVal;
    work->mat.m[0][0] = cosVal;
    work->mat.m[2][0] = sinVal;
    work->mat.m[2][2] = cosVal;

    point = &work->course->points[segment];
    work->local.vx = work->world.vx - point->x;
    work->local.vz = work->world.vz - point->z;
    ApplyMatrixSV(&work->mat, &work->local, &work->local);
}

void SnowTransformToSegment(SnowTrackWork* work, s16 segment) {
    SnowEnterSegment(work, segment);
}

#define SNOW_NEAR(v) (abs((v).vx - local->vx) <= reach && abs((v).vz - local->vz) <= reach)
#define SNOW_PACK_XZ(v) ((v)->vx << 16 | (u16)(v)->vz)

static inline s32 abs(s32 value) {
    return value < 0 ? -value : value;
}

// Returns the polygon under a point, or -1.
s32 SnowFindSurfacePoly(SVECTOR* local, SnowTile* tile, SnowTrackWork* work) {
    s32 i;
    s32 point;
    s32 a, b, c;
    s16 reach;
    SVECTOR* vert;

    reach = tile->verts[6].pad;
    point = (u16)local->vx << 16 | (u16)local->vz;
    for (i = SNOW_TILE_POLYS - 1; i != -1; i--) {
        if (!SNOW_NEAR(tile->verts[tile->polys[i][0]])) {
            continue;
        }
        if (!SNOW_NEAR(tile->verts[tile->polys[i][1]])) {
            continue;
        }
        if (!SNOW_NEAR(tile->verts[tile->polys[i][2]])) {
            continue;
        }
        *(u32*)work->vertices = *(u32*)tile->polys[i];
        vert = &tile->verts[work->vertices[0]];
        a = SNOW_PACK_XZ(vert);
        vert = &tile->verts[work->vertices[2]];
        c = SNOW_PACK_XZ(vert);
        gte_ldsxy3(point, c, a);
        gte_nclip();
        gte_stopz(&work->side);
        if (work->side < 0) {
            continue;
        }
        vert = &tile->verts[work->vertices[1]];
        b = SNOW_PACK_XZ(vert);
        gte_ldsxy3(point, a, b);
        gte_nclip();
        gte_stopz(&work->side);
        if (work->side < 0) {
            continue;
        }
        gte_ldsxy3(point, b, c);
        gte_nclip();
        gte_stopz(&work->side);
        if (work->side >= 0) {
            break;
        }
    }
    return i;
}

s32 SnowStayOnTile(SnowTrackWork* work) {
    work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
    if (work->poly < 0) {
        return SNOW_TRACK_OUTSIDE;
    }
    g_SnowPolyIdx = work->poly;
    g_SnowCourseState = work->surface;
    return SNOW_TRACK_INSIDE;
}

s32 SnowEnterNextTile(SnowTrackWork* work) {
    if (++work->segment >= work->course->segmentCount) {
#ifdef SNOW_SECOND_COURSE
        return SNOW_TRACK_END;
#else
        g_SnowGoalReady = 1;
        return SNOW_TRACK_INSIDE;
#endif
    }
    SnowEnterSegment(work, work->segment);
    if (SNOW_BEFORE_EDGE(work->local.vz)) {
        work->local.vz = 0;
    }
    work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
    if (work->poly < 0) {
        return SNOW_TRACK_OUTSIDE;
    }
    g_SnowSegment = work->segment;
    g_SnowPolyIdx = work->poly;
    g_SnowCourseState = work->surface;
    return SNOW_TRACK_INSIDE;
}

s32 SnowEnterPreviousTile(SnowTrackWork* work) {
    if (--work->segment < 0) {
        if (work->course->previous == 0xFF) {
            return SNOW_TRACK_OUTSIDE;
        }
        work->courseId = work->course->previous;
        work->course = &g_SnowCourses[work->courseId];
        work->segment = work->course->segmentCount - 1;
        SnowEnterSegment(work, work->segment);
        work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
        if (work->poly < 0) {
            return SNOW_TRACK_OUTSIDE;
        }
        g_SnowCourseId = work->courseId;
        g_SnowCourse = work->course;
    } else {
        SnowEnterSegment(work, work->segment);
        work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
        if (work->poly < 0) {
            return SNOW_TRACK_OUTSIDE;
        }
    }
    g_SnowSegment = work->segment;
    g_SnowPolyIdx = work->poly;
    g_SnowCourseState = work->surface;
    return SNOW_TRACK_INSIDE;
}

s32 SnowStayOrEnterNextTile(SnowTrackWork* work) {
    work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
    if (work->poly < 0) {
        return SnowEnterNextTile(work);
    }
    g_SnowPolyIdx = work->poly;
    g_SnowCourseState = work->surface;
    return SNOW_TRACK_INSIDE;
}

s32 SnowEnterNextCourse(SnowTrackWork* work);

s32 SnowEnterLeftCourse(SnowTrackWork* work) {
#ifdef SNOW_SECOND_COURSE
    if (g_SnowCourses[work->course->next].closed) {
        return SNOW_TRACK_LEFT_CLOSED;
    }
#endif
    work->courseId = work->course->next;
    return SnowEnterNextCourse(work);
}

s32 SnowEnterNextCourse(SnowTrackWork* work) {
    work->course = &g_SnowCourses[work->courseId];
    work->segment = 0;
    SnowEnterSegment(work, 0);
    work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
    if (work->poly < 0) {
        return SNOW_TRACK_OUTSIDE;
    }
    g_SnowCourseId = work->courseId;
    g_SnowSegment = work->segment;
    g_SnowPolyIdx = work->poly;
    g_SnowCourse = work->course;
    g_SnowCourseState = work->surface;
    return SNOW_TRACK_INSIDE;
}

s32 SnowEnterRightCourse(SnowTrackWork* work) {
#ifdef SNOW_SECOND_COURSE
    if (g_SnowCourses[work->course->nextBranch].closed) {
        return SNOW_TRACK_RIGHT_CLOSED;
    }
#endif
    work->courseId = work->course->nextBranch;
    return SnowEnterNextCourse(work);
}

s32 SnowStayOrEnterLeftCourse(SnowTrackWork* work) {
    work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
    if (work->poly < 0) {
#ifdef SNOW_SECOND_COURSE
        if (g_SnowCourses[work->course->next].closed) {
            return SNOW_TRACK_LEFT_CLOSED;
        }
#endif
        work->courseId = work->course->next;
        return SnowEnterNextCourse(work);
    }
    g_SnowPolyIdx = work->poly;
    g_SnowCourseState = work->surface;
    return SNOW_TRACK_INSIDE;
}

s32 SnowStayOrEnterRightCourse(SnowTrackWork* work) {
    work->poly = SnowFindSurfacePoly(&work->local, work->tile, work);
    if (work->poly < 0) {
#ifdef SNOW_SECOND_COURSE
        if (g_SnowCourses[work->course->nextBranch].closed) {
            return SNOW_TRACK_RIGHT_CLOSED;
        }
#endif
        work->courseId = work->course->nextBranch;
        return SnowEnterNextCourse(work);
    }
    g_SnowPolyIdx = work->poly;
    g_SnowCourseState = work->surface;
    return SNOW_TRACK_INSIDE;
}

s32 SnowLeaveTrack(SnowTrackWork* work) {
    return SNOW_TRACK_OUTSIDE;
}

// Bounces the rider off the side of the course. A slow one just stops.
#ifdef SNOW_SECOND_COURSE
void SnowHitTrackSide(SnowTrackWork* work, VECTOR* position, VECTOR* previous) {
    s32 impact;

    if (g_SnowRider.state.bytes[0] == 2 || g_SnowRider.speed < 0x80) {
        g_SnowRider.velocityX = 0;
        g_SnowRider.velocityZ = 0;
    } else {
        impact = SnowTurnFromSide(work);
        if (impact > 0x800) {
            impact = 0x1000 - impact;
        }
        SnowHandleCollision(&g_SnowRider, impact);
    }
}
#else
void SnowHitTrackSide(SnowTrackWork* work, VECTOR* position, VECTOR* previous) {
    s32 impact;

    if (g_SnowCourse->flags[g_SnowSegment] & 0x80) {
        SnowTurnFromSide(work);
        return;
    }
    if (g_SnowRider.state.bytes[0] != 2) {
        if (work->result >= SNOW_TRACK_LEFT_WALL) {
            if (g_SnowRider.speed > 0x80) {
                impact = (g_SnoboTrackYaw + (work->result == SNOW_TRACK_LEFT_WALL ? 0x200 : -0x200)) & 0x7FF;
                SnowHandleCollision(&g_SnowRider, impact);
                return;
            }
        } else if (g_SnowRider.speed > 0x80) {
            impact = SnowTurnFromSide(work);
            if (impact > 0x800) {
                impact = 0x1000 - impact;
            }
            SnowHandleCollision(&g_SnowRider, impact);
            return;
        }
    }
    g_SnowRider.velocityX = 0;
    g_SnowRider.velocityZ = 0;
}
#endif

// Mirrors the velocity at the direction of the course and returns the turn.
s32 SnowTurnFromSide(SnowTrackWork* work) {
    s32 angle;
    s32 turn;
    s32 sinVal;
    s32 cosVal;
    SnowSinCos* sc;

    work->course = g_SnowCourse;
    work->segment = g_SnowSegment;
    work->tile = &g_SnowTiles[work->course->tiles[work->segment]];
    angle = ratan2(g_SnowRider.velocityX, g_SnowRider.velocityZ) & 0xFFF;
#ifdef SNOW_SECOND_COURSE
    switch (work->result) {
    case SNOW_TRACK_OUTSIDE:
        turn = work->tile->verts[(s16)(g_SnowPolyIdx / 6) + 8].pad + work->course->headings[work->segment] + 0x800;
        break;
    case SNOW_TRACK_END:
    case SNOW_TRACK_LEFT_CLOSED:
    case SNOW_TRACK_RIGHT_CLOSED:
        turn = g_SnoboTrackYaw + 0x400;
        break;
    }
    turn = (0x800 - (angle - (turn & 0x7FF))) * 2 & 0xFFF;
#else
    turn = (work->tile->verts[(s16)(g_SnowPolyIdx / 6) + 8].pad + work->course->headings[work->segment] + 0x800) & 0x7FF;
    turn = (0x800 - (angle - turn)) * 2 & 0xFFF;
#endif
    sc = &g_SnowSinCos[turn];
    sinVal = sc->sin;
    cosVal = sc->cos;
    work->mat.m[0][1] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][1] = 0x1000;
    work->mat.m[1][2] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[0][2] = sinVal;
    sinVal = -sinVal;
    work->mat.m[0][0] = cosVal;
    work->mat.m[2][0] = sinVal;
    work->mat.m[2][2] = cosVal;
    ApplyMatrixLV(&work->mat, (VECTOR*)&g_SnowRider.velocityX, (VECTOR*)&g_SnowRider.velocityX);
    return turn;
}
