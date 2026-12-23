//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Dragon Dive: the caster comes down on one target after another. Where he hits, a burst swells and sparks rise from it
// while the screen flashes in purple.
#define HIT_COUNT 6
#define ATTACK_FRAMES 240
#define JUMP_SOUND_FRAME 54
#define DIVE_DISTANCE 3500 // from the target to where the dive begins, besides its radius

// Of one dive
#define DIVE_FRAMES 28
#define HIT_FRAME 10
#define BURST_FRAME 15

#define BURST_VERTICES 122
#define BURST_FRAMES 15
#define BURST_SWELL_FRAMES 5 // from one shape to the other; then it grows upwards
#define BURST_SHRINK_FRAME 10
#define BURST_RADIUS 1500

#define FLASH_FRAMES 15 // a third each: brighter, only the red goes, the blue goes too
#define FLASH_STEP 24

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the burst: its scale
    s16 yaw;
    s16 pad16[2];
    s16 hit;
    s16 target;
    s16 caster;
} MagicDiveEffect;

extern MagicDiveEffect g_BattleEffectSlots[];

extern SVECTOR g_MagicBurstVertices[BURST_VERTICES];
extern SVECTOR g_MagicBurstFrom[BURST_VERTICES];
extern SVECTOR g_MagicBurstTo[BURST_VERTICES];
extern SpriteAnim g_MagicDrops;
extern s16 g_MagicFlashRed;
extern s16 g_MagicFlashBlue;
extern SpriteRenderDesc g_MagicDrop;
extern SVECTOR g_MagicBurstRotation;
extern ModelRenderDesc g_MagicBurst;

extern s16 g_MagicHits;
extern s16 g_MagicHitFrames[HIT_COUNT];
extern u8 g_BattleTargetSlots[];
extern u_long g_MagicTexture[];

void MagicDrawFlash(void) {
    MagicDiveEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashRed, 0, g_MagicFlashBlue);
    if (!g_BattlePaused) {
        if (effect->frame < FLASH_FRAMES / 3) {
            g_MagicFlashRed += FLASH_STEP;
            g_MagicFlashBlue += FLASH_STEP;
        }
        if (effect->frame >= FLASH_FRAMES / 3 && effect->frame < FLASH_FRAMES / 3 * 2) {
            g_MagicFlashRed -= FLASH_STEP;
        }
        if (effect->frame >= FLASH_FRAMES / 3 * 2) {
            g_MagicFlashBlue -= FLASH_STEP;
        }
        if (++effect->frame == FLASH_FRAMES) {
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
    (from->axis + (to->axis - from->axis) * (effect->frame + 1) / BURST_SWELL_FRAMES)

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
        if (effect->frame < BURST_SHRINK_FRAME) {
            if (effect->frame < BURST_SWELL_FRAMES) {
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
        if (effect->frame >= BURST_SHRINK_FRAME) {
            effect->velocity.vx -= 400;
            effect->velocity.vz -= 400;
            effect->velocity.vy += 200;
        } else {
            drop = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
            angle = rand() % 4096;
            drop->pos.vx = effect->pos.vx + ((rsin(angle) * BURST_RADIUS) >> 12);
            drop->pos.vz = effect->pos.vz + ((rcos(angle) * BURST_RADIUS) >> 12);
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
    TargetSequenceEvent* event;
    VECTOR unused[2]; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == HIT_FRAME) {
        event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
        event->target = effect->target;
        event->hit = effect->hit;
        effect->velocity.vy = -210;
        BattleSpawnFloatingIconAtPart(effect->target, 0x23, 0x1000);
        BattlePlaySoundAtActor(0x15A, effect->caster, 0);
    }
    if (effect->frame == BURST_FRAME) {
        burst = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        burst->pos.vx = g_BattleModels[effect->target].rootTrans.vx;
        burst->pos.vy = g_BattleModels[effect->target].rootTrans.vy;
        burst->pos.vz = g_BattleModels[effect->target].rootTrans.vz;
        burst->velocity.vz = burst->velocity.vy = burst->velocity.vx = 2000;
        BattleEffectRegister(MagicDrawFlash);
        BattlePlaySoundAtActor(0xFA, effect->caster, 0);
    }
    if (++effect->frame == DIVE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleModels[effect->caster].rootTrans.vx = effect->pos.vx;
    g_BattleModels[effect->caster].rootTrans.vy = effect->pos.vy;
    g_BattleModels[effect->caster].rootTrans.vz = effect->pos.vz;
    g_BattleModels[effect->caster].rootRot.vy = effect->yaw;
}

// Sends the caster down on one target after another, and puts it back at the end.
void MagicUpdateDives(void) {
    MagicDiveEffect* effect = CURRENT_EFFECT;
    MagicDiveEffect* dive;
    SVECTOR pos;
    SVECTOR unused[3]; // the original reserves this space
    SVECTOR* root;
    s32 hit;
    s32 target;
    s16 angle;
    s16 distance;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == JUMP_SOUND_FRAME) {
        BattlePlaySoundAtActor(0x30, effect->caster, 0);
    }
    if (g_MagicHits < HIT_COUNT && effect->frame == g_MagicHitFrames[g_MagicHits]) {
        dive = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDive)];
        dive->caster = effect->caster;
        hit = g_MagicHits;
        target = g_BattleTargetSlots[hit];
        dive->hit = hit;
        dive->target = target;
        root = &g_BattleModels->rootTrans; // of the first model, the target is added below
        // Runs once: the original stores the target of the dive before it computes the offset of the model, and without
        // the block the compiler puts that store after it.
        do {
            root = (SVECTOR*)((u8*)root + target * sizeof(BattleModel));
            pos.vx = root->vx;
            pos.vy = root->vy;
            pos.vz = root->vz;
            dive->yaw = angle = ratan2(pos.vx - effect->pos.vx, pos.vz - effect->pos.vz) + 0x800;
            distance = g_BattleModels[target].collisionRadius + DIVE_DISTANCE;
            pos.vx += (rsin(angle) * distance) >> 12;
            dive->pos.vx = pos.vx;
            dive->pos.vy = 0;
            pos.vz += (rcos(angle) * distance) >> 12;
            dive->pos.vz = pos.vz;
            g_MagicHits++;
        } while (0);
    }
    if (++effect->frame == ATTACK_FRAMES) {
        g_BattleModels[effect->caster].rootTrans.vx = effect->pos.vx;
        g_BattleModels[effect->caster].rootTrans.vy = effect->pos.vy;
        g_BattleModels[effect->caster].rootTrans.vz = effect->pos.vz;
        g_BattleModels[effect->caster].rootRot.vy = effect->yaw;
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicDiveEffect* effect;
    SVECTOR* pos;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDives)];
    effect->caster = caster;
    effect->yaw = g_BattleModels[caster].rootRot.vy;
    pos = &g_BattleModels[caster].rootTrans;
    effect->pos.vx = pos->vx;
    effect->pos.vy = pos->vy;
    effect->pos.vz = pos->vz;
}
