//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[5];
    s16 angle;
    s16 pad10[2];
    s16 height;
    s16 heightStep;
    s16 pad18[4];
} HadesSmokeEffect;

extern HadesSmokeEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSmokeDesc;
extern MATRIX g_MagicSmokeMat;
extern s32 g_MagicSmokeColors[16];
extern RECT g_MagicPaletteRect;
extern s32 g_MagicBurstModel[];

// The smoke that boils out of the cauldron until Hades leaves.
void MagicUpdateSmoke(void) {
    MATRIX screen;
    HadesSmokeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesSmokeParticle* particles = g_MagicParticles->smoke;
    HadesSmokeParticle* p;
    s32 i;
    s32 j;
    s32 count;
    s32 angle;
    s32 speed;

    for (i = 0; i < 200; i++) {
        p = &particles[i];
        if (p->active) {
            g_MagicSmokeDesc.frameIndex = p->frame;
            *(s32*)&g_MagicSmokeDesc.color = g_MagicSmokeColors[p->color];
            g_MagicSmokeMat.m[0][0] = g_MagicSmokeMat.m[1][1] = g_MagicSmokeMat.m[2][2] = p->scale;
            g_MagicSmokeMat.t[0] = p->x;
            g_MagicSmokeMat.t[1] = p->y;
            g_MagicSmokeMat.t[2] = p->z;
            CompMatrix(&g_MagicCauldronWorldMat, &g_MagicSmokeMat, &screen);
            SetRotMatrix(&g_MagicSmokeMat);
            SetTransMatrix(&screen);
            g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmokeDesc, g_cDb->ot, 12, g_BattlePrim);
            if (!g_BattlePaused) {
                p->x += p->vx;
                p->y += p->vy;
                p->z += p->vz;
                p->vx -= p->vx >> 4;
                p->vz -= p->vz >> 4;
                p->scale -= p->shrink;
                p->vy += p->gravity;
                if (p->frame < 5) {
                    p->gravity++;
                }
                if (p->frame >= 15 || p->scale < 0) {
                    p->active = 0;
                }
                p->frame++;
            }
        }
    }

    if (!g_BattlePaused) {
        s32 scale = 3640;

        BattleEnqueueLoadImage(&g_MagicPaletteRect, (u_long*)g_MagicPalettes[slot->frame % 15]);
        if (g_MagicFinished < 0) {
            slot->state = EFFECT_DONE;
        }
        count = rand() % 6 + 6;
        for (i = 0; i < count; i++) {
            for (j = 0; j < 200; j++) {
                if (!particles[j].active) {
                    break;
                }
            }
            if (j >= 200) {
                break;
            }
            particles[j].active = 1;
            particles[j].frame = 0;
            angle = rand() % 4096;
            speed = rand() % 90 + 180;
            particles[j].x = (rcos(angle) * speed) >> 12;
            particles[j].y = -(rand() % 30 + 28);
            particles[j].z = -((rsin(angle) * speed) >> 12);
            particles[j].shrink = rand() % 16 + 8;
            speed = rand() % 26 + 55;
            particles[j].vx = (rcos(angle) * speed) >> 12;
            particles[j].vy = -(rand() % 12 + 24);
            particles[j].vz = -((rsin(angle) * speed) >> 12);
            particles[j].gravity = rand() % 6 + 4;
            particles[j].color = rand() % 16;
            angle = rand() % 1664 + 2112;
            particles[j].scale = (scale * angle) >> 12;
        }
        slot->frame++;
    }
}

void MagicStartSmoke(void) {
    s32 i;

    g_BattleEffectSlots[g_BattleEffectCursor].state = EFFECT_DONE;
    BattleEffectRegister(MagicUpdateSmoke);
    for (i = 199; i >= 0; i--) {
        g_MagicParticles->smoke[i].active = 0;
    }
}

// Puts the model of Hades on the stage, facing the targets.
void MagicSpawnHadesModel(void) {
    HadesSmokeEffect* slot;
    EffectModelStartEvent* event;
    s32 z;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 26) {
            event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->Pos.vx = 0;
            event->Pos.vy = -440;
            z = g_MagicStageMat.t[2];
            event->Pos.vz = g_MagicStageRot.vy != 0 ? z - 875 : z + 875;
            event->RotY = g_MagicStageRot.vy;
            g_BattleModels[EFFECT_MODEL_SLOT].scale = 0xE00;
            BattleEffectRegister(MagicStartSmoke);
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

// A burst that shoots up out of the cauldron, slower and slower, and goes dark.
void MagicDrawBurst(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    HadesSmokeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    ModelRenderDesc* desc;

    if (g_MagicFinished < 0) {
        slot->state = EFFECT_DONE;
        return;
    }
    rot.vx = 0;
    rot.vy = slot->angle;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = 0;
    mat.t[1] = 0;
    mat.t[2] = 0;
    scale.vx = scale.vz = 0x1000;
    scale.vy = slot->height;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_MagicCauldronWorldMat, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);

    desc = (ModelRenderDesc*)HADES_SCRATCHPAD;
    desc->model = g_MagicBurstModel;
    desc->flags = MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = 0x80;
    desc->tpage = 0x20;
    desc->clut = 0;
    if (slot->frame >= 8) {
        desc->color -= (slot->frame - 8) * 21;
    }
    g_BattlePrim = BattleModelAddPrims(desc, g_cDb->ot, 12, g_BattlePrim);
    if (slot->frame >= 14) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        slot->angle += 0;
        slot->height += slot->heightStep;
        slot->heightStep -= slot->heightStep >> 3;
        slot->frame++;
    }
}

void MagicSpawnBursts(void) {
    HadesSmokeEffect* slot;
    HadesSmokeEffect* child;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame >= 2 && (s16)(slot->frame % 6) == 2) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->angle = 0;
            child->height = child->heightStep = 0x400;
        }
        if (g_MagicFinished < 0) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
