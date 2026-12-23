//! PSYQ=3.3 CC1=2.6.3
#include "lv4jibak.h"

extern SpriteRenderDesc g_MagicSpark;

void MagicDrawSpark(void) {
    MagicArcEffect* effect = CURRENT_EFFECT;

    g_MagicSpark.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->radius, -(effect->radius >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdateArc(void) {
    MagicArcEffect* effect = CURRENT_EFFECT;
    MagicArcEffect* child;
    MagicArc* arc = &g_MagicArcs[effect->arc];
    ArcWork* work = ARC_WORK;
    s32 radius;
    s32 scale;
    s32 color;
    s32 i;

    switch (effect->state) {
    case ARC_FADE_IN:
        arc->first = 0;
        color = effect->frame * 0x60606;
        if (effect->frame >= 7) {
            effect->state = ARC_HOLD;
        }
        break;
    case ARC_HOLD:
        color = 0x303030;
        arc->first = 0;
        if (effect->frame >= 11) {
            effect->state = ARC_SHRINK;
        }
        break;
    case ARC_SHRINK:
        color = 0x303030;
        arc->first = effect->frame - 11;
        if (arc->count == arc->first) {
            effect->state = ARC_SPARK;
            effect->timer = effect->frame + 4;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xFA);
        }
        break;
    case ARC_SPARK:
        if (!g_BattlePaused) {
            radius = effect->radius;
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                child->pos = effect->pos;
                child->pos.vx += rand() % (radius * 2) - radius;
                child->pos.vy += rand() % (radius * 2) - radius;
                child->pos.vz += rand() % (radius * 2) - radius;
                scale = rand() % 0x1000 + 0x800;
                child->radius = (effect->size * scale) >> 12;
            }
        }
        if (effect->frame >= effect->timer) {
            effect->state = ARC_WAIT;
            effect->timer += 5;
        }
        break;
    case ARC_WAIT:
        if (effect->frame >= effect->timer) {
            effect->state = ARC_HIT;
        }
        break;
    case ARC_HIT:
        if (!g_BattlePaused) {
            BattleQueueTargetImpact(effect->target);
            effect->state = ARC_END;
            effect->timer += 8;
        }
        break;
    case ARC_END:
        if (effect->frame >= effect->timer) {
            effect->startFrame = EFFECT_DONE;
        }
        break;
    }
    if (arc->count != arc->first) {
        MagicDrawArc(work, arc, color);
        if (effect->state == ARC_SHRINK) {
            MagicDrawArcSpikes(work, arc);
        }
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
