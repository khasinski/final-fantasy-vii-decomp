//! PSYQ=3.3 CC1=2.6.3
#include "goblinp.h"

extern SpriteRenderDesc g_MagicStar;

// Work area in the scratchpad.
typedef struct {
    s32 unused;
    s32 p;
    s32 otz;
    s32 flag;
    CVECTOR head;
    CVECTOR tail;
    CVECTOR fadedHead;
    CVECTOR fadedTail;
    SVECTOR end;
} MagicSparkWork;

void DpqColor(CVECTOR* in, s32 p, CVECTOR* out);

extern SpriteRenderDesc g_MagicHit;

extern u_long g_MagicTexture[];
extern MagicPunchEffect* g_MagicPageTask;

// Seen for two frames, the second time at half the size.
void MagicDrawStar(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;
    s16 size;

    if (effect->frame != 0) {
        size = effect->size >> 1;
    } else {
        size = effect->size;
    }
    BattleSetBillboardMatrix(&effect->pos, size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame > 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->kind == 2 || effect->kind == 5) {
            if (effect->frame != 0) {
                BattleFixedPointRampReconfigure(1);
            } else {
                BattleFixedPointRampInit(1);
            }
        }
        effect->frame++;
    }
}

// One burst of sparks: lines that fade to black.
void MagicDrawSparks(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;
    MagicSparkWork* work;
    SVECTOR unused[2];
    LINE_G2* prim;
    s32 fade;
    s32 index;
    s32 i;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    work = (MagicSparkWork*)0x1F800000;
    prim = g_MagicPrimBuffer;
    fade = effect->frame << 9;
    SetFarColor(0, 0, 0);
    *(s32*)&work->head = 0x1C1450;
    *(s32*)&work->tail = 0x6050F0;
    DpqColor(&work->head, fade, &work->fadedHead);
    DpqColor(&work->tail, fade, &work->fadedTail);
    work->fadedHead.cd = 0x52;
    index = effect->kind;
    for (i = 0; i < SPARKS_PER_BURST; i++) {
        work->end.vx = g_MagicSparks[index].pos.vx + g_MagicSparks[index].tail.vx;
        work->end.vy = g_MagicSparks[index].pos.vy + g_MagicSparks[index].tail.vy;
        work->end.vz = g_MagicSparks[index].pos.vz + g_MagicSparks[index].tail.vz;
        work->otz = RotTransPers(&g_MagicSparks[index].pos, (s32*)&prim->x0, &work->p, &work->flag);
        RotTransPers(&work->end, (s32*)&prim->x1, &work->p, &work->flag);
        setlen(prim, 4);
        *(s32*)&prim->r0 = *(s32*)&work->fadedHead;
        *(s32*)&prim->r1 = *(s32*)&work->fadedTail;
        addPrim(&g_cDb->ot[work->otz >> 2], prim);
        if (!g_BattlePaused) {
            g_MagicSparks[index].pos.vx += g_MagicSparks[index].velocity.vx;
            g_MagicSparks[index].pos.vy += g_MagicSparks[index].velocity.vy;
            g_MagicSparks[index].pos.vz += g_MagicSparks[index].velocity.vz;
        }
        if (++index >= SPARK_COUNT) {
            index = 0;
        }
        prim++;
    }
    g_MagicPrimBuffer = prim;
    if (effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawHit(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;

    g_MagicHit.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Stars for seven frames, then three bursts of sparks and the hit.
void MagicUpdatePunch(void) {
    VECTOR direction;
    VECTOR base;
    s32 i; // or a size
    s32 index; // or a random scale
    s32 sum;
    s32 speed;
    MagicPunchEffect* effect;
    MagicPunchEffect* child;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 1 && effect->frame < 8) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
        child->pos.vx = effect->pos.vx + rand() % effect->spread - effect->size;
        child->pos.vy = effect->pos.vy - rand() % effect->height + effect->lift;
        child->pos.vz = effect->pos.vz + rand() % effect->spread - effect->size;
        i = (effect->size << 12) / 400;
        index = rand() % 4096 + 0x800;
        child->size = (i * index) >> 12;
        child->kind = effect->frame;
    }
    if (effect->frame >= 8 && effect->frame < 11) {
        if (effect->frame == 9) {
            BattleFixedPointRampInit(1);
        }
        if (effect->frame == 10) {
            BattleFixedPointRampReconfigure(4);
        }
        index = g_MagicSparkCount;
        g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparks)].kind = index;
        base.vx = rand() % effect->spread - effect->size;
        base.vy = rand() % effect->spread - effect->size;
        base.vz = rand() % effect->spread - effect->size;
        for (i = 0; i < SPARKS_PER_BURST; i++) {
            g_MagicSparks[index].pos = effect->pos;
            direction.vx = rand() % effect->spread - effect->size + base.vx;
            direction.vy = rand() % effect->spread - effect->size + base.vy;
            direction.vz = rand() % effect->spread - effect->size + base.vz;
            VectorNormal(&direction, &direction);
            sum = direction.vx + direction.vy + direction.vz;
            speed = effect->speed + (sum & 0x1F);
            g_MagicSparks[index].tail.vx = (speed * direction.vx) >> 12;
            g_MagicSparks[index].tail.vy = (speed * direction.vy) >> 12;
            g_MagicSparks[index].tail.vz = (speed * direction.vz) >> 12;
            speed = sum < 0 ? effect->acceleration >> 1 : 0;
            speed += effect->acceleration + (sum & 0xF) + (direction.vx & 0xF);
            g_MagicSparks[index].velocity.vx = (speed * direction.vx) >> 12;
            g_MagicSparks[index].velocity.vy = (speed * direction.vy) >> 12;
            g_MagicSparks[index].velocity.vz = (speed * direction.vz) >> 12;
            // The original mixes up the axes here.
            g_MagicSparks[index].pos.vx += g_MagicSparks[index].tail.vy;
            g_MagicSparks[index].pos.vy += g_MagicSparks[index].velocity.vz;
            g_MagicSparks[index].pos.vz += g_MagicSparks[index].tail.vx;
            if (++index >= SPARK_COUNT) {
                index = 0;
            }
        }
        g_MagicSparkCount = index;
    }
    if (effect->frame == 9) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
        child->pos = effect->pos;
        child->size = (effect->size << 12) / 350;
    }
    if (effect->frame == 9) {
        BattleQueueTargetImpact(g_MagicTarget);
    }
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Everything is as large as the target.
void MagicSpawnPunch(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;
    s32 radius;
    s32 size;
    s32 height;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePunch)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 224;
    if (radius > 1266) {
        radius = 1266;
    }
    size = radius;
    effect->size = size;
    effect->spread = size * 2;
    height = -(effect->pos.vy >> 1);
    effect->lift = height;
    effect->height = height * 3;
    effect->speed = size / 10 + 140;
    effect->acceleration = size / 8 + 55;
}

void MagicStart(s32 targets) {
    s32 i;
    s32 count;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    i = 0;
    count = 0;
    for (; i < 10; i++) {
        if ((targets >> i) & 1) {
            if (++count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicSpawnPunch);
    g_MagicSparkCount = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x9E);
}
