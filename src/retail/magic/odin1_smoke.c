//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
typedef struct MagicParticle {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

typedef struct {
    SVECTOR vector;
    MATRIX matrix;
} MagicSwirlWork;

typedef struct {
    SVECTOR vector;
    VECTOR out;
    MATRIX matrix;
} MagicSmokeWork;

// A jet that turns and is replaced after a few frames.
typedef struct {
    SVECTOR rotation;
    s16 speed;
    s16 framesLeft;
} MagicJet;

extern void* g_BattlePrim;
extern MATRIX g_MagicView;
extern SpriteAnim g_MagicSmokeFrames;
extern SpriteRenderDesc g_MagicSwirl;
extern MATRIX g_MagicSwirlMatrix;
extern MagicSwirlWork* g_MagicSwirlWork;
extern s32 g_MagicJetAngle;
extern MagicJet g_MagicJets[15];
extern SpriteRenderDesc g_MagicMist;
extern MATRIX g_MagicMistMatrix;
extern MagicSmokeWork* g_MagicMistWork;
extern SpriteRenderDesc g_MagicDust;
extern MATRIX g_MagicDustMatrix;
extern MagicSmokeWork* g_MagicDustWork;

SVECTOR* ApplyMatrixSV(MATRIX* matrix, SVECTOR* in, SVECTOR* out);
void MagicInitParticles(void);
MagicParticle* MagicAddParticle(void (*handler)(MagicParticle* particle));
void MagicUpdateParticles(void);

// Fades with the whole swirl, whenever it was made.
void MagicDrawSwirl(MagicParticle* particle) {
    s32 flag;
    s32 age;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(&particle->pos, (VECTOR*)g_MagicSwirlMatrix.t, &flag);
    if (g_MagicSwirlMatrix.t[2] > 0) {
        BattleAddDrawModePrim((u_long*)&g_cDb->ot[g_MagicSwirlMatrix.t[2] >> 4], 0x20);
    }
    SetRotMatrix(&g_MagicSwirlMatrix);
    SetTransMatrix(&g_MagicSwirlMatrix);
    age = particle->frame + particle->startFrame;
    if (age >= 80) {
        age -= 80;
        g_MagicSwirl.color.r = g_MagicSwirl.color.g = g_MagicSwirl.color.b = (((age << 12) / 15 * -32) >> 12) + 32;
    } else {
        *(u32*)&g_MagicSwirl.color = 0x2E202020;
    }
    g_MagicSwirl.frameIndex = particle->frame * (u8)g_MagicSmokeFrames.frameCount / 45;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSwirl, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++particle->frame >= 45 || particle->frame + particle->startFrame >= 95) {
            particle->startFrame = EFFECT_DONE;
            return;
        }
        particle->pos.vx += particle->velocity.vx;
        particle->pos.vy += particle->velocity.vy;
        particle->pos.vz += particle->velocity.vz;
        particle->velocity.vx = (particle->velocity.vx * 0xFF) >> 8;
        particle->velocity.vy = (particle->velocity.vy * 0xFF) >> 8;
        particle->velocity.vz = (particle->velocity.vz * 0x41) >> 6;
    }
}

void MagicUpdateSwirl(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicParticle* particle;
    s32 first;
    s32 angle;
    s32 i;
    s32 j;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        for (j = 0; j < 15; j++) {
            g_MagicJets[j].framesLeft = 0;
        }
        MagicInitParticles();
        BattleEffectRegister(MagicUpdateParticles);
    }
    if (effect->frame < 80) {
        first = effect->frame % 3 * 5;
        for (i = first; i < first + 5; i++) {
            particle = MagicAddParticle(MagicDrawSwirl);
            particle->startFrame = effect->frame;
            particle->pos.vx = rand() % 200 - 100;
            particle->pos.vy = rand() % 200 - 2100;
            particle->pos.vz = rand() % 200 - 3100;
            if (--g_MagicJets[i].framesLeft == -1) {
                angle = (rand() & 0x7FF) + 1024;
                angle += g_MagicJetAngle;
                g_MagicJetAngle = angle;
                g_MagicJets[i].rotation.vx = angle;
                g_MagicJets[i].rotation.vy = 1024;
                g_MagicJets[i].rotation.vz = rand() % 128 + 384;
                g_MagicJets[i].speed = rand() % 50 + 100;
                g_MagicJets[i].framesLeft = rand() % 2 + 3;
            }
            RotMatrixYXZ(&g_MagicJets[i].rotation, &g_MagicSwirlWork->matrix);
            g_MagicSwirlWork->vector.vx = 0;
            g_MagicSwirlWork->vector.vy = g_MagicJets[i].speed;
            g_MagicSwirlWork->vector.vz = 0;
            ApplyMatrixSV(&g_MagicSwirlWork->matrix, &g_MagicSwirlWork->vector, &particle->velocity);
            g_MagicJets[i].rotation.vx += 256;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicDrawMist(MagicParticle* particle) {
    s32 flag;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(&particle->pos, (VECTOR*)g_MagicMistMatrix.t, &flag);
    if (g_MagicMistMatrix.t[2] > 0) {
        BattleAddDrawModePrim((u_long*)&g_cDb->ot[g_MagicMistMatrix.t[2] >> 4], 0x20);
    }
    SetRotMatrix(&g_MagicMistMatrix);
    SetTransMatrix(&g_MagicMistMatrix);
    g_MagicMist.frameIndex = particle->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicMist, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++particle->frame >= (u8)g_MagicSmokeFrames.frameCount) {
            particle->startFrame = EFFECT_DONE;
            return;
        }
        particle->pos.vx = particle->pos.vx;
        particle->pos.vy -= 20;
        particle->pos.vz -= 40;
    }
}

