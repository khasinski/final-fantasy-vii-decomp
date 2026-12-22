#ifndef MAGIC_H
#define MAGIC_H

#include <game.h>

// Public interface of the MAGIC/*.BIN effect overlays, consumed by battle.
// Every overlay is loaded to 0x801A0000, so at most one is ever resident.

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
void MAGIC_Gravide(s32 targetMask, s32 caster);
void MAGIC_Riva(s32 targetMask, s16 caster); // summon

// Limit breaks and enemy attacks
void MAGIC_Blaver(s32 targetMask, s32 caster);
void MAGIC_Hvshot(s32 targetMask, s32 caster);
void MAGIC_Iyashi(s32 targetMask, s32 caster);
void MAGIC_Kyogiri(s32 targetMask, s32 caster);
void MAGIC_Laser(s32 targetMask, s32 caster);
void MAGIC_Threat(s32 targetMask, s32 caster);

// Called by the battle code, but not on the disc

#endif
