//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// What BattleEventQueuePush returns for BATTLE_EVENT_TARGET_SEQUENCE: one hit of the attack.
typedef struct {
    s16 slot;
    s16 pad2[7];
    s16 hit;
} MagicHitEvent;

// The airship drops bombs over the targets, then a last charge goes off in a white flash.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a flame: its rotation
    s16 pad14[6];
} MagicBombEffect;

#define FLASH_FRAMES 16
#define SMOKE_DELAY 2 // the bomb leaves its smoke behind
#define BOMB_FRAMES 10
#define BLAST_FRAMES 20
#define LAST_CHARGE 140
#define RAID_FRAMES 170
#define PLAY_SOUND(op, sound)                                                                                          \
    g_AkaoCmd.opcode = op;                                                                                             \
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;                                                                             \
    g_AkaoCmd.params[1] = sound;                                                                                       \
    AkaoExec();

extern MagicBombEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTargetPos;
extern s16 g_MagicTargets;
extern s8 g_BattleMenuLocked;
extern void* g_BattlePrim;
extern s16 g_MagicFlashLevel;
extern SpriteRenderDesc g_MagicFlame;
extern VECTOR g_MagicFlameScale;
extern s32 g_MagicFlameFrameCount;
extern SpriteRenderDesc g_MagicSmoke;
extern s32 g_MagicSmokeFrameCount;
extern VECTOR g_MagicBombScale;
extern ModelRenderDesc g_MagicBomb;
extern SVECTOR g_MagicBombAngles;
extern ModelRenderDesc g_MagicBlast;
extern SVECTOR g_MagicBlastAngles;
extern VECTOR g_MagicBlastScale;

void BattleMatrixOrthonormalize(MATRIX* m);

extern u8 g_BattleTargetSlots[];
extern s16 g_MagicHits;
extern u_long g_MagicTexture[];

void MagicDrawFlash(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashLevel, g_MagicFlashLevel, g_MagicFlashLevel);
    if (!g_BattlePaused) {
        g_MagicFlashLevel -= 15;
        if (++effect->frame == FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlame(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;

    RotMatrixYXZ(&effect->velocity, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    BattleMatrixOrthonormalize(&view);
    ScaleMatrix(&view, &g_MagicFlameScale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicFlame.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicFlameFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnFlames(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MagicBombEffect* flame;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 3; i++) {
        angle = rand() % 4096;
        flame = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
        flame->pos.vx = g_MagicTargetPos.vx;
        flame->pos.vy = g_MagicTargetPos.vy;
        flame->pos.vz = g_MagicTargetPos.vz;
        flame->pos.vx += (rsin(angle) * 1000) >> 12;
        flame->pos.vz += (rcos(angle) * 1000) >> 12;
        flame->velocity.vx = -500 - rand() % 500;
        flame->velocity.vy = angle;
        flame->velocity.vz = 0;
    }
    if (++effect->frame == FLASH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawSmoke(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= SMOKE_DELAY) {
        BattleSetBillboardMatrix(&effect->pos, 0x1C00, 0);
        g_MagicSmoke.frameIndex = effect->frame - SMOKE_DELAY;
        level = 0x20;
        if (effect->frame == SMOKE_DELAY) {
            level = 0x80;
        }
        g_MagicSmoke.color.r = g_MagicSmoke.color.g = g_MagicSmoke.color.b = level;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicSmokeFrameCount + SMOKE_DELAY) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBomb(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MagicBombEffect* child;
    MATRIX matrix;
    MATRIX direction;
    MATRIX view;

    BattleMatrixFromDirection(&effect->velocity, &direction);
    RotMatrixYXZ(&g_MagicBombAngles, &matrix);
    MulMatrix0(&direction, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicBombScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBomb, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy -= 60;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        if (++effect->frame == BOMB_FRAMES) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBlast(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;

    RotMatrix(&g_MagicBlastAngles, &matrix);
    g_MagicBlastScale.vx = g_MagicBlastScale.vz = (BLAST_FRAMES - effect->frame) * 1600;
    ScaleMatrix(&matrix, &g_MagicBlastScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two passes of the airship: bombs for each, the hits while they land, then the last charge.
void MagicUpdateRaid(void) {
    MagicBombEffect* effect = CURRENT_EFFECT;
    MagicBombEffect* child;
    MagicHitEvent* event;
    s32 slot;
    s16 hit;
    SVECTOR unused;
    SVECTOR goal;
    MATRIX unusedMatrix;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 53) {
        PLAY_SOUND(AKAO_PLAY_SLOT1, 0x21B);
    }
    if (effect->frame == 69 || effect->frame == 111) {
        PLAY_SOUND(AKAO_PLAY_SLOT2, 0x223);
    }
    if (((effect->frame >= 60 && effect->frame < 90) || (effect->frame >= 102 && effect->frame < 132)) &&
        effect->frame % 3 != 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBomb)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        angle = rand() % 4096;
        child->pos.vx += (rsin(angle) * 1000) >> 12;
        child->pos.vz += (rcos(angle) * 1000) >> 12;
        goal.vx = g_MagicTargetPos.vx;
        goal.vy = g_MagicTargetPos.vy;
        goal.vz = g_MagicTargetPos.vz;
        if (rand() % 3 == 0) {
            angle = rand() % 4096;
            goal.vx += (rsin(angle) * 4000) >> 12;
            goal.vz += (rcos(angle) * 4000) >> 12;
        } else {
            goal.vx += rand() % 3000 - 1500;
            goal.vz += rand() % 3000 - 1500;
        }
        child->velocity.vx = (goal.vx - child->pos.vx) / BOMB_FRAMES;
        child->velocity.vy = 600;
        child->velocity.vz = (goal.vz - child->pos.vz) / BOMB_FRAMES;
    }
    if (((effect->frame >= 69 && effect->frame < 96) || (effect->frame >= 111 && effect->frame < 138)) &&
        effect->frame % 3 == 0) {
        event = (MagicHitEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
        hit = g_MagicHits;
        slot = g_BattleTargetSlots[hit];
        event->hit = hit;
        g_MagicHits++;
        event->slot = slot;
    }
    if (effect->frame == LAST_CHARGE) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = g_MagicTargetPos.vx;
        child->pos.vy = g_MagicTargetPos.vy;
        child->pos.vz = g_MagicTargetPos.vz;
        BattleEffectRegister(MagicDrawFlash);
        BattleEffectRegister(MagicSpawnFlames);
        PLAY_SOUND(AKAO_PLAY_SLOT2, 0x7C);
    }
    if (effect->frame == LAST_CHARGE) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == RAID_FRAMES) {
        g_BattleMenuLocked = 0;
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicBombEffect* effect;
    SVECTOR* pos;
    SVECTOR* first;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRaid)];
    BattleEntityGetCenter(targets, &g_MagicTargetPos);
    first = &g_BattleModels->rootTrans;
    pos = (SVECTOR*)((u8*)first + caster * sizeof(BattleModel));
    effect->pos.vx = pos->vx;
    effect->pos.vy = pos->vy;
    effect->pos.vz = pos->vz;
    effect->pos.vy = -4000;
    g_BattleMenuLocked = 1;
}
