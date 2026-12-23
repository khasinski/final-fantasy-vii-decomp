//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Vahamut2RimData {
    u8 pad[392];
    SVECTOR verts[24];
} Vahamut2RimData;

extern Vahamut2RimData g_MagicVahamut2RimData;

void MagicVahamut2RimPoint(SVECTOR* out) {
    s32 i = rand() % 24;
    SVECTOR* p0 = &g_MagicVahamut2RimData.verts[i];
    SVECTOR* p1 = &g_MagicVahamut2RimData.verts[(i + 1) % 24];
    s32 t = rand() & 0xFFF;
    s32 inv = 0x1000 - t;

    out->vx = (p0->vx * t + p1->vx * inv) >> 12;
    out->vy = (p0->vy * t + p1->vy * inv) >> 12;
    out->vz = (p0->vz * t + p1->vz * inv) >> 12;
}
