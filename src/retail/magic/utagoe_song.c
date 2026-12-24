//! PSYQ=3.3 CC1=2.6.3
#include "utagoe.h"

extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicMouth;
extern MagicNoteEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];
extern SpriteRenderDesc g_MagicNote;

void MagicSelectPage(void);

// A note swings on its way from the mouth to the targets, grows and fades.
void MagicDrawNote(void) {
    MagicNoteEffect* effect = CURRENT_EFFECT;
    u8 level;
    s32 offset;

    if (effect->frame >= 14) {
        level = -0x80 - (effect->frame - 14) * 16;
    } else {
        level = 0x80;
    }
    g_MagicNote.color.r = g_MagicNote.color.g = g_MagicNote.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicNote, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 22) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        offset = ((effect->swing * rsin(effect->angle)) >> 12) - effect->pos.pad;
        effect->pos.vy -= offset;
        effect->pos.pad = offset;
        effect->swing += effect->swing >> 4;
        effect->angle += effect->velocity.pad;
        if (effect->frame < 13) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

// Two notes a frame; the stage is dark while they fly.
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

// Waits one frame, then sets the box around the targets.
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