// Rises from the bones of the caster's model, on the screen's side of them.
void MagicUpdateMist(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicParticle* particle;
    s32 bone;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    TransposeMatrix(&g_MagicView, &g_MagicMistWork->matrix);
    SetRotMatrix(&g_MagicMistWork->matrix);
    SetTransMatrix(&g_MagicMistWork->matrix);
    for (i = 0; i < 3; i++) {
        particle = MagicAddParticle(MagicDrawMist);
        bone = rand() % g_BattleModels[3].numBones;
        g_MagicMistWork->vector.vx = g_BattleModels[3].boneTransforms[bone].m.t[0] - g_MagicView.t[0];
        g_MagicMistWork->vector.vy = g_BattleModels[3].boneTransforms[bone].m.t[1] - g_MagicView.t[1];
        g_MagicMistWork->vector.vz = g_BattleModels[3].boneTransforms[bone].m.t[2] - g_MagicView.t[2];
        ApplyRotMatrix(&g_MagicMistWork->vector, &g_MagicMistWork->out);
        particle->pos.vx = g_MagicMistWork->out.vx + rand() % 400 - 200 - 1000;
        particle->pos.vy = g_MagicMistWork->out.vy + (rand() % 400 - 200);
        particle->pos.vz = g_MagicMistWork->out.vz + rand() % 400 - 200 + 500;
    }
    if (++effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawDust(MagicParticle* particle) {
    s32 flag;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(&particle->pos, (VECTOR*)g_MagicDustMatrix.t, &flag);
    if (g_MagicDustMatrix.t[2] > 0) {
        BattleAddDrawModePrim((u_long*)&g_cDb->ot[g_MagicDustMatrix.t[2] >> 4], 0x20);
    }
    SetRotMatrix(&g_MagicDustMatrix);
    SetTransMatrix(&g_MagicDustMatrix);
    g_MagicDust.frameIndex = particle->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++particle->frame >= (u8)g_MagicSmokeFrames.frameCount) {
            particle->startFrame = EFFECT_DONE;
            return;
        }
        particle->pos.vx += particle->velocity.vx;
        particle->pos.vy += particle->velocity.vy;
        particle->pos.vz += particle->velocity.vz;
        particle->velocity.vx = (particle->velocity.vx * 15) >> 4;
        particle->velocity.vy = (particle->velocity.vy * 33) >> 5;
        particle->velocity.vz = (particle->velocity.vz * 15) >> 4;
    }
}

void MagicSpawnDust(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicParticle* particle;
    s32 distance;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 5; i++) {
        particle = MagicAddParticle(MagicDrawDust);
        g_MagicDustWork->vector.vx = rand() % 256 + 256;
        g_MagicDustWork->vector.vy = rand() % 1024 - 512;
        g_MagicDustWork->vector.vz = 0;
        distance = rand() % 200 + 300;
        particle->pos.vx = (distance * rsin(g_MagicDustWork->vector.vy)) >> 12;
        particle->pos.vy = 0;
        particle->pos.vz = (distance * rcos(g_MagicDustWork->vector.vy)) >> 12;
        RotMatrixYXZ(&g_MagicDustWork->vector, &g_MagicDustWork->matrix);
        g_MagicDustWork->vector.vx = 0;
        g_MagicDustWork->vector.vy = 0;
        g_MagicDustWork->vector.vz = rand() % 100 + 200;
        ApplyMatrixSV(&g_MagicDustWork->matrix, &g_MagicDustWork->vector, &particle->velocity);
    }
    if (++effect->frame >= 5) {
        effect->startFrame = EFFECT_DONE;
    }
}
