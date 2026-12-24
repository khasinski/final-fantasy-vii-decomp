//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"
#include "effect_prims.h"

extern CVECTOR g_MagicOrbBaseColor;
extern SpriteRenderDesc g_MagicOrbDesc;
extern Vahamut2GroundWork* g_MagicOrbWork;
extern ModelRenderDesc g_MagicBallDesc;

// An orb that lights up on its way to the mouth
void MagicDrawEnergyOrb(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 p;

    if (frame < 10) {
        p = (frame << 12) / 10;
        SetFarColor(0, 0, 0);
        DpqColor(&g_MagicOrbBaseColor, 0x1000 - p, &g_MagicOrbDesc.color);
    } else {
        frame -= 10;
        if (frame < 10) {
            *(u32*)&g_MagicOrbDesc.color = FT4_GREY_TRANS;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    MagicSetSpriteMatrix(&effect->pos, effect->scale, 0);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicOrbDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
}

// The orbs come from all sides and meet in front of the mouth of the dragon.
void MagicSpawnEnergyOrbs(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    Vahamut2Effect* child;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawEnergyOrb)];
            g_MagicOrbWork->rotation.vx = rand() & 0xFFF;
            g_MagicOrbWork->rotation.vy = -0x400;
            g_MagicOrbWork->rotation.vz = rand() % 0x300;
            RotMatrixYXZ(&g_MagicOrbWork->rotation, &g_MagicOrbWork->matrix);
            // The distance takes the place of the rotation.
            g_MagicOrbWork->rotation.vx = rand() % 2000 + 3000;
            g_MagicOrbWork->rotation.vy = 0;
            g_MagicOrbWork->rotation.vz = 0;
            ApplyMatrixSV(&g_MagicOrbWork->matrix, &g_MagicOrbWork->rotation, &g_MagicOrbWork->rotation);
            child->pos.vx = g_MagicChargePos.vx + g_MagicOrbWork->rotation.vx;
            child->pos.vy = g_MagicChargePos.vy + g_MagicOrbWork->rotation.vy;
            child->pos.vz = g_MagicChargePos.vz + g_MagicOrbWork->rotation.vz;
            child->velocity.vx = -g_MagicOrbWork->rotation.vx / 20;
            child->velocity.vy = -g_MagicOrbWork->rotation.vy / 20;
            child->velocity.vz = -g_MagicOrbWork->rotation.vz / 20;
            child->scale = rand() % 0x300 + 0x300;
        }
        if (++effect->frame >= 22) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The ball in which the energy gathers
void MagicDrawChargeBall(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;
    s32 scale;

    if (frame < 37) {
        t = (frame << 12) / 37;
        scale = (t * 0x800) >> 12;
    } else {
        frame -= 37;
        if (frame < 10) {
            t = (frame << 12) / 10;
            scale = ((t * 0x1800) >> 12) + 0x800;
        } else {
            frame -= 10;
            if (frame < 15) {
                t = (frame << 12) / 15;
                scale = (-(t * 0x1800) >> 12) + 0x2000;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    MagicSetSpriteMatrix(&g_MagicChargePos, (s16)scale, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicBallDesc, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
