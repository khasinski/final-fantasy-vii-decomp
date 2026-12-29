//! PSYQ=4.0
// Polygons with a material: the brightness is raised to a power, which makes small highlights. Provenance: written
// here from the disassembly, the names are those of libgs.
#include "polygon.h"

#define MATERIAL_G3(name, SHINY, BLEND, LIGHT, LIGHT3)                                                  \
    u8* name(MaterialG3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                   \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_G3* packet = (POLY_G3*)packets;                                                            \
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
                gte_stsxy3_g3(packet);                                                                  \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldrgb(&primitive->color);                                                           \
                MATERIAL_COLOR(normals[primitive->n0], packet->r0, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n1], packet->r1, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n2], packet->r2, BLEND);                              \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x06000000;                              \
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
                gte_stsxy3_g3(packet);                                                                  \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldrgb(&primitive->color);                                                           \
                gte_ldv3(&normals[primitive->n0], &normals[primitive->n1], &normals[primitive->n2]);    \
                LIGHT3();                                                                               \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x06000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb3_g3(packet);                                                                  \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_G3(GsTMDfastG3M, IS_SHINY(2), gte_cc, gte_nccs, gte_ncct)
MATERIAL_G3(GsTMDfastG3MFG, IS_SHINY(3), gte_cdp, gte_ncds, gte_ncdt)

#define MATERIAL_TG3(name, SHINY, BLEND, LIGHT, LIGHT3)                                                 \
    u8* name(MaterialTG3* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                  \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_GT3* packet = (POLY_GT3*)packets;                                                          \
        GsOT_TAG* tags = table->org;                                                                    \
        s32 power, i, j;                                                                                \
                                                                                                        \
        work->shift = shift;                                                                            \
        work->table = tags;                                                                             \
        setPolyGT3(packet);                                                                             \
        setRGB0(packet, 0x80, 0x80, 0x80);                                                              \
        gte_ldrgb(&packet->r0);                                                                         \
        power = g_ObjectMaterial;                                                                       \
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
                gte_stsxy3_gt3(packet);                                                                 \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                MATERIAL_COLOR(normals[primitive->n0], packet->r0, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n1], packet->r1, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n2], packet->r2, BLEND);                              \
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
                gte_stsxy3_gt3(packet);                                                                 \
                gte_avsz3();                                                                            \
                gte_stotz(&work->depth);                                                                \
                gte_ldv3(&normals[primitive->n0], &normals[primitive->n1], &normals[primitive->n2]);    \
                LIGHT3();                                                                               \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x09000000;                              \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb3_gt3(packet);                                                                 \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_TG3(GsTMDfastTG3M,
             (g_ObjectLightSet == 0 && g_LightMode != 0) || (g_ObjectLightSet == 1 && g_ObjectLight == 2), gte_cc,
             gte_nccs, gte_ncct)
MATERIAL_TG3(GsTMDfastTG3MFG, IS_SHINY(3), gte_cdp, gte_ncds, gte_ncdt)

#define MATERIAL_G4(name, SHINY, BLEND, LIGHT, LIGHT3)                                                  \
    u8* name(MaterialG4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                   \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_G4* packet = (POLY_G4*)packets;                                                            \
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
                gte_stsxy3_g3(packet);                                                                  \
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
                MATERIAL_COLOR(normals[primitive->n0], packet->r0, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n1], packet->r1, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n2], packet->r2, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n3], packet->r3, BLEND);                              \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x08000000;                              \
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
                gte_stsxy3_g3(packet);                                                                  \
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
                gte_ldv3(&normals[primitive->n0], &normals[primitive->n1], &normals[primitive->n2]);    \
                LIGHT3();                                                                               \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x08000000;                              \
                gte_strgb3_g3(packet);                                                                  \
                gte_ldv0(&normals[primitive->n3]);                                                      \
                LIGHT();                                                                                \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb(&packet->r3);                                                                 \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_G4(GsTMDfastG4M, IS_SHINY(2), gte_cc, gte_nccs, gte_ncct)
MATERIAL_G4(GsTMDfastG4MFG, IS_SHINY(3), gte_cdp, gte_ncds, gte_ncdt)

#define MATERIAL_TG4(name, SHINY, BLEND, LIGHT, LIGHT3)                                                 \
    u8* name(MaterialTG4* primitive, SVECTOR* vertices, SVECTOR* normals, u8* packets,                  \
             s32 count, s32 shift, GsOT* table, u32* scratch) {                                         \
        PolygonWork* work = (PolygonWork*)scratch;                                                      \
        POLY_GT4* packet = (POLY_GT4*)packets;                                                          \
        GsOT_TAG* tags = table->org;                                                                    \
        s32 power = g_ObjectMaterial;                                                                   \
        s32 i, j;                                                                                       \
                                                                                                        \
        work->shift = shift;                                                                            \
        work->table = tags;                                                                             \
        setPolyGT4(packet);                                                                             \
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
                gte_stsxy3_gt3(packet);                                                                 \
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
                MATERIAL_COLOR(normals[primitive->n0], packet->r0, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n1], packet->r1, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n2], packet->r2, BLEND);                              \
                MATERIAL_COLOR(normals[primitive->n3], packet->r3, BLEND);                              \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x0C000000;                              \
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
                gte_stsxy3_gt3(packet);                                                                 \
                gte_ldv0(&vertices[primitive->v3]);                                                     \
                gte_rtps();                                                                             \
                gte_stflg(&work->flag3);                                                                \
                if (work->flag3 & GTE_ERROR) {                                                          \
                    continue;                                                                           \
                }                                                                                       \
                gte_stsxy(&packet->x3);                                                                 \
                gte_avsz4();                                                                            \
                WORD(packet->u3) = WORD(primitive->u3);                                                 \
                gte_stotz(&work->depth);                                                                \
                gte_ldv3(&normals[primitive->n0], &normals[primitive->n1], &normals[primitive->n2]);    \
                LIGHT3();                                                                               \
                work->tag3 = &work->table[work->depth >> work->shift];                                  \
                WORD(*packet) = WORD(*work->tag3) & 0xFFFFFF | 0x0C000000;                              \
                gte_strgb3_gt3(packet);                                                                 \
                gte_ldv0(&normals[primitive->n3]);                                                      \
                LIGHT();                                                                                \
                WORD(*work->tag3) = (u32)packet & 0xFFFFFF;                                             \
                gte_strgb(&packet->r3);                                                                 \
                packet++;                                                                               \
            }                                                                                           \
        }                                                                                               \
        return (u8*)packet;                                                                             \
    }

MATERIAL_TG4(GsTMDfastTG4M, IS_SHINY(2), gte_cc, gte_nccs, gte_ncct)
MATERIAL_TG4(GsTMDfastTG4MFG, IS_SHINY(2), gte_cdp, gte_ncds, gte_ncdt)
