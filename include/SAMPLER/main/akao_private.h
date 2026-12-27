#ifndef AKAO_PRIVATE_H
#define AKAO_PRIVATE_H

#include "common.h"
#include "game.h"
#include "libspu.h"
#include "akao.h"

#define AKAO_INSTR_COUNT 192
#define AKAO_INSTR_LOADED 128 // read from the INSTR.DAT file
#define AKAO_INSTR_DEFAULT 20 // before the sequence picks one
#define AKAO_NUM_CHANNELS 64
#define AKAO_NUM_VOICES 24
#define AKAO_FIRST_SFX_CHANNEL 24 // the channels after the music ones play on voices 16 to 23
#define AKAO_FIRST_SFX_VOICE 16   // sound effects take the last voices from the music
#define AKAO_NUM_SFX_VOICES 8
#define AKAO_COMMAND_QUEUE_SIZE 16

#define AKAO_VOICES_ALL 0xFFFFFF
#define AKAO_VOICES_SFX 0xFF0000
#define AKAO_VOICES_MENU 0x030000 // slot 3
#define AKAO_VOICES_NO_MENU 0xFC0000
#define AKAO_VOICES_ODD 0xAAAAAA

#define AKAO_MUSIC_SIZE 0x8000 // longest sequence
#define AKAO_EFFECTS_SIZE 0x8000
#define AKAO_EFFECTS_SEQ 0x1000 // the sequences start after the offset table
#define AKAO_NO_MUSIC 0xFFFF
#define AKAO_NO_SEQUENCE 0xFFFF
#define AKAO_TIMER_TARGET 17361 // root counter 2 ticks per sequencer update

// AkaoChannel.length: ticks to the next note and to key off
#define AKAO_LENGTH(note, keyOff) (((keyOff) << 8) | (note))

typedef struct {
    u32 addr;
    u32 loopAddr;
    u8 ar;
    u8 dr;
    u8 sl;
    u8 sr;
    u8 rr;
    u8 aMode;
    u8 sMode;
    u8 rMode;
    u32 pitch[12];
} AkaoInstrument;

typedef struct {
    u8 instrument;
    u8 key;
    u8 volume[2]; // little endian, unaligned
    u8 pan;
} AkaoDrumKey;

// One sequence channel. Slides count down their steps, delays and rates have a reload value and a current one.
typedef struct {
    u16 playingType;
    u16 soundSize; // channel pairs used by the last sound here, 0 once it was stopped
    u16 keyOn;
    u16 keyOff;
    u16 keyed;
    u16 pad0;
    u8* akaoSequencePointer;
    u16 length; // low 8bit: ticks to next note, high: ticks to key off
    u16 lengthStored;
    u16 currentInstrument;
    u16 pad1;
    u32 volumeMultiplier;
    s32 volumeLevel;
    s32 volSlideStep;
    u16 volSlideSteps;
    u16 volPan;
    s16 volPanSlideStep;
    u16 volPanSlideSteps;
    u16 transpose;
    s16 fineTuning;
    u16 key;
    u8 pad2[6];
    u32 basePitch;
    s32 pitchSlideStep;
    u16 pitchSlideStepsCur;
    u16 octave;
    s16 keyAdd;
    u16 pad3;
    s32 pitchSlide;
    u16 pitchSlideSteps;
    u16 pad4;
    u32 updateFlags;
    u32 reserved;
    u16 sfxMask;
    u16 pad5;
    u16 vibratoDelay;
    u16 vibratoDelayCur;
    u16 vibratoRate;
    u16 vibratoRateCur;
    u16 vibratoType;
    u16 vibratoBase;
    u16 vibratoDepth;
    s16 vibratoPitch;
    s16* vibratoWave;
    u16 pad6;
    u16 tremoloDelay;
    u16 tremoloDelayCur;
    u16 tremoloRate;
    u16 tremoloRateCur;
    u16 tremoloType;
    s32 tremoloDepth;
    s16 tremoloVol;
    u16 pad7;
    s16* tremoloWave;
    u16 pad8;
    u16 panLfoRate;
    u16 panLfoRateCur;
    u16 panLfoType;
    u16 panLfoDepth;
    s16 panLfoVol;
    s16* panLfoWave;
    u16 noiseSwitchDelay;
    u16 pitchLfoSwitchDelay;
    AkaoDrumKey* drumKeys;
    u8 pad9[0x10];
    u16 loopId;
    u16 pad10;
    u8* loopPoint[4];
    u16 loopTimes[4];
    s32 sfxTicks; // ticks since the sound started
    SpuVoiceAttr voiceAttr;
} AkaoChannel;

