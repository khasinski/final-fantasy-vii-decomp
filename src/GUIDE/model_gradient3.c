//! PSYQ=4.0
// The triangles of a model that have a color of their own for every corner. Provenance: written here from the
// disassembly, the names are those of libgs.
#include "polygon.h"

#define GRADIENT_G3(name, LIGHT)                                                                    \
    u8* name(GradientG3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,               \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                     \
        PolygonWork* work = (PolygonWork*)scratch;                                                  \
        POLY_G3* packet = (POLY_G3*)packets;                                                        \
        GsOT_TAG* tags = table->org;                                                                \
        s32 i;                                                                                      \
                                                                                                    \
        work->shift = shift;                                                                        \
        work->table = tags;                                                                         \
        for (i = 0; i < count; i++, primitive++) {                                                  \
            gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]); \
            gte_rtpt();                                                                             \
            gte_stflg(&work->flag3);                                                                \
            if (work->flag3 & GTE_ERROR) {                                                          \
                continue;                                                                           \
            }                                                                                       \
            gte_nclip();                                                                            \
            gte_stopz(&work->depth);                                                                \
            if (work->depth <= 0) {                                                                 \
                continue;                                                                           \
            }                                                                                       \
            gte_stsxy3_g3(packet);                                                                  \
            gte_avsz3();                                                                            \
            gte_stotz(&work->depth);                                                                \
            gte_ldrgb(&primitive->c0);                                                              \
            gte_ldv0(&normals[primitive->n0]);                                                      \
            LIGHT();                                                                                \
            work->tag3 = &work->table[work->depth >> work->shift];                                  \
            gte_strgb(&packet->r0);                                                                 \
            gte_ldrgb(&primitive->c1);                                                              \
            gte_ldv0(&normals[primitive->n1]);                                                      \
            LIGHT();                                                                                \
            WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x06000000;                              \
            gte_strgb(&packet->r1);                                                                 \
            gte_ldrgb(&primitive->c2);                                                              \
            gte_ldv0(&normals[primitive->n2]);                                                      \
            LIGHT();                                                                                \
            WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
            gte_strgb(&packet->r2);                                                                 \
            packet++;                                                                               \
        }                                                                                           \
        return (u8*)packet;                                                                         \
    }

GRADIENT_G3(GsTMDfastG3GL, gte_nccs)
GRADIENT_G3(GsTMDfastG3GLFG, gte_ncds)

u8* GsTMDfastG3GNL(GradientG3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets, s32 count, s32 shift, GsOT* table, u32* scratch) {
    PolygonWork* work = (PolygonWork*)scratch;
    POLY_G3* packet = (POLY_G3*)packets;
    GsOT_TAG* tags = table->org;
    s32 i;

    work->shift = shift;
    work->table = tags;
    for (i = 0; i < count; i++, primitive++) {
        gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]);
        gte_rtpt();
        WORD(packet->r0) = WORD(primitive->c0);
        gte_stflg(&work->flag3);
        if (work->flag3 & GTE_ERROR) {
            continue;
        }
        gte_nclip();
        WORD(packet->r1) = WORD(primitive->c1);
        gte_stopz(&work->depth);
        if (work->depth <= 0) {
            continue;
        }
        gte_stsxy3_g3(packet);
        gte_avsz3();
        WORD(packet->r2) = WORD(primitive->c2);
        gte_stotz(&work->depth);
        work->tag3 = &work->table[work->depth >> work->shift];
        WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x06000000;
        WORD(*work->tag3) = (u32)packet & 0xFFFFFF;
        packet++;
    }
    return (u8*)packet;
}

#define GRADIENT_F3(name, LIGHT)                                                                    \
    u8* name(GradientF3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,               \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                     \
        PolygonWork* work = (PolygonWork*)scratch;                                                  \
        POLY_G3* packet = (POLY_G3*)packets;                                                        \
        GsOT_TAG* tags = table->org;                                                                \
        s32 i;                                                                                      \
                                                                                                    \
        work->shift = shift;                                                                        \
        work->table = tags;                                                                         \
        for (i = 0; i < count; i++, primitive++) {                                                  \
            gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]); \
            gte_rtpt();                                                                             \
            WORD(work->color) = WORD(primitive->c0);                                                \
            work->color.cd = primitive->mode | 0x10;                                                \
            gte_stflg(&work->flag3);                                                                \
            if (work->flag3 & GTE_ERROR) {                                                          \
                continue;                                                                           \
            }                                                                                       \
            gte_nclip();                                                                            \
            gte_stopz(&work->depth);                                                                \
            if (work->depth <= 0) {                                                                 \
                continue;                                                                           \
            }                                                                                       \
            gte_stsxy3_g3(packet);                                                                  \
            gte_avsz3();                                                                            \
            gte_stotz(&work->depth);                                                                \
            gte_ldrgb(&work->color);                                                                \
            gte_ldv0(&normals[primitive->normal]);                                                  \
            LIGHT();                                                                                \
            work->tag3 = &work->table[work->depth >> work->shift];                                  \
            gte_strgb(&packet->r0);                                                                 \
            gte_ldrgb(&primitive->c1);                                                              \
            gte_ldv0(&normals[primitive->normal]);                                                  \
            LIGHT();                                                                                \
            WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x06000000;                              \
            gte_strgb(&packet->r1);                                                                 \
            gte_ldrgb(&primitive->c2);                                                              \
            gte_ldv0(&normals[primitive->normal]);                                                  \
            LIGHT();                                                                                \
            WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
            gte_strgb(&packet->r2);                                                                 \
            packet++;                                                                               \
        }                                                                                           \
        return (u8*)packet;                                                                         \
    }

GRADIENT_F3(GsTMDfastF3GL, gte_nccs)
GRADIENT_F3(GsTMDfastF3GLFG, gte_ncds)

u8* GsTMDfastF3GNL(GradientF3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets, s32 count, s32 shift, GsOT* table, u32* scratch) {
    PolygonWork* work = (PolygonWork*)scratch;
    POLY_G3* packet = (POLY_G3*)packets;
    GsOT_TAG* tags = table->org;
    s32 i;

    work->shift = shift;
    work->table = tags;
    for (i = 0; i < count; i++, primitive++) {
        gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]);
        gte_rtpt();
        WORD(packet->r0) = WORD(primitive->c0) & 0xFFFFFF;
        packet->code = primitive->mode | 0x10;
        gte_stflg(&work->flag3);
        if (work->flag3 & GTE_ERROR) {
            continue;
        }
        gte_nclip();
        WORD(packet->r1) = WORD(primitive->c1);
        gte_stopz(&work->depth);
        if (work->depth <= 0) {
            continue;
        }
        gte_stsxy3_g3(packet);
        gte_avsz3();
        WORD(packet->r2) = WORD(primitive->c2);
        gte_stotz(&work->depth);
        work->tag3 = &work->table[work->depth >> work->shift];
        WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x06000000;
        WORD(*work->tag3) = (u32)packet & 0xFFFFFF;
        packet++;
    }
    return (u8*)packet;
}
