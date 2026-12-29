//! PSYQ=4.0
// The quadrangles of a model that have a color of their own for every corner. Provenance: written here from the
// disassembly, the names are those of libgs.
#include "polygon.h"

#define GRADIENT_F4(name, LIGHT)                                                                    \
    u8* name(GradientF4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,               \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                     \
        PolygonWork* work = (PolygonWork*)scratch;                                                  \
        POLY_G4* packet = (POLY_G4*)packets;                                                        \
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
            gte_stflg(&work->flag4);                                                                \
            if (work->flag4 & 0x80000000) {                                                         \
                continue;                                                                           \
            }                                                                                       \
            gte_nclip();                                                                            \
            gte_stopz(&work->depth);                                                                \
            if (work->depth <= 0) {                                                                 \
                continue;                                                                           \
            }                                                                                       \
            gte_stsxy3_g3(packet);                                                                  \
            gte_ldv0(&vertices[primitive->v3]);                                                     \
            gte_rtps();                                                                             \
            gte_stflg(&work->flag4);                                                                \
            if (work->flag4 & 0x80000000) {                                                         \
                continue;                                                                           \
            }                                                                                       \
            gte_stsxy(&packet->x3);                                                                 \
            gte_avsz4();                                                                            \
            gte_stotz(&work->depth);                                                                \
            gte_ldrgb(&work->color);                                                                \
            gte_ldv0(&normals[primitive->normal]);                                                  \
            LIGHT();                                                                                \
            work->tag4 = &work->table[work->depth >> work->shift];                                  \
            gte_strgb(&packet->r0);                                                                 \
            gte_ldrgb(&primitive->c1);                                                              \
            gte_ldv0(&normals[primitive->normal]);                                                  \
            LIGHT();                                                                                \
            WORD(*packet) = WORD(*work->tag4) & 0xFFFFFF | 0x08000000;                              \
            gte_strgb(&packet->r1);                                                                 \
            gte_ldrgb(&primitive->c2);                                                              \
            gte_ldv0(&normals[primitive->normal]);                                                  \
            LIGHT();                                                                                \
            WORD(*work->tag4) = (u32)packet & 0xFFFFFF;                                             \
            gte_strgb(&packet->r2);                                                                 \
            gte_ldrgb(&primitive->c3);                                                              \
            gte_ldv0(&normals[primitive->normal]);                                                  \
            LIGHT();                                                                                \
            gte_strgb(&packet->r3);                                                                 \
            packet++;                                                                               \
        }                                                                                           \
        return (u8*)packet;                                                                         \
    }

GRADIENT_F4(GsTMDfastF4GL, gte_nccs)
GRADIENT_F4(GsTMDfastF4GLFG, gte_ncds)

u8* GsTMDfastF4GNL(GradientF4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets, s32 count, s32 shift, GsOT* table, u32* scratch) {
    PolygonWork* work = (PolygonWork*)scratch;
    POLY_G4* packet = (POLY_G4*)packets;
    GsOT_TAG* tags = table->org;
    s32 i;

    work->shift = shift;
    work->table = tags;
    for (i = 0; i < count; i++, primitive++) {
        gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]);
        gte_rtpt();
        WORD(packet->r0) = WORD(primitive->c0) & 0xFFFFFF;
        packet->code = primitive->mode | 0x10;
        gte_stflg(&work->flag4);
        if (work->flag4 & 0x80000000) {
            continue;
        }
        gte_nclip();
        WORD(packet->r1) = WORD(primitive->c1);
        gte_stopz(&work->depth);
        if (work->depth <= 0) {
            continue;
        }
        gte_stsxy3_g3(packet);
        gte_ldv0(&vertices[primitive->v3]);
        gte_rtps();
        WORD(packet->r2) = WORD(primitive->c2);
        gte_stflg(&work->flag4);
        if (work->flag4 & 0x80000000) {
            continue;
        }
        gte_stsxy(&packet->x3);
        gte_avsz4();
        WORD(packet->r3) = WORD(primitive->c3);
        gte_stotz(&work->depth);
        work->tag4 = &work->table[work->depth >> work->shift];
        WORD(*packet) = WORD(*work->tag4) & 0xFFFFFF | 0x08000000;
        WORD(*work->tag4) = (u32)packet & 0xFFFFFF;
        packet++;
    }
    return (u8*)packet;
}

