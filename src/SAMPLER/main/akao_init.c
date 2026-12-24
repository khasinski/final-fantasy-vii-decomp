//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/akao_private.h"
#include <kernel.h>
#include <libapi.h>

AkaoChannel* g_Channels;
AkaoChannel* g_AkaoSavedChannels;
AkaoInstrument* g_AkaoInstrument;
SpuReverbAttr* g_ReverbAttr;
SpuCommonAttr* g_SpuCommonAttr;
SpuVoiceAttr* g_AkaoVoiceAttr;
AkaoCmd* g_AkaoCmdPtr;
AkaoCmd* g_AkaoCommandQueue;
AkaoConfig* g_AkaoConfig;
AkaoConfig* g_AkaoSavedConfigs;
s32* g_AkaoMusicBuffer;
u16* g_AkaoEffectsAll;
u8* g_AkaoEffectsAllSeq;
u32 g_AkaoSoundEvent;

u16 g_AkaoLengthTable[11] = {49344, 24672, 12336, 6168, 3084, 1542, 771, 8224, 4112, 2056, 1028};
u8 g_AkaoDummyStopSequence[] = {AKAO_OP_FINISH_CHANNEL, 0, 0, 0};
s32 g_AkaoCommandQueueCount = 0;

void AkaoInitData(void);

// Uploads the samples of INSTR.ALL to the SPU, copies the instrument table of INSTR.DAT and starts the sequencer.
void AkaoStart(u32* instrAll, u32* instrDat) {
    u32* dst;
    u16 i;

    g_Channels = (AkaoChannel*)g_AkaoWork;
    g_AkaoSavedChannels = &g_Channels[AKAO_NUM_CHANNELS];
    g_AkaoInstrument = (AkaoInstrument*)&g_AkaoSavedChannels[2 * AKAO_NUM_VOICES];
    g_ReverbAttr = (SpuReverbAttr*)&g_AkaoInstrument[AKAO_INSTR_COUNT];
    g_SpuCommonAttr = (SpuCommonAttr*)(g_ReverbAttr + 1);
    g_AkaoVoiceAttr = (SpuVoiceAttr*)(g_SpuCommonAttr + 1);
    g_AkaoCmdPtr = (AkaoCmd*)(g_AkaoVoiceAttr + 1);
    g_AkaoCommandQueue = g_AkaoCmdPtr + 1;
    g_AkaoConfig = (AkaoConfig*)&g_AkaoCommandQueue[AKAO_COMMAND_QUEUE_SIZE];
    g_AkaoSavedConfigs = g_AkaoConfig + 1;
    g_AkaoMusicBuffer = (s32*)(g_AkaoSavedConfigs + 2);
    g_AkaoEffectsAll = (u16*)(g_AkaoMusicBuffer + AKAO_MUSIC_SIZE / sizeof(s32));
    g_AkaoEffectsAllSeq = (u8*)(g_AkaoEffectsAll + AKAO_EFFECTS_SEQ / sizeof(u16));

    SpuInitMalloc(4, g_AkaoSpuMallocRec);
    SpuMallocWithStartAddr(0x77000, 0x2000);
    SpuSetTransferMode(SPU_TRANSFER_BY_DMA);
    SpuSetTransferStartAddr(0x1000);
    SpuWrite((u8*)instrAll, 0x76000);
    SpuIsTransferCompleted(SPU_TRANSFER_WAIT);

    dst = (u32*)g_AkaoInstrument;
    i = AKAO_INSTR_LOADED * sizeof(AkaoInstrument) / sizeof(u32);
    do {
        i--;
        *dst++ = *instrDat++;
    } while (i != 0);

    AkaoInitData();
    do {
        g_AkaoSoundEvent = OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, (long (*)())AkaoMain);
    } while (g_AkaoSoundEvent == -1);
    while (EnableEvent(g_AkaoSoundEvent) == 0) {
    }
    while (SetRCnt(RCntCNT2, AKAO_TIMER_TARGET, RCntMdINTR) == 0) {
    }
    while (StartRCnt(RCntCNT2) == 0) {
    }
}

void AkaoLoadEffect(u32* effectAll) {
    u32* dst;
    u16 i;

    dst = (u32*)g_AkaoEffectsAll;
    i = AKAO_EFFECTS_SIZE / sizeof(u32);
    do {
        i--;
        *dst++ = *effectAll++;
    } while (i != 0);
}

