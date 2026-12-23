//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

typedef struct {
    /* 0x00 */ MATRIX mat;
    /* 0x20 */ u_long* ot;
    /* 0x24 */ SVECTOR* points;
    /* 0x28 */ u32* faces;
    /* 0x2C */ SubFaceColors* colors;
    /* 0x30 */ s32 count;
    /* 0x34 */ u32 code;
} ModelWork;

#define MODEL_WORK ((ModelWork*)0x1F800000)

// Starts the next product and stores the last one as a column of a matrix that the compiler addresses.
#define gte_rtcolumn(op, mat, column)                                                              \
    __asm__ volatile("mfc2 $12,$9; mfc2 $13,$10; mfc2 $14,$11;" op                                 \
                     "\n sh $12,%0\n sh $13,%1\n sh $14,%2"                                       \
                     : "=m"((mat).m[0][column]), "=m"((mat).m[1][column]), "=m"((mat).m[2][column]) \
                     : : "$12", "$13", "$14")

// Takes the place that the last product has given as the shift.
#define gte_macplace()                                                                             \
    __asm__ volatile("mfc2 $12,$25; mfc2 $13,$26; mfc2 $14,$27;"                                   \
                     "ctc2 $12,$5; ctc2 $13,$6; ctc2 $14,$7"                                       \
                     : : : "$12", "$13", "$14")

#define gte_nop() __asm__ volatile("nop")

// The second and the third place on the screen into a triangle; the first is where that of a line is.
#define gte_stpoly12(poly) __asm__ volatile("swc2 $13,16(%0); swc2 $14,24(%0)" : : "r"(poly) : "memory")

#define gte_ldpoint(point, xy, z)                                                                  \
    pointY = (point)->vy;                                                                          \
    pointZ = (point)->vz;                                                                          \
    pointXy = (u16)(point)->vx | (pointY << 16);                                                   \
    gte_mtc2(pointXy, xy);                                                                         \
    gte_mtc2(pointZ, z)

// The three corners of a face are the bytes of a word.
#define FACE_POINT0(points, face) ((SVECTOR*)((((face) & 0xFF) << 3) + (u32)(points)))
#define FACE_POINT1(points, face) ((SVECTOR*)((((face) >> 5) & 0x7F8) + (u32)(points)))
#define FACE_POINT2(points, face) ((SVECTOR*)((((face) >> 13) & 0x7F8) + (u32)(points)))