#define GRADIENT_G4(name, LIGHT)                                                                    \
    u8* name(GradientG4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,               \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                     \
        PolygonWork* work = (PolygonWork*)scratch;                                                  \
        POLY_G4* packet = (POLY_G4*)packets;                                                        \
        GsOT_TAG* tags = table->org;                                                                \
        s32 i;                                                                                      \
                                                                                                    \
        work->shift = shift;                                                                        \
        work->table = tags;                                                                         \
        for (i = 0; i < count; i++, primitive++) {                                                  \
            gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]); \
            gte_rtpt();                                                                             \
            gte_stflg(&work->flag4);                                                                \
            if (work->flag4 & 0x80000000) {                                                         \
                continue;                                                                           \
            }                                                                                       \
            gte_nclip();                                                                            \
            gte_stopz(&work->depth);                                                                \
            if (work->depth <= 0) {                                                                 \
                continue;                                                                           \
            }                                                                                       \
            gte_stsxy3_g3(packet);                                                                  \
            gte_ldv0(&vertices[primitive->v3]);                                                     \
            gte_rtps();                                                                             \
            gte_stflg(&work->flag4);                                                                \
            if (work->flag4 & 0x80000000) {                                                         \
                continue;                                                                           \
            }                                                                                       \
            gte_stsxy(&packet->x3);                                                                 \
            gte_avsz4();                                                                            \
            gte_stotz(&work->depth);                                                                \
            gte_ldrgb(&primitive->c0);                                                              \
            gte_ldv0(&normals[primitive->n0]);                                                      \
            LIGHT();                                                                                \
            work->tag4 = &work->table[work->depth >> work->shift];                                  \
            gte_strgb(&packet->r0);                                                                 \
            gte_ldrgb(&primitive->c1);                                                              \
            gte_ldv0(&normals[primitive->n1]);                                                      \
            LIGHT();                                                                                \
            WORD(*packet) = WORD(*work->tag4) & 0xFFFFFF | 0x08000000;                              \
            gte_strgb(&packet->r1);                                                                 \
            gte_ldrgb(&primitive->c2);                                                              \
            gte_ldv0(&normals[primitive->n2]);                                                      \
            LIGHT();                                                                                \
            WORD(*work->tag4) = (u32)packet & 0xFFFFFF;                                             \
            gte_strgb(&packet->r2);                                                                 \
            gte_ldrgb(&primitive->c3);                                                              \
            gte_ldv0(&normals[primitive->n3]);                                                      \
            LIGHT();                                                                                \
            gte_strgb(&packet->r3);                                                                 \
            packet++;                                                                               \
        }                                                                                           \
        return (u8*)packet;                                                                         \
    }

GRADIENT_G4(GsTMDfastG4GL, gte_nccs)
GRADIENT_G4(GsTMDfastG4GLFG, gte_ncds)

u8* GsTMDfastG4GNL(GradientG4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets, s32 count, s32 shift, GsOT* table, u32* scratch) {
    PolygonWork* work = (PolygonWork*)scratch;
    POLY_G4* packet = (POLY_G4*)packets;
    GsOT_TAG* tags = table->org;
    s32 i;

    work->shift = shift;
    work->table = tags;
    for (i = 0; i < count; i++, primitive++) {
        gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]);
        gte_rtpt();
        WORD(packet->r0) = WORD(primitive->c0);
        gte_stflg(&work->flag4);
        if (work->flag4 & 0x80000000) {
            continue;
        }
        gte_nclip();
        WORD(packet->r1) = WORD(primitive->c1);
        gte_stopz(&work->depth);
        if (work->depth <= 0) {
            continue;
        }
        gte_stsxy3_g3(packet);
        gte_ldv0(&vertices[primitive->v3]);
        gte_rtps();
        WORD(packet->r2) = WORD(primitive->c2);
        gte_stflg(&work->flag4);
        if (work->flag4 & 0x80000000) {
            continue;
        }
        gte_stsxy(&packet->x3);
        gte_avsz4();
        WORD(packet->r3) = WORD(primitive->c3);
        gte_stotz(&work->depth);
        work->tag4 = &work->table[work->depth >> work->shift];
        WORD(*packet) = WORD(*work->tag4) & 0xFFFFFF | 0x08000000;
        WORD(*work->tag4) = (u32)packet & 0xFFFFFF;
        packet++;
    }
    return (u8*)packet;
}
