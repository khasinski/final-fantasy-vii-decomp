//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the whole effect: where the target is
    s16 yaw;
    s16 pad16;
    s16 length;
    s16 picture;
    s16 target;
    s16 pad1E;
} MagicJetEffect;

#define PUDDLE_FRAMES 20

extern MagicJetEffect g_BattleEffectSlots[];
extern MagicJetEffect g_BattleDetachedSlots[];
extern SpriteRenderDesc g_MagicSplash;
extern SpriteAnim* g_MagicSplashFrames[2];
extern ModelRenderDesc g_MagicJet;
extern VECTOR g_MagicJetScale;
extern SVECTOR g_MagicJetRotation;
extern s16 g_MagicJetFrame;
extern s16 g_MagicPuddleShade;
extern ModelRenderDesc g_MagicPuddle;
extern s32* g_MagicPuddleModels[8];
extern void* g_BattlePrim;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

void MagicDrawSplash(void) {
    MagicJetEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
    MATRIX* view;
    u8 level;

    view = BattleSetBillboardMatrix(&effect->pos, effect->picture == 0 ? 0x1800 : 0x2000, 0);
    g_MagicSplash.frameIndex = effect->frame;
    level = 0x60;
    if (effect->picture == 4) {
        level = 0x40;
    }
    g_MagicSplash.color.r = g_MagicSplash.color.g = g_MagicSplash.color.b = level;
    g_MagicSplash.frames = g_MagicSplashFrames[effect->picture];
    if (view->t[2] > 0) {
        // The author passes what the entry holds, not its address: the mode follows the last prim of the entry.
        BattleAddDrawModePrim((u_long*)g_cDb->ot[view->t[2] >> 4], BLEND_ADD);
        g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_BattlePrim);
    }
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicSplashFrames[effect->picture]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The jet shoots out towards the target, then thins away.
void MagicDrawJet(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX facing;
    MATRIX view;

    BattleMatrixFromDirection(&effect->velocity, &facing);
    RotMatrix(&g_MagicJetRotation, &matrix);
    MulMatrix0(&facing, &matrix, &matrix);
    g_MagicJetScale.vy = effect->length * g_MagicJetFrame / 4;
    ScaleMatrix(&matrix, &g_MagicJetScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicJet, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 4) {
            g_MagicJetFrame++;
        } else {
            g_MagicJetScale.vx -= 0x800;
            g_MagicJetScale.vz -= 0x800;
        }
        if (++effect->frame == 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The oil on the ground.
void MagicDrawPuddle(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;
    MATRIX view;
    VECTOR scale;
    SVECTOR unused; // the original reserves this space
    SVECTOR rotation;
    MATRIX matrix;

    rotation.vx = 0x400;
    rotation.vy = rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = 0x2800;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    g_MagicPuddle.model = g_MagicPuddleModels[effect->frame % 8];
    g_MagicPuddle.color = g_MagicPuddleShade * 12;
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPuddle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            g_MagicPuddleShade++;
        }
        if (effect->frame >= PUDDLE_FRAMES - 7) {
            g_MagicPuddleShade--;
        }
        if (++effect->frame == PUDDLE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdatePath(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;
    MagicJetEffect* child;
    SVECTOR unused; // the original reserves this space
    SVECTOR path;
    MATRIX unusedMatrix; // the original reserves this space
    s16 length;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawJet)];
        child->yaw = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        path.vx = child->velocity.vx = effect->velocity.vx - effect->pos.vx;
        path.vy = child->velocity.vy = effect->velocity.vy - effect->pos.vy;
        path.vz = child->velocity.vz = effect->velocity.vz - effect->pos.vz;
        length = SquareRoot0(path.vx * path.vx + path.vy * path.vy + path.vz * path.vz);
        child->length = (length << 12) / 2800;
    }
    if (effect->frame == 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuddle)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->velocity.vz;
        BattlePlaySoundAtActor(10, effect->target, 0);
    }
    if (effect->frame == 40) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 5 && effect->frame < 9) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSplash)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1200 - 600;
            child->pos.vy += rand() % 1200 - 600;
            child->pos.vz += rand() % 1200 - 600;
            child->picture = 0;
        }
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSplash)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 600 - 300;
        child->pos.vy += rand() % 600 - 300;
        child->pos.vz += rand() % 600 - 300;
        child->picture = 1;
    }
    if (++effect->frame == 50) {
        effect->startFrame = EFFECT_DONE;
    }
}
