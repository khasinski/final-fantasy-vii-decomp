//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "magic/sennkoku.h"
#include "battle/battle.h"

// Death Sentence (死の宣告 / Sennkoku) and Roulette (ルーレット / Roulette).

// Hit timeline, in frames of the effect slot.
#define START_EVENT_FRAME 1
#define SOUND_FRAME 17
#define END_EVENT_FRAME 32
#define APPLY_FRAME 36
#define TIMELINE_LENGTH 50

// Roulette pointer spin.
#define SPIN_STEPS 48
#define POINTER_WIDTH 24
#define POINTER_HEIGHT 16
#define PHASE_HIT_EVENT 10
#define PHASE_END 45

#define SENNKOKU_PAGE_SIZE 0xC000

// sennkoku_mode
#define MODE_DEATH_SENTENCE 0
#define MODE_ROULETTE 1

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    u16 RotY;
    char pad[0x12];
} SennkokuData;

// Scratchpad layout while drawing the pointer.
typedef struct {
    char pad0[4];
    s32 p;
    char pad1[4];
    s32 flag;
    char pad2[0x20];
    SVECTOR pos;
    char pad3[0x78];
    DVECTOR corner[4];
} SennkokuScratch;

extern SennkokuData g_BattleEffectSlots[];
extern u16 g_BattleSennkokuTargetMask;
extern u16 g_BattleSennkokuCandidateMask;

static void SennkokuMainSetup(s32 targetMask);

// TIM uploaded on setup
u_long sennkoku_image[] = {
#include "magic_sennkoku/sennkoku_image.inc"
};
u_long sennkoku_effect_model[] = {
#include "magic_sennkoku/sennkoku_effect_model.inc"
};
// frames per cursor step; slows towards the end
s32 sennkoku_spin_delay_table[48] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 2, 2, 3, 3, 4, 4, 6, 6,
};
u8 sennkoku_prim_buffer[2][SENNKOKU_PAGE_SIZE];
void* sennkoku_buffer_ptr;
SennkokuData* sennkoku_flip_effect; // slot running SennkokuDoubleBufferFlip
s32 sennkoku_candidate_mask;
s32 sennkoku_target_mask;
s32 sennkoku_target_unit; // first set bit of the target mask
s32 sennkoku_mode;
s32 sennkoku_candidate_units[NUM_BATTLE_ACTOR];
s32 sennkoku_cursor;
s32 sennkoku_candidate_count;
s32 sennkoku_step;
s32 sennkoku_step_delay;
s32 sennkoku_phase;

// Never registered: the effect draws into the battle's own primitive buffer.
static void SennkokuDoubleBufferFlip(void) {
    u8* buf;

    buf = sennkoku_prim_buffer[1];
    if (g_dbIndex == 0) {
        buf = sennkoku_prim_buffer[0];
    }
    sennkoku_buffer_ptr = buf;
    if (g_BattleEffectCount < 2) {
        *(s32*)sennkoku_flip_effect = EFFECT_DONE;
    }
}

EffectModel* MAGIC_DeathSentence(s32 targetMask, s32 callbackArg) {
    sennkoku_mode = MODE_DEATH_SENTENCE;
    SennkokuMainSetup(targetMask);
    return (EffectModel*)sennkoku_effect_model;
}

EffectModel* MAGIC_Roulette(s32 targetMask, s32 callbackArg) {
    sennkoku_mode = MODE_ROULETTE;
    SennkokuMainSetup(targetMask);
    return (EffectModel*)sennkoku_effect_model;
}

static void SennkokuHitTimeline(void) {
    SennkokuData* effect;
    EffectModelStartEvent* event;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (effect->AnimationFrame == START_EVENT_FRAME) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->Pos;
        event->RotY = effect->RotY;
    } else if (effect->AnimationFrame == SOUND_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->Pos), SFX_1A4);
    } else if (effect->AnimationFrame == END_EVENT_FRAME) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }

    if (effect->AnimationFrame >= TIMELINE_LENGTH) {
        effect->StartFrame = EFFECT_DONE;
    }
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == APPLY_FRAME) {
            BattleQueueTargetImpact(sennkoku_target_unit);
        }
        effect->AnimationFrame++;
    }
}

