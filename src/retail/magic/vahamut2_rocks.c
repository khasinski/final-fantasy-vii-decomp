//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

extern ModelRenderDesc g_MagicRockDesc;
extern s32* g_MagicRockModels[3];
extern Vahamut2ModelWork* g_MagicRockWork;
extern SVECTOR* g_MagicRockSpot;

// Darkens by one fade and then by another one.
static inline s32 AddFade(s32 fade, s32 other) {
    return 0x1000 - (((0x1000 - fade) * (0x1000 - other)) >> 12);
}

void MagicDrawRock(void) {
    Vahamut2Effect* effect = SELF;
    s32 frame = effect->frame;

    if (frame < 20) {
        g_MagicRockDesc.flags = MODEL_DEPTH_CUE;
        g_MagicRockDesc.color = 0;
    } else {
        frame -= 20;
        if (frame < 5) {
            g_MagicRockDesc.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
            g_MagicRockDesc.color = (frame << 12) / 5;
        } else {
            effect->state = -1;
            return;
        }
    }
    if (effect->fade) {
        g_MagicRockDesc.color = AddFade(g_MagicRockDesc.color, effect->fade);
    }
    g_MagicRockWork->rotation.vx = effect->spin.x;
    g_MagicRockWork->rotation.vy = effect->spin.y;
    g_MagicRockWork->rotation.vz = effect->spin.z;
    RotMatrixYXZ(&g_MagicRockWork->rotation, &g_MagicRockWork->matrix);
    g_MagicRockWork->matrix.t[0] = effect->pos.vx;
    g_MagicRockWork->matrix.t[1] = effect->pos.vy;
    g_MagicRockWork->matrix.t[2] = effect->pos.vz;
    g_MagicRockWork->scale.vx = g_MagicRockWork->scale.vy = g_MagicRockWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicRockWork->matrix, &g_MagicRockWork->scale);
    CompMatrix(&g_MagicView, &g_MagicRockWork->matrix, &g_MagicRockWork->matrix);
    SetRotMatrix(&g_MagicRockWork->matrix);
    SetTransMatrix(&g_MagicRockWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicRockDesc.model = g_MagicRockModels[effect->state];
    g_BattlePrim = BattleModelAddPrims(&g_MagicRockDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        if (effect->pos.vy > 0) {
            effect->state = -1;
            return;
        }
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 50;
        effect->spin.x += 8;
        effect->spin.y += 32;
        effect->spin.z += 48;
    }
}

// Rocks fall from the rising ground.
void MagicSpawnRocks(void) {
    Vahamut2Effect* effect = SELF;
    Vahamut2Effect* child;
    s32 frame;
    s32 height;
    s32 count;
    s32 fade;
    s32 angle;
    s32 speed;
    s32 i;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 25) {
            height = frame * -111;
            count = 5;
            fade = 0;
        } else {
            frame -= 25;
            if (frame < 20) {
                effect->frame++;
                return;
            }
            frame -= 20;
            if (frame < 75) {
                height = -(frame * 200);
                count = 1;
                fade = 0x200;
            } else {
                effect->state = -1;
                return;
            }
        }
        for (i = 0; i < count; i++) {
            child = NEW_PART(MagicDrawRock);
            child->state = rand() % 3;
            angle = rand() & 0xFFF;
            g_MagicRockSpot->vx = (rsin(angle) * 4000) >> 12;
            g_MagicRockSpot->vz = (rcos(angle) * 4000) >> 12;
            // From here on it is the distance from the middle, and the direction of the flight.
            angle = rand() & 0xFFF;
            child->pos.vx = (g_MagicRockSpot->vx * angle) >> 12;
            child->pos.vy = height + (((0x1000 - angle) * 4000) >> 12);
            child->pos.vz = (g_MagicRockSpot->vz * angle) >> 12;
            speed = rand() % 100;
            child->velocity.vx = (speed * rsin(angle)) >> 12;
            child->velocity.vy = 0;
            child->velocity.vz = (speed * rcos(angle)) >> 12;
            child->scale = rand() % 256 + 0x100;
            *(u32*)&child->spin = rand() & 0xFFFFFF;
            child->fade = fade;
        }
        effect->frame++;
    }
}