// State of the driver. The first half of each pair of masks belongs to the music, the sfx one to the sounds.
typedef struct {
    u32 stereoMono;
    u32 activeMask;
    u32 activeMaskStored; // while the music is held
    s32 tempo;
    s32 tempoSlideStep;
    u16 tempoSlideSteps;
    u16 pad0;
    u32 tempoUpdate;
    u8 pad1[0xC];
    // Volumes in 16.16 fixed point: SlideStep is added on every slide tick while SlideSteps lasts.
    s32 volMulMusic;
    s32 volMulMusicSlideStep;
    u16 volMulMusicSlideSteps;
    u16 pad2;
    s32 cdVol;
    s32 cdVolSlideStep;
    u16 cdVolSlideSteps;
    u16 pad3;
    u32 sfxActiveMask;
    u32 sfxActiveMaskStored;
    s32 sfxTempo;
    u8 pad4[8];
    u32 sfxTempoUpdate;
    u8 pad5[0xA];
    u16 musicId;
    u16 condition; // of AKAO_OP_JUMP_CONDITIONAL, nothing sets it
    u16 reserved;
    u16 finishAtJump; // the music ends instead of looping, nothing sets it
    u16 pad6;
    s32 reverbMode;
    s32 reverbDepth;
    s32 reverbDepthSlideStep;
    u16 reverbDepthSlideSteps;
    u16 reverbPan; // never sent to the SPU
    s16 reverbPanSlideStep;
    u16 reverbPanSlideSteps;
    u16 noiseClock;
    u16 sfxNoiseClock;
    u32 noiseMask;
    u32 sfxNoiseMask;
    u32 reverbMask;
    u32 sfxReverbMask;
    u32 pitchLfoMask;
    u32 sfxPitchLfoMask;
    u16 muteMusic; // set by the sequence, never read
    u16 pad7;
    u32 updateFlags;
    u16 controlFlags;
    u16 fastForward; // the music advances on every update whatever its tempo, nothing sets it
    u16 beatsPerMeasure;
    u16 beatCur;
    u16 ticksPerBeat;
    u16 tickCur;
    u16 measureNumber;
    u16 updateTime; // scanlines the last call of the driver took
    u8 pad9[4];
} AkaoConfig;

// Integer part of a 16.16 fixed point value.
#define FIXED_HI(x) (*((u16*)&(x) + 1))

extern u16 g_AkaoLengthTable[11];
extern u8 g_AkaoDummyStopSequence[];
extern s16 g_AkaoVolumeTable[0x100]; // by pan, for the left side
extern s16* g_AkaoWaveTableKey[0x10];
extern void (*g_AkaoOpcodeHandler[96])();

extern u_long g_AkaoSpuMallocRec[];
extern u8 g_AkaoWork[];
extern s32 g_AkaoCommandQueueCount; // commands waiting in the queue
extern s32 g_AkaoMutex;             // a command is being queued
extern u32 g_AkaoSoundEvent;
extern u32 g_AkaoChannelMask; // voice bit of the channel being sequenced

// Parts of g_AkaoWork
extern AkaoChannel* g_Channels;
extern AkaoChannel* g_AkaoSavedChannels; // two sets of music channels
extern AkaoInstrument* g_AkaoInstrument;
extern SpuReverbAttr* g_ReverbAttr;
extern SpuCommonAttr* g_SpuCommonAttr;
extern SpuVoiceAttr* g_AkaoVoiceAttr;
extern AkaoCmd* g_AkaoCommandQueue;
extern AkaoConfig* g_AkaoConfig;
extern AkaoConfig* g_AkaoSavedConfigs;
extern s32* g_AkaoMusicBuffer;
extern u16* g_AkaoEffectsAll; // offsets of the two sequences of every sound
extern u8* g_AkaoEffectsAllSeq;

void AkaoMusicVolUpdate(void);
void AkaoExecuteCommandsQueue(void);
void AkaoUpdateCdVolume(void);
void AkaoUpdateNoiseVoices(void);
void AkaoUpdateReverbVoices(void);
void AkaoUpdatePitchLfoVoices(void);
void AkaoSoundVolUpdate(void);
void AkaoInitData(void);
void AkaoMain(void);
void AkaoMainUpdate(void);
void AkaoExecuteSequence(AkaoChannel* channel);
u8 AkaoReadSequenceByte(AkaoChannel* channel);
u8 AkaoGetNextNote(AkaoChannel* channel);

#endif
