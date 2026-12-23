//! PSYQ=3.3 CC1=2.6.3
#include "utagoe.h"

extern CVECTOR g_BattleStageFarColor;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicMouth;
extern MagicNoteEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicUpdateSong(void) {
    MagicSongEffect* effect;
    MagicNoteEffect* note;
    VECTOR path;
    s32 x;
    s32 y;
    s32 z;
    s32 random;
    s32 i;
    s16 level;

    if (g_BattlePaused) {
        return;
    }
    effect = (MagicSongEffect*)CURRENT_EFFECT;
    if (effect->frame >= 2 && effect->frame < 40) {
        for (i = 0; i < 2; i++) {
            note = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawNote)];
            note->pos = g_MagicMouth;
            note->pos.pad = 0;
            x = effect->pos.vx + rand() % effect->width - effect->radius;
            y = effect->pos.vy - rand() % effect->height + effect->rise;
            z = effect->pos.vz + rand() % effect->width - effect->radius;
            path.vx = x - g_MagicMouth.vx;
            path.vy = y - g_MagicMouth.vy;
            path.vz = z - g_MagicMouth.vz;
            note->velocity.vx = path.vx / 21;
            note->velocity.vy = path.vy / 21;
            note->velocity.vz = path.vz / 21;
            note->scale = 0;
            random = rand() % 4096 + 2048;
            note->growth = ((effect->scale * random) >> 12) / 13;
            note->swing = SquareRoot0(VectorNormal(&path, &path)) >> 5;
            note->angle = note->velocity.pad = rand() % 96 + 220;
        }
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 128;
    } else if (effect->frame >= 52) {
        level = 0x400 - (effect->frame - 52) * 128;
        if (level < 0) {
            level = 0;
        }
    } else {
        level = 0x400;
    }
    if (effect->frame == 53) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 60) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}

void MagicBeginSong(void) {
    MagicSongEffect* effect = (MagicSongEffect*)CURRENT_EFFECT;
    s32 half;

    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicMouth);
    effect = (MagicSongEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSong)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -1536;
    effect->radius = 2560;
    effect->width = 5120;
    effect->scale = 2621;
    half = -(effect->pos.vy >> 1);
    effect->rise = half;
    effect->height = half * 3;
    effect->rise <<= 1;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginSong);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x16F);
}
