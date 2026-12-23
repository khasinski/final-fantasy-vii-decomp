//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

// One of four fires. It is two sprites, half a cycle apart and mirrored at random, and a glow that swells.
// The unit that includes this one for the fires over the pot sets its own numbers.
#ifndef FIRE_UPDATE
#define FIRE_UPDATE MagicUpdateFire
#define FIRE_SPRITE g_MagicFireSprite
#define FIRE_MATRIX g_MagicFireMat
#define FIRE_PULSES g_MagicFirePulses
#define FIRE_SCALE 0x1C20
#define FIRE_GLOW_SCALE 0x2000
#define FIRE_FORWARD 900 // towards the camera
#define FIRE_GLOW_SHIFT 5
#define FIRE_ON_FOG
#endif

#define FIRE_COUNT 4
#define FIRE_CYCLE 8
#define FIRE_FADE 8 // frames

#define GLOW ((ModelRenderDesc*)HADES_SCRATCHPAD)

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[8];
    s16 sideA;
    s16 sideB;
    s16 variant;
    s16 pulse;
    s16 index;
    s16 pad1E;
} HadesFireEffect;

extern HadesFireEffect g_BattleEffectSlots[];
extern SpriteRenderDesc FIRE_SPRITE;
extern MATRIX FIRE_MATRIX;
extern s32 FIRE_PULSES[FIRE_COUNT];
extern s32 g_MagicFireAngles[FIRE_COUNT];
extern s32 g_MagicFireFrames[FIRE_COUNT];
extern s32 g_MagicIngredientX[FIRE_COUNT];
extern s32 g_MagicIngredientZ[FIRE_COUNT];
extern s32 g_MagicGlowModel[];

void FIRE_UPDATE(void) {
    SVECTOR rot;
    SVECTOR pos;
    MATRIX mat;
    MATRIX view;
    VECTOR scale;
    VECTOR direction;
    HadesFireEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 index = slot->index;
    u8 level;
    s32 frames;
    s32 value; // several short-lived numbers: the original keeps all of them in one register

#ifdef FIRE_ON_FOG
    rot.vx = 0;
    rot.vy = g_MagicFireAngles[index];
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    pos.vx = 0;
    pos.vy = -200;
    pos.vz = -2600;
    ApplyMatrix(&mat, &pos, (VECTOR*)mat.t);
    CompMatrix(&g_MagicWorldMat, &g_MagicFogMat, &view);
    CompMatrix(&view, &mat, &mat);
#else
    pos.vx = g_MagicIngredientX[index];
    pos.vy = 10;
    pos.vz = g_MagicIngredientZ[index];
    ApplyMatrix(&g_MagicPotMat, &pos, (VECTOR*)mat.t);
    mat.t[0] += g_MagicPotMat.t[0];
    mat.t[1] += g_MagicPotMat.t[1];
    mat.t[2] += g_MagicPotMat.t[2];
#endif
    FIRE_SPRITE.frameIndex = (slot->frame + slot->variant) % FIRE_CYCLE;
    if (slot->frame < FIRE_FADE) {
        level = slot->frame * 10;
    } else {
#ifdef FIRE_ON_FOG
        frames = g_MagicFireFrames[index];
        level = FIRE_FADE * 10;
        if (slot->frame >= frames - FIRE_FADE) {
            level = FIRE_FADE * 10 - (FIRE_FADE - frames + slot->frame) * 10;
        }
#else
        level = FIRE_FADE * 10;
#endif
    }
    FIRE_SPRITE.color.r = FIRE_SPRITE.color.g = FIRE_SPRITE.color.b = level;
    value = FIRE_SCALE;
    scale.vx = scale.vy = scale.vz = value;
    rot.vx = 0;
    rot.vy = slot->sideA * 2048;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &mat);
    ScaleMatrix(&mat, &scale);
    SetRotMatrix(&mat);
    VectorNormal((VECTOR*)mat.t, &direction);
    value = -FIRE_FORWARD;
    view.t[0] = (direction.vx * value >> 12) + mat.t[0];
    view.t[1] = (direction.vy * value >> 12) + mat.t[1];
    view.t[2] = (direction.vz * value >> 12) + mat.t[2];
    SetTransMatrix(&view);
    g_BattlePrim = BattleSpriteAnimAdd(&FIRE_SPRITE, g_cDb->ot, 12, g_BattlePrim);
    FIRE_SPRITE.frameIndex = (FIRE_SPRITE.frameIndex + FIRE_CYCLE / 2) % FIRE_CYCLE;
    rot.vy = slot->sideB * 2048;
    RotMatrixYXZ(&rot, &mat);
    ScaleMatrix(&mat, &scale);
    SetRotMatrix(&mat);
    g_BattlePrim = BattleSpriteAnimAdd(&FIRE_SPRITE, g_cDb->ot, 12, g_BattlePrim);

    GLOW->model = g_MagicGlowModel;
    GLOW->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    GLOW->uvOffset = 0;
    GLOW->color = 0x1000 - (level << FIRE_GLOW_SHIFT);
    GLOW->tpage = 0;
    GLOW->clut = 0;
#ifndef FIRE_ON_FOG
    if (GLOW->color < 0) {
        GLOW->color = 0;
    }
#endif
    value = rsin(slot->pulse);
    if (value < 0) {
        value = -value;
    }
    value += 0x300;
    if (value > 0x1000) {
        value = 0x1000;
    }
    GLOW->color = 0x1000 - (value * (0x1000 - GLOW->color) >> 12);
    if (GLOW->color < 0) {
        GLOW->color = 0;
    }
#ifdef FIRE_ON_FOG
    if (GLOW->color > 0x1000) {
        GLOW->color = 0x1000;
    }
#endif
    FIRE_MATRIX.m[0][0] = FIRE_MATRIX.m[1][1] = FIRE_MATRIX.m[2][2] = FIRE_GLOW_SCALE;
    SetRotMatrix(&FIRE_MATRIX);
    view.t[0] += 0;
    view.t[1] -= 50;
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(GLOW, g_cDb->ot, 12, g_BattlePrim);
    if (g_MagicFinished < 0) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (FIRE_SPRITE.frameIndex == 0) {
            slot->sideB = rand() % 2;
        }
        if (FIRE_SPRITE.frameIndex == FIRE_CYCLE / 2) {
            slot->sideA = rand() % 2;
        }
        slot->pulse += FIRE_PULSES[index];
        slot->frame++;
    }
}
