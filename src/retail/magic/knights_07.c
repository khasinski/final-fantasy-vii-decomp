//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

typedef struct {
    VECTOR scale;
    MATRIX mat;
} KnightScaleWork;

extern ModelRenderDesc g_MagicCastFlash;
extern SVECTOR g_MagicCastFlashPos;
extern ModelRenderDesc g_MagicCastRing;
extern KnightScaleWork* g_MagicCastRingWork;
extern SVECTOR g_MagicKnight7Orbit;
extern KnightTrailDesc g_MagicTrail7A;
extern KnightTrailDesc g_MagicTrail7B;
extern KnightOrbitWork* g_MagicKnight7Work;

void MagicDrawCastFlash(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 ease;
    s16 scale;

    if (frame < 10) {
        ease = MagicEaseCamera((frame << 12) / 10, 0x1FF);
        scale = LERP(0x3000, 0x100, ease);
    } else if ((frame -= 10) < 10) {
        ease = MagicEaseCamera((frame << 12) / 10, 0);
        scale = LERP(0x100, 0, ease);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    MagicSetSpriteMatrix(&g_MagicCastFlashPos, scale, -1000);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCastFlash, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawCastRing(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame >= 10) {
        frame -= 10;
        if (frame < 10) {
            if (frame == 0) {
                g_MagicCastRing.flags |= 8;
            }
            g_MagicCastRing.color = (frame << 12) / 10;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    g_MagicCastRingWork->scale.vx = g_MagicCastRingWork->scale.vy = g_MagicCastRingWork->scale.vz =
        LERP(0, 0x1400, MagicEaseCamera((effect->frame << 12) / 20, 0x2F0));
    RotMatrixYXZ(&effect->rot, &g_MagicCastRingWork->mat);
    g_MagicCastRingWork->mat.t[0] = g_MagicCastRingWork->mat.t[1] = g_MagicCastRingWork->mat.t[2] = 0;
    ScaleMatrix(&g_MagicCastRingWork->mat, &g_MagicCastRingWork->scale);
    CompMatrix(&g_MagicView, &g_MagicCastRingWork->mat, &g_MagicCastRingWork->mat);
    SetRotMatrix(&g_MagicCastRingWork->mat);
    SetTransMatrix(&g_MagicCastRingWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCastRing, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        // The original adds a spin of 0.
        effect->rot.vx += 0;
        effect->rot.vy += 0;
        effect->rot.vz += 0;
        effect->frame++;
    }
}

void MagicCastKnight7(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightEffect* ring;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            BattleEffectRegister(MagicDrawCastFlash);
        }
        if (effect->frame == 10) {
            ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCastRing)];
            ring->rot.vx = ring->rot.vy = ring->rot.vz = 0;
        }
        if (effect->frame == 20) {
            MagicQueueKnightDamage();
        }
        if (effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight7(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightModel* knight = effect->knight;
    s32 frame;
    s32 t;
    s32 ease;
    s32 radius;
    s32 angle;

    if (effect->frame != 0) {
        MagicDrawKnight(knight);
    } else {
        MagicSpawnSwordTrail(knight, 71, &g_MagicTrail7A);
        MagicSpawnSwordTrail(knight, 71, &g_MagicTrail7B);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 30) {
            BattleEffectRegister(MagicCastKnight7);
        }
        frame = effect->frame;
        if (frame < 15) {
            if (frame == 0) {
                knight->aim = KNIGHT_AIM_POINT;
                knight->rot.vx = 0;
                knight->rot.vy = 0;
                knight->rot.vz = 15000;
            }
            t = (frame << 12) / 15;
            angle = LERP(0, 0x600, MagicEaseCamera(t, -0x1FF));
            radius = 5000;
            knight->tilt.vz = LERP(-0x400, 0, t);
            ease = MagicEaseCamera(t, -0x1FF);
            knight->scale = LERP(8, 0x1000, ease);
            knight->fade = 0x1000 - ease;
        } else if ((frame -= 15) < 31) {
            if (frame == 0) {
                knight->scale = 0x1000;
                knight->fade = 0;
                knight->tilt.vz = 0;
            }
            if (frame >= 16) {
                t = ((frame - 15) << 12) / 16;
                knight->tilt.vy = LERP(0, 0x800, t);
                knight->tilt.vx = LERP(0, 0x300, t);
            }
            angle = 0x600;
            radius = 5000;
        } else if ((frame -= 31) < 25) {
            t = (frame << 12) / 25;
            ease = MagicEaseCamera(t, 0x2FF);
            angle = 0x600;
            radius = LERP(5000, 10000, ease);
            ease = MagicEaseCamera(t, -0x1FF);
            knight->scale = LERP(0x1000, 8, ease);
            knight->fade = ease;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        RotMatrixYXZ(&g_MagicKnight7Orbit, &g_MagicKnight7Work->mat);
        g_MagicKnight7Work->v.vx = (rcos(angle) * radius) >> 12;
        g_MagicKnight7Work->v.vy = (rsin(angle) * radius) >> 12;
        g_MagicKnight7Work->v.vz = 0;
        g_MagicKnight7Work->scale.vx = g_MagicKnight7Work->scale.vz = 0x1000;
        g_MagicKnight7Work->scale.vy = 0x800;
        ScaleMatrix(&g_MagicKnight7Work->mat, &g_MagicKnight7Work->scale);
        ApplyMatrixSV(&g_MagicKnight7Work->mat, &g_MagicKnight7Work->v, &g_MagicKnight7Work->v);
        knight->pos.vx = g_MagicKnight7Work->v.vx;
        knight->pos.vy = g_MagicKnight7Work->v.vy;
        knight->pos.vz = g_MagicKnight7Work->v.vz + 15000;
        MagicStepKnightSkeleton(knight);
        effect->frame++;
    }
}
