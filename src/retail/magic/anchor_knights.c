//! PSYQ=3.3 CC1=2.6.3

#include "camera.h"

// Partial view of the 0xBD4-byte record. Only the stride and part base
// are known. The array spans the available space, including any tail data.
typedef struct {
    SVECTOR pos;
    BattleModelSub parts[58];
    u8 pad[4];
} MagicKnightModel;

extern MagicKnightModel g_MagicKnights[];
void MagicGetKnightPart(MATRIX* part, SVECTOR* pos);

void MagicGetCameraAnchor(s32 actor, s32 part, MATRIX* scene, SVECTOR* pos) {
    MATRIX unused;

    if (part != -1) {
        MagicGetKnightPart(&g_MagicKnights[actor].parts[part].m, pos);
    } else {
        pos->vx = g_MagicKnights[actor].pos.vx;
        pos->vy = g_MagicKnights[actor].pos.vy;
        pos->vz = g_MagicKnights[actor].pos.vz;
    }
}