static void SennkokuRouletteSpinTick(void) {
    SennkokuScratch* scratch;
    SennkokuData* effect;
    SennkokuData* hit;
    POLY_FT4* prim;
    s32 unit;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    scratch = (SennkokuScratch*)getScratchAddr(0);
    if (sennkoku_phase == 0 && g_BattlePaused == 0) {
        sennkoku_step_delay--;
        if (sennkoku_step_delay <= 0) {
            sennkoku_cursor++;
            if (sennkoku_cursor >= sennkoku_candidate_count) {
                sennkoku_cursor = 0;
            }
            sennkoku_step++;
            if (sennkoku_step >= SPIN_STEPS) {
                if (sennkoku_target_unit == sennkoku_candidate_units[sennkoku_cursor]) {
                    sennkoku_phase = 1;
                }
                sennkoku_step_delay = sennkoku_spin_delay_table[SPIN_STEPS - 1];
            } else {
                sennkoku_step_delay = sennkoku_spin_delay_table[sennkoku_step];
            }
            unit = sennkoku_candidate_units[sennkoku_cursor];
            BattleGetPartPosition(unit, g_BattleModels[unit].boneIndices[0], &scratch->pos);
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&scratch->pos), SFX_1E3);
        }
    }

    unit = sennkoku_candidate_units[sennkoku_cursor];
    g_BattleSennkokuTargetMask = sennkoku_target_mask;
    g_BattleSennkokuCandidateMask = sennkoku_candidate_mask;
    BattleGetPartPosition(unit, g_BattleModels[unit].boneIndices[0], &scratch->pos);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(&scratch->pos, (s32*)&scratch->corner[0], &scratch->p, &scratch->flag);
    scratch->corner[1] = scratch->corner[2] = scratch->corner[3] = scratch->corner[0];

    // The pointer is a 24x16 sprite beside the unit, mirrored for the enemy side. Each word below packs
    // (u, v, clut) for vertex 0, (u, v, tpage) for vertex 1 and (u, v) for vertices 2 and 3.
    prim = g_BattlePrim;
    if (unit < START_ENEMY) {
        scratch->corner[0].vx -= POINTER_WIDTH;
        scratch->corner[2].vx -= POINTER_WIDTH;
        *(u32*)&prim->u0 = 0x78480018;
        *(u32*)&prim->u1 = 0x4D0000;
        *(u32*)&prim->u2 = 0x1018;
        *(u32*)&prim->u3 = 0x1000;
    } else {
        scratch->corner[1].vx += POINTER_WIDTH;
        scratch->corner[3].vx += POINTER_WIDTH;
        *(u32*)&prim->u0 = 0x78480000;
        *(u32*)&prim->u1 = 0x4D0018;
        *(u32*)&prim->u2 = 0x1000;
        *(u32*)&prim->u3 = 0x1018;
    }
    scratch->corner[2].vy += POINTER_HEIGHT;
    scratch->corner[3].vy += POINTER_HEIGHT;
    *(u32*)&prim->x0 = *(u32*)&scratch->corner[0];
    *(u32*)&prim->x1 = *(u32*)&scratch->corner[1];
    *(u32*)&prim->x2 = *(u32*)&scratch->corner[2];
    *(u32*)&prim->x3 = *(u32*)&scratch->corner[3];
    setlen(prim, 9);
    *(u32*)&prim->r0 = 0x808080;
    prim->code = 0x2E; // POLY_FT4, semi-transparent
    addPrim(&g_cDb->ot[3], prim);
    prim++;
    g_BattlePrim = prim;

    if (sennkoku_phase != 0) {
        if (sennkoku_phase == PHASE_HIT_EVENT) {
            hit = &g_BattleEffectSlots[BattleEffectRegister(SennkokuHitTimeline)];
            hit->Pos = effect->Pos;
            hit->RotY = effect->RotY;
        }
        if (sennkoku_phase >= PHASE_END) {
            effect->StartFrame = EFFECT_DONE;
        }
        sennkoku_phase++;
    }
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void SennkokuStartTask(void) {
    SennkokuData* slots;
    SennkokuData* spin;
    u32 candidates;
    s32 count;
    s32 i;

    g_BattleEffectSlots[g_BattleEffectCursor].StartFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    if (sennkoku_mode != MODE_DEATH_SENTENCE) {
        spin = &slots[BattleEffectRegister(SennkokuRouletteSpinTick)];
        BattleGetPartPosition(sennkoku_target_unit, g_BattleModels[sennkoku_target_unit].boneIndices[10], &spin->Pos);
        spin->RotY = g_BattleModels[sennkoku_target_unit].rootRot.vy;

        // every unit in the battle that is not downed
        candidates = g_BattleData.targetableMask & ~g_BattleData.downedActors;
        sennkoku_candidate_mask = candidates;
        count = 0;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if (candidates & (1 << i)) {
                sennkoku_candidate_units[count++] = i;
            }
        }
        sennkoku_candidate_count = count;
        sennkoku_cursor = rand() % count;
        sennkoku_step = 0;
        sennkoku_phase = 0;
        sennkoku_step_delay = sennkoku_spin_delay_table[0];
    } else {
        spin = &slots[BattleEffectRegister(SennkokuHitTimeline)];
        BattleGetPartPosition(sennkoku_target_unit, g_BattleModels[sennkoku_target_unit].boneIndices[10], &spin->Pos);
        spin->RotY = g_BattleModels[sennkoku_target_unit].rootRot.vy;
    }
}

static void SennkokuMainSetup(s32 targetMask) {
    s32 i;
    s32 count;

    BattleSetLoadTimToVram(sennkoku_image, 0, 0, 0);
    sennkoku_target_mask = targetMask;
    i = 0;
    count = 0;
    for (; i < NUM_BATTLE_ACTOR; i++) {
        if ((targetMask >> i) & 1) {
            count++;
            if (count == 1) {
                sennkoku_target_unit = i;
            }
        }
    }
    BattleEffectRegister(SennkokuStartTask);
}
