//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 startFrame; // frame of the spawner, so that all pieces end together
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    u8 rotX;
    u8 rotY;
    u8 rotZ;
    u8 pad17;
    s16 scale;
    s16 pad1A[3];
} TuponDustEffect;

extern TuponDustEffect g_BattleEffectSlots[];

// One piece of the column of dust: it turns, sinks and shrinks for 15 frames, and spreads out when the column ends.
void MagicDrawTuponDust(void) {
    TuponDustEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t = frame + effect->startFrame;
    s32 scale;

    if (t >= COLUMN_FRAMES) {
        t -= COLUMN_FRAMES;
        if (t < COLUMN_FADE_FRAMES) {
            t = (t << 12) / COLUMN_FADE_FRAMES;
            g_MagicDustModel.color = t;
            scale = (effect->scale * (((TuponEase(t, 3) * 0x1000) >> 12) + 0x1000)) >> 12;
            g_MagicDustWork->scale.vx = g_MagicDustWork->scale.vz = scale;
            g_MagicDustWork->scale.vy = effect->scale;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    } else {
        t = frame;
        if (t < 5) {
            t = (t << 12) / 5;
            g_MagicDustModel.color = 0x1000 - t;
        } else {
            t -= 5;
            if (t < 5) {
                g_MagicDustModel.color = 0;
            } else {
                t = frame - 10;
                if (t < 5) {
                    t = (t << 12) / 5;
                    g_MagicDustModel.color = t;
                } else {
                    effect->startFrame = EFFECT_DONE;
                    return;
                }
            }
        }
        t = (effect->frame << 12) / 15;
        scale = (effect->scale * (((t * -0x800) >> 12) + 0x1000)) >> 12;
        g_MagicDustWork->scale.vx = g_MagicDustWork->scale.vy = g_MagicDustWork->scale.vz = scale;
    }
    g_MagicDustWork->rot.vx = effect->rotX << 4;
    g_MagicDustWork->rot.vy = effect->rotY << 4;
    g_MagicDustWork->rot.vz = effect->rotZ << 4;
    RotMatrixYXZ(&g_MagicDustWork->rot, &g_MagicDustWork->mat);
    ScaleMatrix(&g_MagicDustWork->mat, &g_MagicDustWork->scale);
    g_MagicDustWork->mat.t[0] = effect->pos.vx;
    g_MagicDustWork->mat.t[1] = effect->pos.vy;
    g_MagicDustWork->mat.t[2] = effect->pos.vz;
    CompMatrix(&g_MagicView, &g_MagicDustWork->mat, &g_MagicDustWork->mat);
    SetRotMatrix(&g_MagicDustWork->mat);
    SetTransMatrix(&g_MagicDustWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDustModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy += effect->vel.vy;
        effect->rotY += 16;
    }
}

// Spawns dust at a rate (8.8 pieces per frame) that grows for 60 frames.
void MagicSpawnTuponDust(void) {
    TuponDustEffect* effect = CURRENT_EFFECT;
    TuponDustEffect* child;
    s32 frame;
    s32 t;
    s32 rate;
    s32 height;
    s32 size;
    s32 angle;
    s32 radius;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < COLUMN_GROW_FRAMES) {
            t = (frame << 12) / COLUMN_GROW_FRAMES;
            rate = ((t * 0x80) >> 12) + 0x80;
            height = t;
            size = ((height * 0xC00) >> 12) + 0x400;
        } else {
            frame -= COLUMN_GROW_FRAMES;
            if (frame < 25) {
                rate = 0x100;
                height = 0x1000;
                size = 0x1000;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
        for (rate += (rate * effect->frame) & 0xFF; rate >= 0x100; rate -= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTuponDust)];
            child->startFrame = effect->frame;
            angle = rand() & 0xFFF;
            radius = rand() % 300;
            child->pos.vx = (radius * rsin(angle)) >> 12;
            child->pos.vy = ((rand() % 4000 - 8000) * height) >> 12;
            child->pos.vz = (radius * rcos(angle)) >> 12;
            child->vel.vy = ((rand() % 20 + 30) * height) >> 12;
            child->rotX = (rand() % 64 - 32) >> 4;
            child->rotY = rand();
            child->rotZ = (rand() % 64 - 32) >> 4;
            child->scale = ((rand() % 512 + 0x700) * size) >> 12;
        }
        effect->frame++;
    }
}
