//! PSYQ=3.3 CC1=2.6.3

#include "clock.h"

#define FACE_MODEL_RADIUS 1000
#define RIM_MODEL_RADIUS 1120
#define SHRINK_FRAMES (CLOCK_FRAMES - CLOCK_STRIKE_FRAME)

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
    BattleGetPartPosition(target, FIRST_BONE(target), &face->pos);
    face->angle = 0;
    face->heading = g_BattleModels[target].rootRot.vy;
    radius = g_BattleModels[target].collisionRadius + 256;
    if (radius > MAX_UNIT_RADIUS) {
        radius = MAX_UNIT_RADIUS;
    }
    face->distance = radius;
    if (radius > MAX_UNIT_RADIUS_SMALL) {
        radius = MAX_UNIT_RADIUS_SMALL;
    }
    size = radius * 4096 / FACE_MODEL_RADIUS;
    face->scale = 0;
    face->growth = face->shrink = size;
    face->growth /= FACE_GROWTH_FRAMES;
    face->shrink /= SHRINK_FRAMES;
    face->target = target;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockRim)];
    part->pos = face->pos;
    part->angle = 0;
    part->heading = face->heading;
    rimOffset = radius / 5;
    part->approach = rimOffset;
    part->distance = face->distance + rimOffset;
    part->approach /= SHRINK_FRAMES;
    part->scale = 0;
    rimSize = radius * 4096 / RIM_MODEL_RADIUS;
    part->growth = part->shrink = rimSize;
    part->growth /= RIM_GROWTH_FRAMES;
    part->shrink /= SHRINK_FRAMES;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockHand)];
    part->pos = face->pos;
    part->angle = 2048;
    part->heading = face->heading;
    handOffset = radius * 264 / 1000;
    part->approach = handOffset;
    part->distance = face->distance + handOffset;
    part->approach /= SHRINK_FRAMES;
    part->scale = part->shrink = size;
    part->growth = size / HAND_SWEEP_FRAMES;
    part->scale <<= 1;
    part->maxScale = part->scale;
    part->shrink /= SHRINK_FRAMES;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockRim)];
    part->pos = face->pos;
    part->angle = 0;
    part->heading = face->heading;
    part->approach = rimOffset;
    part->distance = face->distance - rimOffset;
    part->approach /= SHRINK_FRAMES;
    part->scale = 0;
    part->growth = part->shrink = rimSize;
    part->growth /= RIM_GROWTH_FRAMES;
    part->shrink /= SHRINK_FRAMES;

    part = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockHand)];
    part->pos = face->pos;
    part->angle = 2048;
    part->heading = face->heading;
    part->approach = handOffset;
    part->distance = face->distance - handOffset;
    part->approach /= SHRINK_FRAMES;
    part->scale = part->shrink = size;
    part->growth = size / HAND_SWEEP_FRAMES;
    part->scale <<= 1;
    part->maxScale = part->scale;
    part->shrink /= SHRINK_FRAMES;
}
