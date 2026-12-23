//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

#define HAND_BONE 30

// A shard that flies along `path` and shrinks, or a flash that uses only pos and size.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR path;
    CVECTOR angle; // 256 steps per turn
    CVECTOR spin;
    s16 size;
    s16 pad1E;
} KnightShard;

extern ModelRenderDesc g_MagicShard;
extern KnightOrbitWork* g_MagicFlyingShardWork;
extern SVECTOR g_MagicShardFrom;
extern SVECTOR g_MagicShardTo;
extern SVECTOR* g_MagicShardVec;
extern ModelRenderDesc g_MagicBurst;
extern SVECTOR g_MagicKnight9Orbit;
extern KnightTrailDesc g_MagicTrail9A;
extern KnightTrailDesc g_MagicTrail9B;
extern KnightOrbitWork* g_MagicKnight9Work;

void MagicGetKnightPart(MATRIX* part, SVECTOR* pos);

void MagicDrawShard(void) {
    KnightShard* shard = (KnightShard*)CURRENT_EFFECT;
    s32 t = (shard->frame << 12) / 30;
    s32 ease;

    ease = MagicEaseZero(t, 0x1E0);
    g_MagicFlyingShardWork->v.vx = shard->angle.r << 4;
    g_MagicFlyingShardWork->v.vy = shard->angle.g << 4;
    g_MagicFlyingShardWork->v.vz = shard->angle.b << 4;
    RotMatrixYXZ(&g_MagicFlyingShardWork->v, &g_MagicFlyingShardWork->mat);
    g_MagicFlyingShardWork->mat.t[0] = shard->pos.vx + ((shard->path.vx * ease) >> 12);
    g_MagicFlyingShardWork->mat.t[1] = shard->pos.vy + ((shard->path.vy * ease) >> 12);
    g_MagicFlyingShardWork->mat.t[2] = shard->pos.vz + ((shard->path.vz * ease) >> 12);
    ease = MagicEaseZero(t, -0x1E0);
    g_MagicFlyingShardWork->scale.vx = g_MagicFlyingShardWork->scale.vy = g_MagicFlyingShardWork->scale.vz =
        (shard->size * LERP(0x1000, 0, ease)) >> 12;
    ScaleMatrix(&g_MagicFlyingShardWork->mat, &g_MagicFlyingShardWork->scale);
    CompMatrix(&g_MagicView, &g_MagicFlyingShardWork->mat, &g_MagicFlyingShardWork->mat);
    SetRotMatrix(&g_MagicFlyingShardWork->mat);
    SetTransMatrix(&g_MagicFlyingShardWork->mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShard, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++shard->frame >= 30) {
            shard->startFrame = EFFECT_DONE;
            return;
        }
        shard->angle.r += shard->spin.r;
        shard->angle.g += shard->spin.g;
        shard->angle.b += shard->spin.b;
    }
}

