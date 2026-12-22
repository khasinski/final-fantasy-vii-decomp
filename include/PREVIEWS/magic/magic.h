#ifndef MAGIC_H
#define MAGIC_H

#include <game.h>

// Public interface of the MAGIC/*.BIN effect overlays, consumed by battle.
// Every overlay is loaded to 0x801B0000, so at most one is ever resident.

// An overlay entrypoint, as stored in battle's dispatch tables. The result
// form is for the limit break table, whose caller keeps the returned v0.
typedef void (*MagicEntry)(s32 targetMask, s32 callbackArg);
typedef s32 (*MagicEntryResult)(s32 targetMask, s32 callbackArg);

typedef struct {
    s32 numOffsets;
    s32 offsets[1]; // numOffsets byte offsets from the start of the file
} EffectModelHeader;

// A variable-length model file; header.offsets are byte offsets into bytes.
typedef union {
    EffectModelHeader header;
    u8 bytes[1];
} EffectModel;

#define EFFECT_MODEL_SKELETON 0 // index into EffectModelHeader.offsets

void MAGIC_Fire(s32 targetMask, s32 callbackArg);
void MAGIC_Faira(s32 targetMask, s32 callbackArg);
void MAGIC_Brizad(s32 targetMask, s32 callbackArg);
void MAGIC_Brizara(s32 targetMask, s32 callbackArg);
void MAGIC_Thunder(s32 targetMask, s32 callbackArg);
void MAGIC_Thundera(s32 targetMask, s32 callbackArg);
void MAGIC_Barrier(s32 targetMask, s32 callbackArg);
void MAGIC_MBarrier(s32 targetMask, s32 callbackArg);
void MAGIC_Refrec(s32 targetMask, s32 callbackArg);
void MAGIC_Lv5Death(s32 targetMask, s32 callbackArg);

// Summons
EffectModel* MAGIC_Choco0(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Vahamut(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Odin2(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Odin1(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Hades(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Titan(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Riva(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Siva(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Ifleet(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Lamu(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Phoenix(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Kujata(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Tupon(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Alex(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Vahamut2(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Vahamut0(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Debucho(s32 targetMask, s32 callbackArg);
void MAGIC_Knights(s32 targetMask, s32 callbackArg);

// Other effects that bring a model along. DEATH.BIN, RAISE.BIN and CONF.BIN
// serve several commands.
EffectModel* MAGIC_Death(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_DeathItem(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_DeathLimit(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_ToySoldier(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_MogDance(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Joker1(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Raise(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Araise(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_AngelWhisper(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_EnemyRaise(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Chocobuckle(s32 targetMask, s32 callbackArg);
EffectModel* MAGIC_Confu(s32 targetMask, s32 callbackArg);

// The versions of the third level spells that hit all targets
void MAGIC_Faiga2(s32 targetMask, s32 callbackArg);
void MAGIC_Brizaga2(s32 targetMask, s32 callbackArg);
void MAGIC_Thundaga2(s32 targetMask, s32 callbackArg);
void MAGIC_Bioga2(s32 targetMask, s32 callbackArg);
void MAGIC_Graviga2(s32 targetMask, s32 callbackArg);
void MAGIC_CoinThrow(s32 targetMask, s32 callbackArg);

// Extra entry points an effect can have for ANIM_OP_EFFECT_STEP
void MAGIC_EffectStep0(s32 targetMask, s32 callbackArg);
void MAGIC_EffectStep1(s32 targetMask, s32 callbackArg);
void MAGIC_EffectStep2(s32 targetMask, s32 callbackArg);
void MAGIC_EffectStep3(s32 targetMask, s32 callbackArg);
void MAGIC_EffectStep4(s32 targetMask, s32 callbackArg);
void MAGIC_EffectStep5(s32 targetMask, s32 callbackArg);
void MAGIC_EffectStep6(s32 targetMask, s32 callbackArg);

#endif
