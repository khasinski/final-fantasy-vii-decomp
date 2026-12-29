//! PSYQ=4.0
// Polygons with a material: the brightness is raised to a power, which makes small highlights. Provenance: written
// here from the disassembly, the names are those of libgs.
#include "polygon.h"

#define MATERIAL_F3(name, SHINY, BLEND, LIGHT)                                                          \
    u8* name(MaterialF3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                   \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_F3* packet = (POLY_F3*)packets;                                                            \
        GsOT_TAG* tags = table->org;                                                                    \
        s32 power = g_ObjectMaterial;                                                                   \
        s32 i, j;                                                                                       \
                                                                                                        \
        work->shift = shift;                                                                            \
        work->table = tags;                                                                             \
        if (SHINY) {                                                                                    \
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
                gte_stsxy3_f3(packet);                                                                  \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldrgb(&primitive->color);                                                           \
                MATERIAL_COLOR(normals[primitive->normal], packet->r0, BLEND);                          \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x04000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                packet++;                                                                               \
            }                                                                                           \
        } else {                                                                                        \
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
                gte_stsxy3_f3(packet);                                                                  \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldrgb(&primitive->color);                                                           \
                gte_ldv0(&normals[primitive->normal]);                                                  \
                LIGHT();                                                                                \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x04000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb(&packet->r0);                                                                 \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_F3(GsTMDfastF3M, IS_SHINY(2), gte_cc, gte_nccs)
MATERIAL_F3(GsTMDfastF3MFG, IS_SHINY(3), gte_cdp, gte_ncds)

#define MATERIAL_TF3(name, SHINY, BLEND, LIGHT)                                                         \
    u8* name(MaterialTF3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                  \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_FT3* packet = (POLY_FT3*)packets;                                                          \
        GsOT_TAG* tags = table->org;                                                                    \
        s32 power = g_ObjectMaterial;                                                                   \
        s32 i, j;                                                                                       \
                                                                                                        \
        work->shift = shift;                                                                            \
        work->table = tags;                                                                             \
        setPolyFT3(packet);                                                                             \
        setRGB0(packet, 0x80, 0x80, 0x80);                                                              \
        gte_ldrgb(&packet->r0);                                                                         \
        if (SHINY) {                                                                                    \
            for (i = 0; i < count; i++, primitive++) {                                                  \
                gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]); \
                gte_rtpt();                                                                             \
                WORD(packet->u0) = WORD(primitive->u0);                                                 \
                WORD(packet->u1) = WORD(primitive->u1);                                                 \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_nclip();                                                                            \
                WORD(packet->u2) = WORD(primitive->u2);                                                 \
                gte_stopz(&work->depth);                                                                \
                if (work->depth <= 0) {                                                                 \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy3_ft3(packet);                                                                 \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                MATERIAL_COLOR(normals[primitive->normal], packet->r0, BLEND);                          \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x07000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                packet++;                                                                               \
            }                                                                                           \
        } else {                                                                                        \
            for (i = 0; i < count; i++, primitive++) {                                                  \
                gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]); \
                gte_rtpt();                                                                             \
                WORD(packet->u0) = WORD(primitive->u0);                                                 \
                WORD(packet->u1) = WORD(primitive->u1);                                                 \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_nclip();                                                                            \
                WORD(packet->u2) = WORD(primitive->u2);                                                 \
                gte_stopz(&work->depth);                                                                \
                if (work->depth <= 0) {                                                                 \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy3_ft3(packet);                                                                 \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldv0(&normals[primitive->normal]);                                                  \
                LIGHT();                                                                                \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x07000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb(&packet->r0);                                                                 \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_TF3(GsTMDfastTF3M, IS_SHINY(2), gte_cc, gte_nccs)
MATERIAL_TF3(GsTMDfastTF3MFG, IS_SHINY(3), gte_cdp, gte_ncds)

#define MATERIAL_F4(name, SHINY, BLEND, LIGHT)                                                          \
    u8* name(MaterialF4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                   \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_F4* packet = (POLY_F4*)packets;                                                            \
        GsOT_TAG* tags = table->org;                                                                    \
        s32 power = g_ObjectMaterial;                                                                   \
        s32 i, j;                                                                                       \
                                                                                                        \
        work->shift = shift;                                                                            \
        work->table = tags;                                                                             \
        if (SHINY) {                                                                                    \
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
                gte_stsxy3_f3(packet);                                                                  \
                gte_ldv0(&vertices[primitive->v3]);                                                     \
                gte_rtps();                                                                             \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy(&packet->x3);                                                                 \
                gte_avsz4();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldrgb(&primitive->color);                                                           \
                MATERIAL_COLOR(normals[primitive->normal], packet->r0, BLEND);                          \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x05000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                packet++;                                                                               \
            }                                                                                           \
        } else {                                                                                        \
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
                gte_stsxy3_f3(packet);                                                                  \
                gte_ldv0(&vertices[primitive->v3]);                                                     \
                gte_rtps();                                                                             \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy(&packet->x3);                                                                 \
                gte_avsz4();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldrgb(&primitive->color);                                                           \
                gte_ldv0(&normals[primitive->normal]);                                                  \
                LIGHT();                                                                                \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x05000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb(&packet->r0);                                                                 \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_F4(GsTMDfastF4M, IS_SHINY(2), gte_cc, gte_nccs)
MATERIAL_F4(GsTMDfastF4MFG, IS_SHINY(3), gte_cdp, gte_ncds)

#define MATERIAL_TF4(name, SHINY, BLEND, LIGHT)                                                         \
    u8* name(MaterialTF4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                  \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_FT4* packet = (POLY_FT4*)packets;                                                          \
        GsOT_TAG* tags = table->org;                                                                    \
        s32 power = g_ObjectMaterial;                                                                   \
        s32 i, j;                                                                                       \
                                                                                                        \
        work->shift = shift;                                                                            \
        work->table = tags;                                                                             \
        setPolyFT4(packet);                                                                             \
        setRGB0(packet, 0x80, 0x80, 0x80);                                                              \
        gte_ldrgb(&packet->r0);                                                                         \
        if (SHINY) {                                                                                    \
            for (i = 0; i < count; i++, primitive++) {                                                  \
                gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]); \
                gte_rtpt();                                                                             \
                WORD(packet->u0) = WORD(primitive->u0);                                                 \
                WORD(packet->u1) = WORD(primitive->u1);                                                 \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_nclip();                                                                            \
                WORD(packet->u2) = WORD(primitive->u2);                                                 \
                gte_stopz(&work->depth);                                                                \
                if (work->depth <= 0) {                                                                 \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy3_ft3(packet);                                                                 \
                gte_ldv0(&vertices[primitive->v3]);                                                     \
                gte_rtps();                                                                             \
                WORD(packet->u3) = WORD(primitive->u3);                                                 \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy(&packet->x3);                                                                 \
                gte_avsz4();                                                                            \
                gte_stotz(&work->depth);                                                                \
                MATERIAL_COLOR(normals[primitive->normal], packet->r0, BLEND);                          \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x09000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                packet++;                                                                               \
            }                                                                                           \
        } else {                                                                                        \
            for (i = 0; i < count; i++, primitive++) {                                                  \
                gte_ldv3(&vertices[primitive->v0], &vertices[primitive->v1], &vertices[primitive->v2]); \
                gte_rtpt();                                                                             \
                WORD(packet->u0) = WORD(primitive->u0);                                                 \
                WORD(packet->u1) = WORD(primitive->u1);                                                 \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_nclip();                                                                            \
                WORD(packet->u2) = WORD(primitive->u2);                                                 \
                gte_stopz(&work->depth);                                                                \
                if (work->depth <= 0) {                                                                 \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy3_ft3(packet);                                                                 \
                gte_ldv0(&vertices[primitive->v3]);                                                     \
                gte_rtps();                                                                             \
                WORD(packet->u3) = WORD(primitive->u3);                                                 \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy(&packet->x3);                                                                 \
                gte_avsz4();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldv0(&normals[primitive->normal]);                                                  \
                LIGHT();                                                                                \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x09000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb(&packet->r0);                                                                 \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_TF4(GsTMDfastTF4M, IS_SHINY(2), gte_cc, gte_nccs)
MATERIAL_TF4(GsTMDfastTF4MFG, IS_SHINY(3), gte_cdp, gte_ncds)