// Ten frames of shards.
void MagicEmitShards(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightShard* shard;
    s32 count;
    s32 length;

    if (!g_BattlePaused) {
        for (count = ((effect->frame * 0x100) & 0xFF) + 0x100; count >= 0x100; count -= 0x100) {
            shard = (KnightShard*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawShard)];
            g_MagicShardVec->vx = rand() % 8000 - 4000;
            g_MagicShardVec->vy = 0;
            g_MagicShardVec->vz = rand() % 8000 - 4000;
            shard->pos.vx = g_MagicShardFrom.vx + g_MagicShardVec->vx;
            shard->pos.vy = g_MagicShardFrom.vy;
            shard->pos.vz = g_MagicShardFrom.vz + g_MagicShardVec->vz;
            g_MagicShardVec->vx = g_MagicShardTo.vx - g_MagicShardFrom.vx;
            g_MagicShardVec->vy = g_MagicShardTo.vy - g_MagicShardFrom.vy;
            g_MagicShardVec->vz = g_MagicShardTo.vz - g_MagicShardFrom.vz;
            length = rand() % 0x400 + 0x1400;
            shard->path.vx = (g_MagicShardVec->vx * length) >> 12;
            shard->path.vy = (g_MagicShardVec->vy * length) >> 12;
            shard->path.vz = (g_MagicShardVec->vz * length) >> 12;
            *(s32*)&shard->angle = rand() & 0xFFFFFF; // all three angles at once
            shard->spin.r = rand() % 4 - 2;
            shard->spin.g = rand() % 4 - 2;
            shard->spin.b = rand() % 4 - 2;
            shard->size = rand() % 0x1000 + 0x2000;
        }
        if (++effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBurst(void) {
    KnightShard* burst = (KnightShard*)CURRENT_EFFECT;
    s32 frame = burst->frame;
    s32 scale;

    if (frame < 5) {
        scale = (burst->size * MagicEaseZero((frame << 12) / 5, 0x1FF)) >> 12;
    } else if ((frame -= 5) < 5) {
        scale = (burst->size * (0x1000 - MagicEaseZero((frame << 12) / 5, -0x1FF))) >> 12;
    } else {
        burst->startFrame = EFFECT_DONE;
        return;
    }
    MagicSetSpriteMatrix(&burst->pos, (s16)scale, -500);
    g_BattlePrim = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        burst->frame++;
    }
}

// The blow of the ninth knight: shards from the hand, then bursts around the targets.
void MagicCastKnight9(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightShard* child;
    s32 count;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            child = (KnightShard*)&g_BattleEffectSlots[BattleEffectRegister(MagicEmitShards)];
            child->pos.vx = effect->pos.vx * 2;
            child->pos.vy = effect->pos.vy * 2;
            child->pos.vz = effect->pos.vz * 2;
            child->path.vx = -child->pos.vx / 30;
            child->path.vy = -child->pos.vy / 30;
            child->path.vz = -child->pos.vz / 30;
        }
        if (effect->frame >= 30 && effect->frame < 40) {
            for (count = (((effect->frame - 30) * 0x80) & 0xFF) + 0x80; count >= 0x100; count -= 0x100) {
                child = (KnightShard*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
                child->pos.vx = rand() % 6000 - 3000;
                child->pos.vy = 0;
                child->pos.vz = rand() % 6000 - 3000;
                child->size = rand() % 0x800 + 0x800;
            }
        }
        if (effect->frame == 30) {
            MagicQueueKnightDamage();
        }
        if (effect->frame == 35) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight9(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightModel* knight = effect->knight;
    s32 frame;
    s32 t;
    s32 ease;
    s32 angle;
    s32 radius;

    if (effect->frame != 0) {
        MagicDrawKnight(knight);
    } else {
        MagicSpawnSwordTrail(knight, 95, &g_MagicTrail9A);
        MagicSpawnSwordTrail(knight, 95, &g_MagicTrail9B);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 71) {
            MagicGetKnightPart(
                &knight->bones[HAND_BONE].m, &g_BattleEffectSlots[BattleEffectRegister(MagicCastKnight9)].pos
            );
        }
        frame = effect->frame;
        if (frame < 40) {
            if (frame == 0) {
                knight->aim = KNIGHT_AIM_POINT;
                knight->rot.vx = 0;
                knight->rot.vy = 0;
                knight->rot.vz = 20000;
            }
            t = (frame << 12) / 40;
            ease = MagicEaseZero(t, -0x3D0);
            angle = LERP(0x300, 0x680, ease);
            radius = LERP(5000, 12000, ease);
            ease = MagicEaseZero(t, -0x1FF);
            knight->scale = LERP(8, 0x1000, ease);
            knight->fade = 0x1000 - ease;
        } else if ((frame -= 40) < 40) {
            if (frame == 0) {
                knight->scale = 0x1000;
                knight->fade = 0;
            }
            angle = 0x680;
            radius = 12000;
        } else if ((frame -= 40) < 15) {
            t = (frame << 12) / 15;
            ease = MagicEaseZero(t, 0x2FF);
            angle = 0x680;
            radius = LERP(12000, 20000, ease);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        RotMatrixYXZ(&g_MagicKnight9Orbit, &g_MagicKnight9Work->mat);
        g_MagicKnight9Work->v.vx = (rcos(angle) * radius) >> 12;
        g_MagicKnight9Work->v.vy = (rsin(angle) * radius) >> 12;
        g_MagicKnight9Work->v.vz = 0;
        g_MagicKnight9Work->scale.vx = g_MagicKnight9Work->scale.vz = 0x1000;
        g_MagicKnight9Work->scale.vy = 0x800;
        ScaleMatrix(&g_MagicKnight9Work->mat, &g_MagicKnight9Work->scale);
        ApplyMatrixSV(&g_MagicKnight9Work->mat, &g_MagicKnight9Work->v, &g_MagicKnight9Work->v);
        knight->pos.vx = g_MagicKnight9Work->v.vx;
        knight->pos.vy = g_MagicKnight9Work->v.vy;
        knight->pos.vz = g_MagicKnight9Work->v.vz + 20000;
        if (knight->pos.vz > 20000) {
            knight->tilt.vz = 0x800;
        } else {
            knight->tilt.vz = 0;
        }
        MagicStepKnightSkeleton(knight);
        effect->frame++;
    }
}
