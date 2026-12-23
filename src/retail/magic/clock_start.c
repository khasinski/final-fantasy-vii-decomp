//! PSYQ=3.3 CC1=2.6.3

#include "clock.h"

s32 BattleEffectRegister(void (*callback)(void));
void MagicDrawClockFace(void);
void MagicDrawClockRim(void);
void MagicDrawClockHand(void);

// Put a clock sized to the target in front of it: the face, and a rim and a hand on
// either side.
void MagicAttachTarget(s32 target, s32 caster) {
    MagicClockEffect* face;
    MagicClockEffect* part;
    s32 radius;
    s16 size;
    s16 rimSize;
    s32 rimOffset;
    s32 handOffset;

    face = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockFace)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &face->pos);
    face->angle = 0;
    face->heading = g_BattleModels[target].rootRot.vy;
    radius = g_BattleModels[target].collisionRadius + 256;
    if (radius > 1900) {
        radius = 1900;
    }
    face->distance = radius;
    if (radius > 1266) {
        radius = 1266;
    }
    size = radius * 4096 / 1000;
    face->scale = 0;
    face->growth = face->shrink = size;
    face->growth /= 4;
    face->shrink /= 10;
    face->target = target;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockRim)];
    part->pos = face->pos;
    part->angle = 0;
    part->heading = face->heading;
    rimOffset = radius / 5;
    part->approach = rimOffset;
    part->distance = face->distance + rimOffset;
    part->approach /= 10;
    part->scale = 0;
    rimSize = radius * 4096 / 1120;
    part->growth = part->shrink = rimSize;
    part->growth /= 8;
    part->shrink /= 10;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockHand)];
    part->pos = face->pos;
    part->angle = 2048;
    part->heading = face->heading;
    handOffset = radius * 264 / 1000;
    part->approach = handOffset;
    part->distance = face->distance + handOffset;
    part->approach /= 10;
    part->scale = part->shrink = size;
    part->growth = size / 8;
    part->scale <<= 1;
    part->maxScale = part->scale;
    part->shrink /= 10;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockRim)];
    part->pos = face->pos;
    part->angle = 0;
    part->heading = face->heading;
    part->approach = rimOffset;
    part->distance = face->distance - rimOffset;
    part->approach /= 10;
    part->scale = 0;
    part->growth = part->shrink = rimSize;
    part->growth /= 8;
    part->shrink /= 10;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockHand)];
    part->pos = face->pos;
    part->angle = 2048;
    part->heading = face->heading;
    part->approach = handOffset;
    part->distance = face->distance - handOffset;
    part->approach /= 10;
    part->scale = part->shrink = size;
    part->growth = size / 8;
    part->scale <<= 1;
    part->maxScale = part->scale;
    part->shrink /= 10;
}
