//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 sprite;
    u8 pad[8];
} MagicVolleyEffect;

extern MagicVolleyEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicVolleyRotation;
extern MATRIX g_MagicBurstBasis;
extern VECTOR g_MagicVolleyScale;
extern ModelRenderDesc g_MagicVolleyModel;
extern s32 g_MagicVolleyShell[];
extern s32 g_MagicVolleyFlame[];
extern s32 g_MagicVolleyCore[];
extern SpriteRenderDesc g_MagicVolleyGlow;
extern s16 g_MagicVolleyFade;
extern s16 g_MagicVolleyAngle;
extern void* g_MagicPrimBuffer;

s32 BattleEffectRegister(void (*callback)(void));
void MagicDrawRing(void);
void MagicDrawDebris(void);
void MagicDrawShard(void);

// The projectile leaves a ring every other frame. Until it reaches the
// ground it also throws up debris on each frame and a shard on every third.
void MagicDrawVolley(void) {
    MATRIX transform;
    MATRIX view;
    MagicVolleyEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicVolleyEffect* child;

    RotMatrixYXZ(&g_MagicVolleyRotation, &transform);
    MulMatrix0(&g_MagicBurstBasis, &transform, &transform);
    ScaleMatrix(&transform, &g_MagicVolleyScale);
    transform.t[0] = effect->pos.vx;
    transform.t[1] = effect->pos.vy;
    transform.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &transform, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicVolleyModel.color = g_MagicVolleyFade << 4;
    g_MagicVolleyModel.model = g_MagicVolleyShell;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicVolleyModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicVolleyModel.model = g_MagicVolleyFlame;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicVolleyModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicVolleyModel.model = g_MagicVolleyCore;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicVolleyModel, g_cDb->ot, 12, g_MagicPrimBuffer);

    BattleSetBillboardMatrix(&effect->pos, 0x4000, 0);
    g_MagicVolleyGlow.color.r = g_MagicVolleyGlow.color.g = g_MagicVolleyGlow.color.b = g_MagicVolleyFade * 20;
    g_MagicVolleyGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicVolleyGlow, g_cDb->ot, 12, g_MagicPrimBuffer);

    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (!(effect->frame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
        }
        if (effect->pos.vy < 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
            child->pos.vx = effect->pos.vx;
            child->pos.vz = effect->pos.vz;
            child->pos.vy = 0;
            g_MagicVolleyAngle = rand() % 4096;
            child->velocity.vx = (rcos(g_MagicVolleyAngle) * 120) >> 12;
            child->velocity.vz = (rsin(g_MagicVolleyAngle) * 120) >> 12;
            child->velocity.vy = -rand() % 300 - 50;
            child->sprite = rand() % 7;
            if (effect->frame % 3 == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShard)];
                child->pos.vx = effect->pos.vx + rand() % 4000 - 2000;
                child->pos.vz = effect->pos.vz + rand() % 4000 - 2000;
                child->pos.vy = 0;
                child->sprite = rand() % 4;
            }
        }
        if (effect->frame > 12) {
            g_MagicVolleyFade--;
        }
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
