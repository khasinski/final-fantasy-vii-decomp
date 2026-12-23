//! PSYQ=3.3 CC1=2.6.3
#include "frog.h"

#define BEAM_COUNT 4
#define BEAM_FRAMES 32
#define CLOUD_FRAME 35
#define CLOUD_FRAMES 15
#define HITS_START 45
#define HITS_END 65
#define HITS_PER_FRAME 5
#define CHANGE_FRAME 50
#define ATTACK_FRAMES 80

extern ModelRenderDesc g_MagicCloud;
extern SVECTOR g_MagicCloudAngles;
extern ModelRenderDesc g_MagicBeam;
extern u_long g_MagicBeamInner[];
extern u_long g_MagicBeamOuter[];
extern s16 g_MagicBeamLevel;
extern SVECTOR g_MagicDirection;
extern s16 g_BattleHitTargetMask;
extern s16 g_BattleReflectTargetMask;

// A cloud that grows and fades to black.
void MagicDrawCloud(void) {
    MATRIX transform;
    MATRIX rotation;
    s32 flag;
    MagicFrogEffect* effect = CURRENT_EFFECT;
    s16 i;

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)transform.t, &flag);
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = effect->frame * 1000 + 0x400;
    RotMatrixYXZ(&g_MagicCloudAngles, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    SetFarColor(0, 0, 0);
    g_MagicCloud.color = effect->frame * 0x100;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCloud, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == CLOUD_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two of the four beams leave smoke at their far end while they swing.
// Declared to return a value, but never does; as a void function it does not match.
s32 MagicDrawBeam(void) {
    MATRIX matrix;
    MATRIX unused; // the original reserves this space
    SVECTOR rotation;
    SVECTOR swing;
    SVECTOR offset;
    VECTOR scale;
    s32 flag;
    MagicFrogEffect* effect = CURRENT_EFFECT;
    MagicFrogEffect* smoke;
    s16 side = (effect->kind >> 1) * 2 - 1;

    swing.vx = rotation.vx = rsin(effect->frame << 8) / 40 * side;
    swing.vy = rotation.vy = (rsin(effect->frame << 7) >> 5) * side;
    swing.vz = rotation.vz = 0;
    rotation.vx -= 0x400;
    RotMatrixYXZ(&rotation, &matrix);
    MulMatrix0(&g_MagicHeading, &matrix, &matrix);
    scale.vy = effect->height;
    scale.vx = scale.vz = 0x3000;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicBeam.model = !(effect->kind & 1) ? g_MagicBeamOuter : g_MagicBeamInner;
    g_MagicBeam.color = !(effect->kind & 1) ? 0x1000 - g_MagicBeamLevel * 96 : 0x1000 - g_MagicBeamLevel * 32;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (!(effect->kind & 1)) {
            smoke = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            smoke->pos.vx = effect->pos.vx;
            smoke->pos.vy = effect->pos.vy;
            smoke->pos.vz = effect->pos.vz;
            offset.vy = offset.vx = 0;
            offset.vz = effect->distance;
            RotMatrixYXZ(&swing, &matrix);
            MulMatrix0(&g_MagicHeading, &matrix, &matrix);
            matrix.t[0] = smoke->pos.vx;
            matrix.t[1] = smoke->pos.vy;
            matrix.t[2] = smoke->pos.vz;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&offset, &smoke->pos, &flag);
            smoke->velocity.vx = 0;
            smoke->velocity.vy = effect->velocity.vy;
            smoke->velocity.vz = 0;
            smoke->kind = 0;
        }
        if (effect->frame < 8) {
            g_MagicBeamLevel++;
        }
        if (effect->frame >= BEAM_FRAMES - 7) {
            g_MagicBeamLevel--;
        }
        if (++effect->frame == BEAM_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdatePath(void) {
    SVECTOR offset;
    SVECTOR rotation;
    MATRIX matrix;
    s32 flag;
    MagicFrogEffect* effect = CURRENT_EFFECT;
    MagicFrogEffect* child;
    s16 distance;
    s16 i;
    TargetSequenceEvent* event;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicDirection.vx = effect->velocity.vx - effect->pos.vx;
        g_MagicDirection.vy = effect->velocity.vy - effect->pos.vy;
        g_MagicDirection.vz = effect->velocity.vz - effect->pos.vz;
        distance = SquareRoot0(g_MagicDirection.vx * g_MagicDirection.vx + g_MagicDirection.vy * g_MagicDirection.vy +
                               g_MagicDirection.vz * g_MagicDirection.vz);
        for (i = 0; i < BEAM_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->velocity.vy = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
            child->kind = i;
            child->distance = distance;
            child->height = distance * 0x1500 / 2800;
        }
    }
    if (effect->frame == CLOUD_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCloud)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
    }
    if (effect->frame == HITS_START) {
        BattlePlaySoundAtActor(0x134, effect->target, AKAO_PAN_CENTER);
    }
    if (effect->frame >= HITS_START && effect->frame < HITS_END) {
        for (i = 0; i < HITS_PER_FRAME; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            offset.vy = rand() % effect->height;
            offset.vx = offset.vz = 0;
            rotation.vx = rand() % 4096;
            rotation.vz = rand() % 4096;
            rotation.vy = 0;
            RotMatrixYXZ(&rotation, &matrix);
            matrix.t[0] = child->pos.vx;
            matrix.t[1] = child->pos.vy;
            matrix.t[2] = child->pos.vz;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&offset, &child->pos, &flag);
        }
    }
    if (effect->frame == CHANGE_FRAME) {
        if ((g_BattleReflectTargetMask >> effect->target) & 1) {
            event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_REFLECT);
        } else if ((g_BattleHitTargetMask >> effect->target) & 1) {
            event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT);
            event->hit = 0;
        } else {
            event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT);
        }
        event->target = effect->target;
    }
    if (++effect->frame == ATTACK_FRAMES) {
        BattleFixedPointRampUpdateInit(0, SKY_FADE_FRAMES);
        effect->startFrame = EFFECT_DONE;
    }
}
