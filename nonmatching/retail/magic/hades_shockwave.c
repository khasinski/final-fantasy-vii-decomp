//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct HadesShockwaveSlot {
    s16 state;
    s16 frame;
    s16 pad04[5];
    s16 rotY;
    s16 pad10[2];
    s16 scaleY;
    s16 scaleVel;
    s16 pad18[4];
} HadesShockwaveSlot;

typedef struct HadesParticle24 {
    s16 active;
    u8 pad02[0x16];
} HadesParticle24;

typedef struct HadesParticlePool {
    HadesParticle24 groupA[1500];
    HadesParticle24 groupB[200];
} HadesParticlePool;

typedef struct HadesModelDesc {
    void* model;
    s32 flags;
    s16 r;
    s16 g;
    s16 b;
    s16 pad;
} HadesModelDesc;

extern HadesShockwaveSlot g_BattleEffectSlots[];
extern HadesParticlePool* g_MagicHadesPool;
extern s16 g_MagicHadesSide;
extern s32 g_MagicHadesBaseZ;
extern s32 g_MagicHadesShockwaveActive;
extern MATRIX g_MagicHadesShockwaveMat;
extern u8 g_MagicHadesShockwaveModel[];
extern u_long* g_BattleOt;
extern void* g_BattlePrim;

void MagicHadesSmokeUpdate(void);
void MagicHadesSummonUpdate(void);

void MagicHadesSmokeStart(void) {
    s32 i;

    g_BattleEffectSlots[g_BattleEffectCursor].state = EFFECT_DONE;
    BattleEffectRegister(MagicHadesSmokeUpdate);
    for (i = 199; i >= 0; i--) {
        g_MagicHadesPool->groupB[i].active = 0;
    }
}

void MagicHadesSummonStart(void) {
    HadesShockwaveSlot* slot;
    EffectModelStartEvent* event;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 26) {
            event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->Pos.vx = 0;
            event->Pos.vy = -440;
            event->Pos.vz = g_MagicHadesSide != 0 ? g_MagicHadesBaseZ - 875 : g_MagicHadesBaseZ + 875;
            event->RotY = g_MagicHadesSide;
            g_BattleModels[EFFECT_MODEL_SLOT].scale = 0xE00;
            BattleEffectRegister(MagicHadesSummonUpdate);
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

void MagicHadesShockwaveDraw(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    HadesShockwaveSlot* slot;
    HadesModelDesc* desc;

    slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_MagicHadesShockwaveActive < 0) {
        slot->state = EFFECT_DONE;
        return;
    }

    rot.vx = 0;
    rot.vy = slot->rotY;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = 0;
    mat.t[1] = 0;
    mat.t[2] = 0;
    scale.vz = 0x1000;
    scale.vx = 0x1000;
    scale.vy = slot->scaleY;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_MagicHadesShockwaveMat, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);

    desc = (HadesModelDesc*)0x1F800000;
    desc->model = g_MagicHadesShockwaveModel;
    desc->flags = 8;
    desc->r = 0;
    desc->g = 0x80;
    desc->b = 0x20;
    desc->pad = 0;
    if (slot->frame >= 8) {
        desc->g -= (slot->frame - 8) * 21;
    }

    g_BattlePrim = BattleModelAddPrims(desc, g_BattleOt + 28, 12, g_BattlePrim);
    if (slot->frame >= 14) {
        slot->state = EFFECT_DONE;
    }

    if (g_BattlePaused == 0) {
        slot->rotY += 0;
        slot->scaleY += slot->scaleVel;
        slot->scaleVel -= slot->scaleVel >> 3;
        slot->frame++;
    }
}

void MagicHadesShockwaveSpawn(void) {
    HadesShockwaveSlot* slot;
    HadesShockwaveSlot* child;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame >= 2 && (s16)(slot->frame % 6) == 2) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicHadesShockwaveDraw)];
            child->rotY = 0;
            child->scaleVel = 0x400;
            child->scaleY = 0x400;
        }
        if (g_MagicHadesShockwaveActive < 0) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
