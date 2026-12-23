//! PSYQ=3.3 CC1=2.6.3
#include "heist.h"

extern SVECTOR g_MagicCircleShape[SHAPE_VERTICES];
extern SVECTOR g_MagicEndShape[SHAPE_VERTICES];
extern SVECTOR g_MagicShapeChange[SHAPE_VERTICES];

// Bends the thief from one shape to the next, then hits the targets.
void MagicUpdateShape(void) {
    MagicHeistEffect* effect;
    SVECTOR* shape;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame < 7) {
        if (effect->frame == 1) {
            effect->size = 0;
            effect->growth = 0x2AA;
            MagicSubShape(g_MagicFlyShape, g_MagicCircleShape, g_MagicShapeChange);
        }
        MagicSetShape(g_MagicFlyShape);
    } else {
        if (effect->frame == 7) {
            effect->size = 0;
            effect->growth = 0x333;
            MagicSubShape(g_MagicCircleShape, g_MagicEndShape, g_MagicShapeChange);
        }
        MagicSetShape(g_MagicCircleShape);
    }
    gteMIMefunc(g_MagicVertices, g_MagicShapeChange, SHAPE_VERTICES, effect->size);
    if (effect->frame == 20) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->size += effect->growth;
    if (effect->size > 0x1000) {
        effect->size = 0x1000;
    }
    effect->frame++;
}