// Draws a model at g_SubDrawPos with the rotation of g_SubDrawRot and returns the end of its triangles.
void* SubDrawModel(void* pkt, SubModel* model) {
    ModelWork* work = MODEL_WORK;
    POLY_G3* poly = pkt;
    s32 unused;
    s32 i;
    s32 pointY;
    s32 pointZ;
    u32 pointXy;

    {
        u32 entry;
        s32 sine;
        s32 cosine;

        entry = SUB_SINCOS(g_SubDrawRot.vx);
        cosine = entry >> 16;
        sine = entry & 0xFFFF;
        gte_ctc2(0x1000, 0);
        gte_ctc2(0, 1);
        entry = (-sine << 16) | cosine;
        gte_ctc2(entry, 2);
        entry = sine << 16;
        gte_ctc2(entry, 3);
        gte_ctc2(cosine, 4);
    }
    {
        u32 entry;
        s32 sine;
        s32 cosine;

        entry = SUB_SINCOS(g_SubDrawRot.vz);
        sine = entry & 0xFFFF;
        cosine = entry >> 16;
        entry = cosine | (sine << 16);
        gte_mtc2(entry, 0);
        gte_mtc2(0, 1);
        sine = -sine;
        cosine <<= 16;
        sine &= 0xFFFF;
        entry = cosine | sine;
        gte_mtc2(entry, 2);
        gte_mtc2(0, 3);
        gte_mtc2(0, 4);
        gte_mtc2(0x1000, 5);
        gte_rtv0();
        gte_rtnext(GTE_RTV1, 0, 1);
        gte_rtnext(GTE_RTV2, 2, 3);
        gte_rtnext("", 4, 5);
    }
    {
        u32 entry;
        s32 sine;

        entry = SUB_SINCOS(g_SubDrawRot.vy);
        sine = entry & 0xFFFF;
        entry >>= 16;
        gte_ctc2(entry, 0);
        gte_ctc2(sine, 1);
        gte_ctc2(0x1000, 2);
        sine = -sine;
        sine &= 0xFFFF;
        gte_ctc2(sine, 3);
        gte_ctc2(entry, 4);
        gte_rtv0();
        gte_rtnext(GTE_RTV1, 0, 1);
        gte_rtnext(GTE_RTV2, 2, 3);
        gte_rtnext("", 4, 5);
    }
    gte_SetRotMatrix(&g_SubViewMatrix);
    gte_rtv0();
    gte_rtcolumn(GTE_RTV1, work->mat, 0);
    gte_rtcolumn(GTE_RTV2, work->mat, 1);
    gte_rtcolumn("", work->mat, 2);
    gte_SetTransMatrix(&g_SubViewMatrix);
    gte_ldv0(&g_SubDrawPos);
    gte_rtv0tr();
    gte_SetRotMatrix(&work->mat);
    gte_macplace();

    {
        s32 buffer = g_SubBuffer;
        u_long* ots = g_SubOt[0];

        work->ot = ots + buffer * SUB_OT_LENGTH;
    }
    work->points = model->points;
    work->faces = model->faces;
    work->colors = model->colors;
    {
        s32 count = model->count;

        work->code = 0x30000000;
        work->count = count;
    }
    {
        u32 face = work->faces[0];

        gte_ldpoint(FACE_POINT0(work->points, face), 0, 1);
        gte_ldpoint(FACE_POINT1(work->points, face), 2, 3);
        gte_ldpoint(FACE_POINT2(work->points, face), 4, 5);
        gte_nop();
    }
    i = 1;
    do {
        s32 flag;
        s32 side;

        gte_rtpt_b();
        {
            // The next face is loaded while this one is finished.
            u32 face = work->faces[i];
            SVECTOR* point0 = FACE_POINT0(work->points, face);
            SVECTOR* point1 = FACE_POINT1(work->points, face);
            SVECTOR* point2 = FACE_POINT2(work->points, face);
            u32 xy0;
            u32 xy1;
            u32 xy2;
            s32 value0;
            s32 value1;
            s32 z2;

            xy0 = (u16)point0->vx;
            xy1 = (u16)point1->vx;
            xy2 = (u16)point2->vx;
            xy0 |= point0->vy << 16;
            xy1 |= point1->vy << 16;
            xy2 |= point2->vy << 16;
            value0 = point0->vz;
            value1 = point1->vz;
            z2 = point2->vz;
            gte_readflag_b(flag);
            gte_nclip_b();
            gte_mtc2(xy0, 0);
            gte_mtc2(value0, 1);
            gte_mtc2(xy1, 2);
            gte_mtc2(value1, 3);
            gte_mtc2(xy2, 4);
            gte_mtc2(z2, 5);
        }
        if (flag >= 0) {
            gte_readside(side);
            if (side > 0) {
                SubFaceColors* colors;
                u32 color0;
                u32 color1;
                s32 otz;

                gte_avsz3_b();
                colors = &work->colors[i - 1];
                color0 = work->code | colors->color[0];
                color1 = colors->color[1];
                *(u_long*)&poly->r0 = color0;
                color0 = colors->color[2];
                *(u_long*)&poly->r1 = color1;
                *(u_long*)&poly->r2 = color0;
                gte_mfc2(otz, 7);
                gte_stline0(poly);
                if (otz < SUB_OT_LENGTH) {
                    u_long* entry;

                    gte_stpoly12(poly);
                    entry = &work->ot[otz];
                    *(u_long*)poly = SUB_ADDR(*entry) | 0x06000000;
                    *entry = SUB_ADDR(poly);
                    poly++;
                }
            }
        }
        i++;
    } while (i < work->count);
    return poly;
}
