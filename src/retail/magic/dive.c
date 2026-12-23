//! PSYQ=3.3 CC1=2.6.3
#include "dive.h"

#define BURST_VERTICES 122
#define BURST_FRAMES 15

typedef struct {
    s16 slot;
    s16 pad2[7];
    s16 hit;
} MagicHitEvent;

extern SVECTOR g_MagicBurstVertices[BURST_VERTICES];
extern SVECTOR g_MagicBurstFrom[BURST_VERTICES];
extern SVECTOR g_MagicBurstTo[BURST_VERTICES];
extern SpriteAnim g_MagicDrops;
extern s16 g_MagicFlashRed;
extern s16 g_MagicFlashBlue;
extern SpriteRenderDesc g_MagicDrop;
extern SVECTOR g_MagicBurstRotation;
extern ModelRenderDesc g_MagicBurst;

void MagicDrawFlash(void) {
    MagicDiveEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashRed, 0, g_MagicFlashBlue);
    if (!g_BattlePaused) {
        if (effect->frame < 5) {
            g_MagicFlashRed += 24;
            g_MagicFlashBlue += 24;
        }
        if (effect->frame >= 5 && effect->frame < 10) {
            g_MagicFlashRed -= 24;
        }
        if (effect->frame >= 10) {
            g_MagicFlashBlue -= 24;
        }
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawDrop(void) {
    MagicDiveEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x4000, 0);
    g_MagicDrop.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDrop, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velocity.vy;
        if (++effect->frame == g_MagicDrops.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The vertex on its way from one shape to the other.
#define MORPH(axis)                                                                                                    \
    (from->axis + (to->axis - from->axis) * (effect->frame + 1) / 5)

void MagicDrawBurst(void) {
    MagicDiveEffect* effect = CURRENT_EFFECT;
    MagicDiveEffect* drop;
    SVECTOR* starts;
    SVECTOR* ends;
    SVECTOR* vertices;
    SVECTOR* from;
    SVECTOR* to;
    SVECTOR* vertex;
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    s16 angle;
    s16 i;

    RotMatrixYXZ(&g_MagicBurstRotation, &matrix);
    scale.vx = effect->velocity.vx;
    scale.vy = effect->velocity.vy;
    scale.vz = effect->velocity.vz;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = 0;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 10) {
            if (effect->frame < 5) {
                starts = g_MagicBurstFrom;
                ends = g_MagicBurstTo;
                vertices = g_MagicBurstVertices;
                for (i = 0; i < BURST_VERTICES; i++) {
                    from = starts + i;
                    to = ends + i;
                    vertex = vertices + i;
                    vertex->vx = MORPH(vx);
                    vertex->vy = MORPH(vy);
                    vertex->vz = MORPH(vz);
                }
            } else {
                effect->velocity.vy += 400;
            }
        }
        if (effect->frame >= 10) {
            effect->velocity.vx -= 400;
            effect->velocity.vz -= 400;
            effect->velocity.vy += 200;
        } else {
            drop = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
            angle = rand() % 4096;
            drop->pos.vx = effect->pos.vx + ((rsin(angle) * 1500) >> 12);
            drop->pos.vz = effect->pos.vz + ((rcos(angle) * 1500) >> 12);
            drop->pos.vy = -rand() % 1000;
            drop->velocity.vy = -400;
        }
        if (++effect->frame == BURST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            starts = g_MagicBurstFrom;
            vertices = g_MagicBurstVertices;
            for (i = 0; i < BURST_VERTICES; i++) {
                from = starts + i;
                vertex = vertices + i;
                vertex->vx = from->vx;
                vertex->vy = from->vy;
                vertex->vz = from->vz;
            }
        }
    }
}

void MagicUpdateDive(void) {
    MagicDiveEffect* effect = CURRENT_EFFECT;
    MagicDiveEffect* burst;
    MagicHitEvent* event;
    VECTOR unused[2]; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 10) {
        event = (MagicHitEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
        event->slot = effect->target;
        event->hit = effect->hit;
        effect->velocity.vy = -210;
        BattleSpawnFloatingIconAtPart(effect->target, 0x23, 0x1000);
        BattlePlaySoundAtActor(0x15A, effect->caster, 0);
    }
    if (effect->frame == 15) {
        burst = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        burst->pos.vx = g_BattleModels[effect->target].rootTrans.vx;
        burst->pos.vy = g_BattleModels[effect->target].rootTrans.vy;
        burst->pos.vz = g_BattleModels[effect->target].rootTrans.vz;
        burst->velocity.vz = burst->velocity.vy = burst->velocity.vx = 2000;
        BattleEffectRegister(MagicDrawFlash);
        BattlePlaySoundAtActor(0xFA, effect->caster, 0);
    }
    if (++effect->frame == 28) {
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleModels[effect->caster].rootTrans.vx = effect->pos.vx;
    g_BattleModels[effect->caster].rootTrans.vy = effect->pos.vy;
    g_BattleModels[effect->caster].rootTrans.vz = effect->pos.vz;
    g_BattleModels[effect->caster].rootRot.vy = effect->yaw;
}