void AkaoInitData(void) {
    AkaoChannel* channel;
    u32 mask;
    u16 i;

    g_AkaoConfig->stereoMono = AKAO_STEREO;
    g_AkaoConfig->musicId = g_AkaoSavedConfigs->musicId = AKAO_NO_MUSIC;
    g_AkaoConfig->activeMask = g_AkaoConfig->sfxActiveMask = 0;
    g_AkaoConfig->activeMaskStored = g_AkaoConfig->sfxActiveMaskStored = 0;
    g_AkaoConfig->controlFlags = 0;
    g_AkaoConfig->fastForward = 0;
    g_AkaoConfig->volMulMusic = AKAO_VOL_MAX << 16;
    g_AkaoConfig->cdVol = 0x7FFF0000;
    g_AkaoConfig->cdVolSlideSteps = 0;
    g_AkaoConfig->volMulMusicSlideSteps = 0;
    g_AkaoConfig->noiseMask = g_AkaoConfig->sfxNoiseMask = 0;
    g_AkaoConfig->reverbMask = g_AkaoConfig->sfxReverbMask = 0;
    g_AkaoConfig->pitchLfoMask = g_AkaoConfig->sfxPitchLfoMask = 0;
    g_AkaoCommandQueue->opcode = 0;
    g_AkaoConfig->reverbDepthSlideSteps = 0;
    g_AkaoConfig->reverbDepth = 0;
    g_AkaoConfig->reverbMode = 0;
    g_AkaoConfig->ticksPerBeat = 0;
    g_AkaoConfig->beatCur = 0;
    g_AkaoConfig->beatsPerMeasure = 0;
    g_AkaoConfig->measureNumber = 0;

    g_SpuCommonAttr->mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR | SPU_COMMON_MVOLMODEL | SPU_COMMON_MVOLMODER |
                            SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDREV | SPU_COMMON_CDMIX |
                            SPU_COMMON_EXTVOLL | SPU_COMMON_EXTVOLR | SPU_COMMON_EXTREV | SPU_COMMON_EXTMIX;
    g_SpuCommonAttr->mvol.left = g_SpuCommonAttr->mvol.right = 0x3FFF;
    g_SpuCommonAttr->mvolmode.left = 0;
    g_SpuCommonAttr->mvolmode.right = 0;
    g_SpuCommonAttr->cd.volume.left = g_SpuCommonAttr->cd.volume.right = 0x3FFF;
    g_SpuCommonAttr->cd.reverb = SPU_OFF;
    g_SpuCommonAttr->cd.mix = SPU_ON;
    g_SpuCommonAttr->ext.volume.left = g_SpuCommonAttr->ext.volume.right = 0;
    g_SpuCommonAttr->ext.reverb = SPU_OFF;
    g_SpuCommonAttr->ext.mix = SPU_OFF;
    SpuSetCommonAttr(g_SpuCommonAttr);

    g_AkaoVoiceAttr->mask = SPU_VOICE_VOLMODEL | SPU_VOICE_VOLMODER;
    g_AkaoVoiceAttr->volmode.left = 0;
    g_AkaoVoiceAttr->volmode.right = 0;
    g_AkaoVoiceAttr->voice = AKAO_VOICES_ALL;
    SpuSetVoiceAttr(g_AkaoVoiceAttr);

    mask = 1;
    channel = g_Channels;
    for (i = 0; i < AKAO_NUM_VOICES; i++) {
        channel->updateFlags = 0;
        channel->reserved = 0;
        channel->voiceAttr.voice = mask;
        channel->playingType = AKAO_MUSIC;
        channel->sfxTicks = 0;
        channel++;
        mask <<= 1;
    }
    mask = 1 << AKAO_FIRST_SFX_VOICE;
    channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
    for (i = AKAO_FIRST_SFX_CHANNEL; i < AKAO_FIRST_SFX_CHANNEL + AKAO_NUM_SFX_VOICES; i++) {
        channel->updateFlags = 0;
        channel->reserved = 0;
        channel->voiceAttr.voice = mask;
        channel->playingType = AKAO_SOUND;
        channel->sfxTicks = 0;
        channel++;
        mask <<= 1;
    }
    g_AkaoConfig->sfxTempoUpdate = 1;
    g_AkaoConfig->sfxTempo = 0x66A80000;
}

void AkaoDeinit(void) {
    g_AkaoCmd.opcode = AKAO_STOP_MUSIC;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_STOP_ALL_SOUNDS;
    AkaoExec();
    while (g_AkaoConfig->activeMask + g_AkaoConfig->sfxActiveMask) {
    }
    while (DisableEvent(g_AkaoSoundEvent) == 0) {
    }
    while (CloseEvent(g_AkaoSoundEvent) == 0) {
    }
}
