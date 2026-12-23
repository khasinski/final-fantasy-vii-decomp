//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

#define HAND_BONE 30
#define STAR_COUNT 16

typedef struct {
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR spread;
    MATRIX mat;
} KnightSparkWork;

extern SVECTOR g_MagicSpinRingPos[4];
extern SpriteRenderDesc g_MagicStar;
extern KnightOrbitWork* g_MagicStarWork;
extern KnightSparkWork* g_MagicHandSparkWork;
extern KnightTrailDesc g_MagicTrail3A;
extern KnightTrailDesc g_MagicTrail3B;
extern KnightTurnWork* g_MagicKnight3Work;
extern s32 g_MagicKnight3Radius;
extern s32 g_MagicKnight3Angle;
extern KnightModel g_MagicKnightModels[2];

void MagicDrawSparkle(void);
void MagicDrawSpinRing(void);

// Sixteen stars on a growing circle. Their distance from the middle of the scene is stretched four times.
void MagicDrawStarCircle(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    MATRIX* m;
    s32 radius;
    s32 i;

    radius = LERP(0, 5000, MagicEaseZero((effect->frame << 12) / 15, 0x3FF));
    g_MagicStar.frameIndex = effect->frame;
    RotMatrixYXZ(&effect->rot, &g_MagicStarWork->mat);
    for (i = 0; i < STAR_COUNT; i++) {
        g_MagicStarWork->v.vx = (radius * rsin(i << 8)) >> 12;
        g_MagicStarWork->v.vy = 0;
        g_MagicStarWork->v.vz = (radius * rcos(i << 8)) >> 12;
        ApplyMatrixSV(&g_MagicStarWork->mat, &g_MagicStarWork->v, &g_MagicStarWork->v);
        m = MagicSetSpriteMatrix(&g_MagicStarWork->v, 0x2000, 0);
        // Stars in front of the middle and behind it have a factor each, but both are 4: the compiler joined the
        // two branches and only left the second load of the depth.
        if (m->t[2] < g_MagicView.t[2]) {
            m->t[2] = LERP(g_MagicView.t[2], m->t[2], 0x4000);
        } else {
            m->t[2] = LERP(g_MagicView.t[2], m->t[2], 0x4000);
        }
        if (m->t[2] > 0 && m->t[2] < 0x8000) {
            SetTransMatrix(m);
            g_BattlePrim = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_BattlePrim);
        }
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Sparks fly from the hand of the knight, then rings and star circles open.
void MagicCastKnight3(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        if (effect->frame >= 0 && effect->frame < 5) {
            BattleComputeRelativeMatrix(
                &g_MagicView, &g_MagicKnightModels[0].bones[HAND_BONE].m, &g_MagicHandSparkWork->mat
            );
            g_MagicHandSparkWork->pos.vx = g_MagicHandSparkWork->pos.vy = 0;
            g_MagicHandSparkWork->pos.vz = g_MagicKnightModels[0].boneLens[HAND_BONE];
            ApplyMatrixSV(&g_MagicHandSparkWork->mat, &g_MagicHandSparkWork->pos, &g_MagicHandSparkWork->pos);
            g_MagicHandSparkWork->pos.vx += g_MagicHandSparkWork->mat.t[0];
            g_MagicHandSparkWork->pos.vy += g_MagicHandSparkWork->mat.t[1];
            g_MagicHandSparkWork->pos.vz += g_MagicHandSparkWork->mat.t[2];
            g_MagicHandSparkWork->velocity.vx = -g_MagicHandSparkWork->pos.vx / 16;
            g_MagicHandSparkWork->velocity.vy = -g_MagicHandSparkWork->pos.vy / 16;
            g_MagicHandSparkWork->velocity.vz = -g_MagicHandSparkWork->pos.vz / 16;
            for (i = 0; i < 5; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
                child->pos = g_MagicHandSparkWork->pos;
                g_MagicHandSparkWork->spread.vx = rand() % 64 - 32;
                g_MagicHandSparkWork->spread.vy = rand() % 64 - 32;
                g_MagicHandSparkWork->spread.vz = rand() % 64 - 32;
                RotMatrixYXZ(&g_MagicHandSparkWork->spread, &g_MagicHandSparkWork->mat);
                ApplyMatrixSV(&g_MagicHandSparkWork->mat, &g_MagicHandSparkWork->velocity, &child->rot);
            }
        }
        if (effect->frame >= 15 && effect->frame < 27) {
            if ((effect->frame - 15) % 3 == 0) {
                i = (effect->frame - 15) / 3;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpinRing)];
                child->pos.vx = g_MagicSpinRingPos[i].vx;
                child->pos.vy = g_MagicSpinRingPos[i].vy;
                child->pos.vz = g_MagicSpinRingPos[i].vz;
                child->rot.vx = rand() & 0xFFF;
                child->rot.vy = rand() & 0xFFF;
                child->rot.vz = rand() & 0xFFF;
            }
        }
        if (effect->frame == 15 || effect->frame == 20 || effect->frame == 25) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStarCircle)];
            child->rot.vx = 0x200;
            child->rot.vy = 0x400;
            child->rot.vz = rand() % 512 - 256;
        }
        if (effect->frame == 20) {
            MagicQueueKnightDamage();
        }
        if (effect->frame == 25) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight3(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightModel* knight = effect->knight;
    s32 frame;
    s32 t;
    s32 ease;

    if (effect->frame != 0) {
        MagicDrawKnight(knight);
    } else {
        MagicSpawnSwordTrail(knight, 68, &g_MagicTrail3A);
        MagicSpawnSwordTrail(knight, 68, &g_MagicTrail3B);
        knight->flags |= KNIGHT_IN_VIEW;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 26) {
            BattleEffectRegister(MagicCastKnight3);
        }
        frame = effect->frame;
        if (frame < 15) {
            if (frame == 0) {
                knight->aim = KNIGHT_AIM_POINT;
                knight->rot.vx = 0;
                knight->rot.vy = -500;
                knight->rot.vz = 15000;
                knight->tilt.vy = -0x300;
            }
            t = MagicEaseZero((frame << 12) / 15, 0x1FF);
            g_MagicKnight3Radius = LERP(8000, 6000, t);
            g_MagicKnight3Angle = LERP(0x300, 0x380, t);
            knight->scale = t;
            knight->fade = 0x1000 - t;
        } else if ((frame -= 15) < 28) {
            if (frame == 0) {
                knight->scale = 0x1000;
                knight->fade = 0;
            }
            g_MagicKnight3Angle = 0x380;
            g_MagicKnight3Radius = 6000;
        } else if ((frame -= 28) < 25) {
            if (frame == 0) {
                knight->aim = KNIGHT_AIM_DIRECTION;
                knight->rot.vx = 0 - knight->pos.vx;
                knight->rot.vy = -500 - knight->pos.vy;
                knight->rot.vz = 15000 - knight->pos.vz;
            }
            t = (frame << 12) / 25;
            ease = MagicEaseZero(t, -0x3C0);
            g_MagicKnight3Angle = LERP(0x380, 0x600, ease);
            g_MagicKnight3Radius = LERP(6000, 10000, ease);
            knight->tilt.vy = LERP(-0x400, 0, ease);
            ease = MagicEaseZero(t, -0x4FF);
            knight->scale = LERP(0x1000, 0, ease);
            knight->fade = ease;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicKnight3Work->v.vx = -0x380;
        g_MagicKnight3Work->v.vy = 0x400;
        g_MagicKnight3Work->v.vz = -0x400;
        RotMatrixYXZ(&g_MagicKnight3Work->v, &g_MagicKnight3Work->mat);
        g_MagicKnight3Work->v.vx = (rcos(g_MagicKnight3Angle) * g_MagicKnight3Radius) >> 12;
        g_MagicKnight3Work->v.vy = (rsin(g_MagicKnight3Angle) * g_MagicKnight3Radius) >> 12;
        g_MagicKnight3Work->v.vz = 0;
        ApplyMatrixSV(&g_MagicKnight3Work->mat, &g_MagicKnight3Work->v, &g_MagicKnight3Work->v);
        knight->pos.vx = g_MagicKnight3Work->v.vx;
        knight->pos.vy = g_MagicKnight3Work->v.vy - 500;
        knight->pos.vz = g_MagicKnight3Work->v.vz + 15000;
        MagicStepKnightModel(knight);
        effect->frame++;
    }
}
