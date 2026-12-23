//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

void MagicDrawAlexSmoke(SVECTOR* pos, s32 frame, s16 scale) {
    MagicSetSpriteMatrix(pos, scale, 0);
    g_MagicSmokeDesc.frameIndex = frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmokeDesc, g_cDb->ot, 12, g_BattlePrim);
}

// Rises while it goes round the middle.
void MagicUpdateSwirlSmoke(AlexSubSlot* slot) {
    s32 s;
    s32 c;

    MagicDrawAlexSmoke(&slot->pos, slot->frame, slot->scale);
    if (g_BattlePaused) {
        return;
    }
    if (++slot->frame > (u8)g_MagicSmokeAnim.frameCount) {
        slot->state = EFFECT_DONE;
        return;
    }
    slot->pos.vy += slot->vel.vy;
    s = rsin(slot->vel.vx);
    c = rcos(slot->vel.vx);
    slot->pos.vx = (c * slot->pos.vx + s * slot->pos.vz) >> 12;
    slot->pos.vz = (-s * slot->pos.vx + c * slot->pos.vz) >> 12;
}

// Smoke on three sides of the target, more and more of it.
void MagicSpawnSwirlSmoke(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    AlexSubSlot* smoke;
    s32 frame;
    s32 count;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 10) {
        count = 1;
    } else {
        frame -= 10;
        if (frame < 30) {
            count = 2;
        } else {
            frame -= 30;
            if (frame < 30) {
                count = 4;
            } else {
                count = 6;
            }
        }
    }
    for (i = 0; i < count; i++) {
        smoke = MagicNewSubEffect(MagicUpdateSwirlSmoke);
        smoke->pos.vy = 0;
        switch (rand() % 3) {
        case 0:
            smoke->pos.vx = rand() % 4000 + 2000;
            smoke->pos.vz = rand() % 12000 - 6000;
            break;
        case 1:
            smoke->pos.vx = -(rand() % 4000 + 2000);
            smoke->pos.vz = rand() % 12000 - 6000;
            break;
        case 2:
            smoke->pos.vx = rand() % 12000 - 6000;
            smoke->pos.vz = rand() % 4000 + 2000;
            break;
        }
        smoke->vel.vy = -(rand() % 80 + 20);
        smoke->vel.vx = -(rand() % 64);
        smoke->scale = rand() % 0x3800 + 0x1800;
    }
    if (++effect->frame >= 140) {
        effect->state = EFFECT_DONE;
    }
}

// A piece of the ground: tumbles, and fades out before it is gone.
void MagicUpdateDebris(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 10) {
        g_MagicDebrisModelDesc.flags = MODEL_DEPTH_CUE;
        g_MagicDebrisModelDesc.color = 0;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicDebrisModelDesc.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
            g_MagicDebrisModelDesc.color = (frame << 12) / 5;
        } else {
            effect->state = EFFECT_DONE;
            return;
        }
    }
    g_MagicDebrisWork->rotation.vx = effect->spin.axis[0] * 16;
    g_MagicDebrisWork->rotation.vy = effect->spin.axis[1] * 16;
    g_MagicDebrisWork->rotation.vz = effect->spin.axis[2] * 16;
    RotMatrix(&g_MagicDebrisWork->rotation, &g_MagicDebrisWork->matrix);
    g_MagicDebrisWork->matrix.t[0] = effect->pos.vx;
    g_MagicDebrisWork->matrix.t[1] = effect->pos.vy;
    g_MagicDebrisWork->matrix.t[2] = effect->pos.vz;
    g_MagicDebrisWork->scale.vx = g_MagicDebrisWork->scale.vy = g_MagicDebrisWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicDebrisWork->matrix, &g_MagicDebrisWork->scale);
    CompMatrix(&g_MagicView, &g_MagicDebrisWork->matrix, &g_MagicDebrisWork->matrix);
    SetRotMatrix(&g_MagicDebrisWork->matrix);
    SetTransMatrix(&g_MagicDebrisWork->matrix);
    g_MagicDebrisModelDesc.model = g_MagicDebrisModels[effect->state];
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDebrisModelDesc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused) {
        return;
    }
    effect->frame++;
    effect->pos.vx += effect->vel.vx;
    effect->pos.vy += effect->vel.vy;
    if (effect->pos.vy > 0) {
        effect->state = EFFECT_DONE;
        return;
    }
    effect->pos.vz += effect->vel.vz;
    effect->vel.vx = effect->vel.vx * 15 >> 4;
    effect->vel.vy = (effect->vel.vy * 15 >> 4) + 50;
    effect->vel.vz = effect->vel.vz * 15 >> 4;
    effect->spin.axis[0] += 8;
    effect->spin.axis[1] += 16;
    effect->spin.axis[2] += 32;
}

void MagicSpawnDebris(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    AlexEffect* debris;
    s32 i;
    s32 angle;
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 3; i++) {
        debris = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDebris)];
        debris->state = rand() % 3;
        angle = rand() % 0xE00 - 0x300;
        debris->pos.vx = rcos(angle) * 3000 >> 12;
        debris->pos.vy = rand() % 4000 + (s16)(g_BattleModels[ALEX_MODEL].rootTrans.vy - 7000);
        debris->pos.vz = (rsin(angle) * 1500 >> 12) - 500;
        speed = rand() % 70 + 80;
        debris->vel.vx = speed * rcos(angle) >> 12;
        debris->vel.vy = 0;
        debris->vel.vz = speed * rsin(angle) >> 12;
        debris->scale = rand() % 256 + 80;
    }
    if (++effect->frame >= 50) {
        effect->state = EFFECT_DONE;
    }
}

// Sinks to the ground.
void MagicUpdateFallingSmoke(AlexSubSlot* slot) {
    MagicDrawAlexSmoke(&slot->pos, slot->frame, slot->scale);
    if (!g_BattlePaused) {
        if (++slot->frame >= (u8)g_MagicSmokeAnim.frameCount) {
            slot->state = EFFECT_DONE;
        } else {
            slot->pos.vy += 130;
        }
    }
}

s32 MagicSpawnFallingSmoke(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    AlexSubSlot* smoke;
    s32 i;
    s32 angle;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 4; i++) {
        smoke = MagicNewSubEffect(MagicUpdateFallingSmoke);
        angle = rand() & 0x7FF;
        smoke->pos.vx = rcos(angle) * 3000 >> 12;
        smoke->pos.vy = rand() % 5000 - 6000;
        smoke->pos.vz = (rsin(angle) * 1500 >> 12) - 500;
        smoke->scale = rand() % 0x3000 + 0x1000;
    }
    if (++effect->frame >= 45) {
        effect->state = EFFECT_DONE;
    }
}
