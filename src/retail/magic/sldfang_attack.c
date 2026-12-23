//! PSYQ=3.3 CC1=2.6.3
#include "sldfang_slash.h"

#define CLAWS 3
#define HAND_BONE 10
#define CLAW_HEIGHT -380
#define WIDEST_DUST 1900

extern void* g_MagicPageTask;
extern s32 g_MagicTargets;
extern s32 g_MagicTarget;
extern s32 g_MagicNextSpark;
extern u_long g_MagicTextures[];

void MagicSelectPage(void);
void MagicDrawClaw(void);
void MagicDrawShortClaw(void);
void MagicAddHitSparks(void);
void MagicAddBigHitSparks(void);
void MagicClearTrails(void);

void MagicUpdateAttack(void) {
    SVECTOR center;
    MagicSlashEffect* effect;
    MagicSlashEffect* added;
    s32 trail;
    s32 i;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        if (effect->frame == 12) {
            trail = effect->trail;
            for (i = 0; i < CLAWS; i++) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClaw)];
                added->trail = trail;
                added->angle = i * 1360;
                added->radius = 120;
                added->reach = -600;
                BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[HAND_BONE],
                    &g_MagicTrailPoints[trail][0]);
                g_MagicTrailPoints[trail][0].vy = CLAW_HEIGHT;
                MagicTrailPush(&g_MagicTrails[trail], &g_MagicTrailPoints[trail][0]);
                trail++;
            }
            effect->trail = trail;
            BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x186);
        }
        if (effect->frame == 27) {
            BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &center);
            added = &g_BattleEffectSlots[BattleEffectRegister(MagicAddHitSparks)];
            added->pos.vx = effect->pos.vx;
            added->pos.vy = center.vy;
            added->pos.vz = effect->pos.vz;
            effect->startFrame = EFFECT_DONE;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&added->pos), 0x1A3);
        }
        effect->frame++;
    }
}

// Two sets of claws, the second one wider and shorter.
void MagicUpdateBigAttack(void) {
    SVECTOR center;
    MagicSlashEffect* effect;
    MagicSlashEffect* added;
    s32 trail;
    s32 i;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        if (effect->frame == 12) {
            trail = effect->trail;
            for (i = 0; i < CLAWS; i++) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClaw)];
                added->trail = trail;
                added->angle = i * 1360;
                added->radius = 120;
                added->reach = -600;
                BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[HAND_BONE],
                    &g_MagicTrailPoints[trail][0]);
                g_MagicTrailPoints[trail][0].vy = CLAW_HEIGHT;
                MagicTrailPush(&g_MagicTrails[trail], &g_MagicTrailPoints[trail][0]);
                trail++;
            }
            effect->trail = trail;
            BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x186);
        }
        if (effect->frame == 21) {
            trail = effect->trail;
            for (i = 0; i < CLAWS; i++) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShortClaw)];
                added->trail = trail;
                added->angle = i * 1360 + 1000;
                added->radius = 300;
                added->reach = -800;
                BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[HAND_BONE],
                    &g_MagicTrailPoints[trail][0]);
                g_MagicTrailPoints[trail][0].vy = CLAW_HEIGHT;
                MagicTrailPush(&g_MagicTrails[trail], &g_MagicTrailPoints[trail][0]);
                trail++;
            }
            effect->trail = trail;
        }
        if (effect->frame == 27) {
            BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &center);
            added = &g_BattleEffectSlots[BattleEffectRegister(MagicAddBigHitSparks)];
            added->pos.vx = effect->pos.vx;
            added->pos.vy = center.vy;
            added->pos.vz = effect->pos.vz;
            i = g_BattleModels[g_MagicCaster].collisionRadius + 256;
            if (i > WIDEST_DUST) {
                i = WIDEST_DUST;
            }
            added->angle = i;
            effect->startFrame = EFFECT_DONE;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&added->pos), 0x1A3);
        }
        effect->frame++;
    }
}

void MagicStartAttack(void) {
    MagicSlashEffect* effect;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    effect->trail = 0;
    g_MagicSlashLooks[0].far.r = 0x20;
    g_MagicSlashLooks[0].far.g = 0x20;
    g_MagicSlashLooks[0].far.b = 0x88;
    g_MagicSlashLooks[0].color.r = 0;
    g_MagicSlashLooks[0].color.g = 0;
    g_MagicSlashLooks[0].color.b = 8;
    g_MagicSlashLooks[0].turn = -48;
    g_MagicSlashLooks[0].step = 64;
    g_MagicSlashLooks[1].far.r = 0x28;
    g_MagicSlashLooks[1].far.g = 0x28;
    g_MagicSlashLooks[1].far.b = 0xA0;
    g_MagicSlashLooks[1].color.r = 0;
    g_MagicSlashLooks[1].color.g = 0;
    g_MagicSlashLooks[1].color.b = 8;
    g_MagicSlashLooks[1].turn = -144;
    g_MagicSlashLooks[1].step = 82;
    MagicClearTrails();
}

void MagicStartBigAttack(void) {
    MagicSlashEffect* effect;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBigAttack)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    effect->trail = 0;
    g_MagicSlashLooks[0].far.r = 0x88;
    g_MagicSlashLooks[0].far.g = 0x20;
    g_MagicSlashLooks[0].far.b = 0x20;
    g_MagicSlashLooks[0].color.r = 8;
    g_MagicSlashLooks[0].color.g = 0;
    g_MagicSlashLooks[0].color.b = 0;
    g_MagicSlashLooks[0].turn = -48;
    g_MagicSlashLooks[0].step = 64;
    g_MagicSlashLooks[1].far.r = 0xA0;
    g_MagicSlashLooks[1].far.g = 0x28;
    g_MagicSlashLooks[1].far.b = 0x28;
    g_MagicSlashLooks[1].color.r = 8;
    g_MagicSlashLooks[1].color.g = 0;
    g_MagicSlashLooks[1].color.b = 0;
    g_MagicSlashLooks[1].turn = -144;
    g_MagicSlashLooks[1].step = 82;
    MagicClearTrails();
}

void MagicStartVariant(s32 targets, s32 caster, s32 big) {
    s32 found;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
    g_MagicTargets = targets;
    for (i = 0, found = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((targets >> i) & 1) {
            found++;
            if (found == 1) {
                g_MagicTarget = i;
            }
        }
    }
    g_MagicCaster = caster;
    if (big) {
        BattleEffectRegister(MagicStartBigAttack);
    } else {
        BattleEffectRegister(MagicStartAttack);
    }
    g_MagicNextSpark = 0;
}
