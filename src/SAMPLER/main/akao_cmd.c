//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/akao_private.h"

s32 g_AkaoMutex = 0;

inline void AkaoCopyMusic(s32* src, u32 size) {
    s32* dst;
    u32 count;

    dst = g_AkaoMusicBuffer;
    count = size + (size & 3); //! @bug the last byte is lost if the size is one more than a multiple of 4
    count >>= 2;
    while (count) {
        count--;
        *dst++ = *src++;
    }
}

static inline void AkaoInstrInit(AkaoChannel* channel, u16 instrument) {
    channel->currentInstrument = instrument;
    channel->voiceAttr.addr = g_AkaoInstrument[instrument].addr;
    channel->voiceAttr.a_mode = g_AkaoInstrument[instrument].aMode;
    channel->voiceAttr.s_mode = g_AkaoInstrument[instrument].sMode;
    channel->voiceAttr.r_mode = g_AkaoInstrument[instrument].rMode;
    channel->voiceAttr.ar = g_AkaoInstrument[instrument].ar;
    channel->voiceAttr.dr = g_AkaoInstrument[instrument].dr;
    channel->voiceAttr.sl = g_AkaoInstrument[instrument].sl;
    channel->voiceAttr.sr = g_AkaoInstrument[instrument].sr;
    channel->voiceAttr.rr = g_AkaoInstrument[instrument].rr;
    channel->voiceAttr.mask = AKAO_UPDATE_SPU_BASE;
}

inline void AkaoChannelInit(AkaoChannel* channel, u8* sequence) {
    channel->akaoSequencePointer = sequence;
    channel->volumeMultiplier = AKAO_VOL_MAX;
    channel->keyOff = 0;
    channel->keyed = 0;
    channel->keyOn = 0;
    AkaoInstrInit(channel, AKAO_INSTR_DEFAULT);
    channel->transpose = 0;
    channel->fineTuning = 0;
    channel->pitchSlide = 0;
    channel->keyAdd = 0;
    channel->pitchSlideStepsCur = 0;
    channel->lengthStored = 0;
    channel->volumeLevel = 100 << 23;
    channel->volSlideSteps = 0;
    channel->drumKeys = (AkaoDrumKey*)g_AkaoMusicBuffer;
    channel->loopId = 0;
    channel->updateFlags = 0;
    channel->sfxMask = 0;
    channel->reserved = 0;
    channel->pitchLfoSwitchDelay = 0;
    channel->noiseSwitchDelay = 0;
}

// Starts the song in the music buffer: a mask of its channels, then the offset of every sequence.
void AkaoMusicChannelsInit(void) {
    AkaoChannel* channel;
    u8* data;
    u32 channels;
    u32 active;
    u32 mask;
    u16 offset;
    u16 i;

    data = (u8*)g_AkaoMusicBuffer;
    mask = 1;
    channels = *data++;
    channels |= *data++ << 8;
    channels |= *data++ << 16;
    channels |= *data++ << 24;
    active = channels;
    for (i = 0, channel = g_Channels; i < AKAO_NUM_VOICES; i++, channel++) {
        if (!channels) {
            break;
        }
        offset = *data++;
        offset |= *data++ << 8;
        channel->akaoSequencePointer = data + offset;
        channel->length = AKAO_LENGTH(4, 2);
        channel->volumeMultiplier = AKAO_VOL_MAX;
        channel->keyOff = 0;
        channel->keyed = 0;
        channel->keyOn = 0;
        AkaoInstrInit(channel, AKAO_INSTR_DEFAULT);
        channel->transpose = 0;
        channel->fineTuning = 0;
        channel->pitchSlide = 0;
        channel->keyAdd = 0;
        channel->pitchSlideStepsCur = 0;
        channel->volumeLevel = 0x3FFF0000;
        channel->volPan = AKAO_PAN_CENTER << 8;
        channel->lengthStored = 0;
        channel->volSlideSteps = 0;
        channel->volPanSlideSteps = 0;
        channel->drumKeys = (AkaoDrumKey*)g_AkaoMusicBuffer;
        channel->loopId = 0;
        channel->updateFlags &= AKAO_UPDATE_MUTE;
        channel->sfxMask = 0;
        channel->reserved = 0;
        channel->pitchLfoSwitchDelay = 0;
        channel->noiseSwitchDelay = 0;
        channels ^= mask;
        mask <<= 1;
    }
    g_AkaoConfig->tempo = 0xFFFF0000;
    g_AkaoConfig->tempoUpdate = 1;
    g_AkaoConfig->reverbPan = AKAO_PAN_CENTER; //! @bug lacks the << 8 of the other writers, but has no reader
    g_AkaoConfig->activeMask |= active;
    g_AkaoConfig->tempoSlideSteps = 0;
    g_AkaoConfig->reverbDepth = 0;
    g_AkaoConfig->reverbDepthSlideSteps = 0;
    g_AkaoConfig->reverbDepthSlideStep = 0;
    g_AkaoConfig->reverbPanSlideSteps = 0;
    g_AkaoConfig->updateFlags = 0;
    g_AkaoConfig->ticksPerBeat = 0;
    g_AkaoConfig->tickCur = 0;
    g_AkaoConfig->beatCur = 0;
    g_AkaoConfig->measureNumber = 0;
    g_AkaoConfig->noiseMask = 0;
    g_AkaoConfig->reverbMask = 0;
    g_AkaoConfig->pitchLfoMask = 0;
    if (g_AkaoConfig->controlFlags & AKAO_CONTROL_PAUSE_MUSIC_UPDATE) {
        g_AkaoConfig->activeMaskStored = g_AkaoConfig->activeMask;
        g_AkaoConfig->activeMask = 0;
    }
    AkaoUpdateNoiseVoices();
    AkaoUpdateReverbVoices();
    AkaoUpdatePitchLfoVoices();
}

inline void AkaoMusicChannelsStop(void) {
    AkaoChannel* channel;
    u32 active;
    u32 mask;

    active = g_AkaoConfig->activeMask;
    if (active) {
        mask = 1;
        channel = g_Channels;
        do {
            if (active & mask) {
                active ^= mask;
                channel->keyOn = 0;
                channel->keyed = 0;
                channel->keyOff = 1;
                channel->length = AKAO_LENGTH(4, 2);
                channel->akaoSequencePointer = g_AkaoDummyStopSequence;
            }
            mask <<= 1;
            channel++;
        } while (active);
    }
}

// Starts a sound of two sequences on the channel pair channelId.
void AkaoSoundChannelsInit(u16 volPan, u16 channelId, u8* seq1, u8* seq2) {
    AkaoChannel* channel;
    u32 mask;

    volPan <<= 8;
    channel = &g_Channels[channelId];
    channel[0].length = AKAO_LENGTH(4, 2);
    channel[1].length = AKAO_LENGTH(4, 2);
    channel[0].akaoSequencePointer = g_AkaoDummyStopSequence;
    channel[1].akaoSequencePointer = g_AkaoDummyStopSequence;
    channel[0].playingType = AKAO_SOUND;
    channel[1].playingType = AKAO_SOUND;
    channel[0].sfxTicks = -4;
    channel[1].sfxTicks = -4;
    if (seq1) {
        AkaoChannelInit(channel, seq1);
        channel->volPan = volPan;
        channel->volPanSlideSteps = 0;
    }
    channel++;
    if (seq2) {
        AkaoChannelInit(channel, seq2);
        channel->volPan = volPan;
        channel->volPanSlideSteps = 0;
    }
    mask = 3 << (channelId - (AKAO_FIRST_SFX_CHANNEL - AKAO_FIRST_SFX_VOICE));
    g_AkaoCmd.params[6] = mask;
    g_AkaoCmd.params[5] = g_AkaoConfig->sfxActiveMask;
    g_AkaoConfig->sfxActiveMask |= mask;
    mask ^= AKAO_VOICES_ALL;
    g_AkaoConfig->sfxNoiseMask &= mask;
    g_AkaoConfig->sfxReverbMask &= mask;
    g_AkaoConfig->sfxPitchLfoMask &= mask;
    g_AkaoCmd.params[7] = g_AkaoConfig->sfxActiveMask;
    if (g_AkaoConfig->controlFlags & AKAO_CONTROL_PAUSE_SFX) {
        mask = g_AkaoConfig->sfxActiveMask;
        if (g_Channels[AKAO_FIRST_SFX_CHANNEL].playingType == AKAO_MENU ||
            g_Channels[AKAO_FIRST_SFX_CHANNEL + 1].playingType == AKAO_MENU) {
            g_AkaoConfig->sfxActiveMask = mask & AKAO_VOICES_MENU;
            mask &= AKAO_VOICES_NO_MENU;
        } else {
            g_AkaoConfig->sfxActiveMask = 0;
        }
        g_AkaoConfig->sfxActiveMaskStored |= mask;
    }
    AkaoUpdateNoiseVoices();
    AkaoUpdateReverbVoices();
    AkaoUpdatePitchLfoVoices();
}

// Menu sounds take the first channel pair and go on playing while the other sounds are held.
void AkaoMenuChannelsInit(u8* seq1, u8* seq2) {
    AkaoChannel* channel;
    u32 mask;

    channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
    channel[0].length = AKAO_LENGTH(4, 2);
    channel[1].length = AKAO_LENGTH(4, 2);
    channel[0].akaoSequencePointer = g_AkaoDummyStopSequence;
    channel[1].akaoSequencePointer = g_AkaoDummyStopSequence;
    channel[0].playingType = AKAO_MENU;
    channel[1].playingType = AKAO_MENU;
    channel[0].sfxTicks = -4;
    channel[1].sfxTicks = -4;
    if (seq1) {
        AkaoChannelInit(channel, seq1);
        channel->volPan = AKAO_PAN_CENTER << 8;
        channel->volPanSlideSteps = 0;
    }
    channel++;
    if (seq2) {
        AkaoChannelInit(channel, seq2);
        channel->volPan = AKAO_PAN_CENTER << 8;
        channel->volPanSlideSteps = 0;
    }
    mask = AKAO_VOICES_MENU;
    g_AkaoConfig->sfxActiveMask |= mask;
    mask ^= AKAO_VOICES_ALL;
    g_AkaoConfig->sfxNoiseMask &= mask;
    g_AkaoConfig->sfxReverbMask &= mask;
    g_AkaoConfig->sfxPitchLfoMask &= mask;
    AkaoUpdateNoiseVoices();
    AkaoUpdateReverbVoices();
    AkaoUpdatePitchLfoVoices();
    g_AkaoConfig->sfxActiveMaskStored &= AKAO_VOICES_NO_MENU;
}

inline void AkaoSoundChannelsStop(void) {
    AkaoChannel* channel;
    u16 i;

    channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
    for (i = AKAO_FIRST_SFX_CHANNEL; i < AKAO_FIRST_SFX_CHANNEL + AKAO_NUM_SFX_VOICES; i++, channel++) {
        if (channel->playingType != AKAO_MENU) {
            channel->keyOn = 0;
            channel->keyed = 0;
            channel->keyOff = 1;
            channel->length = AKAO_LENGTH(4, 2);
            channel->akaoSequencePointer = g_AkaoDummyStopSequence;
            channel->soundSize = 0;
        }
    }
}

// Stops what plays on the channels a sound of `size` channel pairs is about to use. A pair that belongs to a bigger
// sound takes the whole sound with it. firstChannel counts from the first sound effect channel, for a single pair only.
inline void AkaoSoundChannelsClear(u16 firstChannel, u16 size) {
    AkaoChannel* channel;
    u16 count;

    switch (size) {
    case 1:
        channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL + 1 + firstChannel];
        if (channel->soundSize < 2) {
            count = 2;
            break;
        }
    case 2:
    case 3:
    case 4:
        channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL + AKAO_NUM_SFX_VOICES - 1];
        //! @bug a pair is two channels, not four: after three or four sounds the last music channels stop as well
        count = channel->soundSize << 2;
        break;
    }
    for (; count; count--, channel--) {
        channel->keyOn = 0;
        channel->keyed = 0;
        channel->keyOff = 1;
        channel->length = AKAO_LENGTH(4, 2);
        channel->akaoSequencePointer = g_AkaoDummyStopSequence;
        channel->soundSize = 0;
    }
}

void AkaoSoundVolUpdate(void);

inline void AkaoCmd_80_SetStereoMode(void) {
    g_AkaoConfig->stereoMono = AKAO_STEREO;
    AkaoMusicVolUpdate();
    AkaoSoundVolUpdate();
}

inline void AkaoResetVolume(void) {
    AkaoMusicVolUpdate();
    AkaoSoundVolUpdate();
}

inline void AkaoCmd_81_SetMonoMode(void) {
    g_AkaoConfig->stereoMono = AKAO_MONO;
    AkaoMusicVolUpdate();
    AkaoSoundVolUpdate();
}

inline void AkaoSoundGetSequence(u8** outSeq, u16 index) {
    *outSeq = g_AkaoEffectsAll[index] != AKAO_NO_SEQUENCE ? g_AkaoEffectsAllSeq + g_AkaoEffectsAll[index] : NULL;
}

inline AkaoCmd* AkaoGetCommandQueue(void) {
    AkaoCmd* command;

    command = g_AkaoCommandQueue;
    command += g_AkaoCommandQueueCount;
    g_AkaoCommandQueueCount++;
    return command;
}

// Has the volume of every music voice sent to the SPU again.
inline void AkaoMusicVolUpdate(void) {
    AkaoChannel* channel;
    u32 active;
    u32 mask;

    active = g_AkaoConfig->activeMask;
    channel = g_Channels;
    if (active) {
        mask = 1;
        do {
            if (active & mask) {
                channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                active ^= mask;
            }
            channel++;
            mask <<= 1;
        } while (active);
    }
}

inline void AkaoSoundVolUpdate(void) {
    AkaoChannel* channel;
    u32 active;
    u32 mask;

    active = g_AkaoConfig->sfxActiveMask;
    channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
    if (active) {
        mask = 1 << AKAO_FIRST_SFX_VOICE;
        do {
            if (active & mask) {
                channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                active ^= mask;
            }
            channel++;
            mask <<= 1;
        } while (active);
    }
}

inline void AkaoCmd_C0_VolumeSet(AkaoCmd* cmd) {
    g_AkaoConfig->volMulMusic = (cmd->params[0] & AKAO_VOL_MAX) << 16;
    g_AkaoConfig->volMulMusicSlideSteps = 0;
    AkaoMusicVolUpdate();
}

inline void AkaoCmd_C1_VolSlideFromCurr(AkaoCmd* cmd) {
    s32 steps;

    steps = cmd->params[0] ? cmd->params[0] : 1;
    g_AkaoConfig->volMulMusicSlideStep =
        ((s32)((cmd->params[1] & AKAO_VOL_MAX) << 16) - g_AkaoConfig->volMulMusic) / steps;
    g_AkaoConfig->volMulMusicSlideSteps = steps;
    AkaoMusicVolUpdate();
}

inline void AkaoCmd_C2_VolSlideBetweenTargets(AkaoCmd* cmd) {
    s32 steps;

    g_AkaoConfig->volMulMusic = (cmd->params[0] & AKAO_VOL_MAX) << 16;
    steps = cmd->params[1] ? cmd->params[1] : 1;
    g_AkaoConfig->volMulMusicSlideStep =
        ((s32)((cmd->params[2] & AKAO_VOL_MAX) << 16) - g_AkaoConfig->volMulMusic) / steps;
    g_AkaoConfig->volMulMusicSlideSteps = steps;
    AkaoMusicVolUpdate();
}

inline void AkaoCmd_C8_SetCdVol(AkaoCmd* cmd) {
    g_AkaoConfig->cdVol = (u16)cmd->params[0] << 16;
    g_AkaoConfig->cdVolSlideSteps = 0;
    AkaoUpdateCdVolume();
}

inline void AkaoCmd_C9_CdVolSlideFromCurr(AkaoCmd* cmd) {
    s32 steps;

    steps = cmd->params[0] ? cmd->params[0] : 1;
    g_AkaoConfig->cdVolSlideStep = (((u16)cmd->params[1] << 16) - g_AkaoConfig->cdVol) / steps;
    g_AkaoConfig->cdVolSlideSteps = steps;
}

inline void AkaoCmd_CA_CdVolSlideBetweenTargets(AkaoCmd* cmd) {
    s32 steps;

    g_AkaoConfig->cdVol = (u16)cmd->params[0] << 16;
    steps = cmd->params[1] ? cmd->params[1] : 1;
    g_AkaoConfig->cdVolSlideStep = (((u16)cmd->params[2] << 16) - g_AkaoConfig->cdVol) / steps;
    g_AkaoConfig->cdVolSlideSteps = steps;
}

// Goes on with the first saved song where it was left.
void AkaoMusicRestoreChannelsAndConfig(void) {
    AkaoChannel* channel;
    u32* src;
    u32* dst;
    u32 active;
    u32 mask;
    u16 count;

    g_AkaoConfig->activeMask |= g_AkaoSavedConfigs->activeMask;
    g_AkaoConfig->tempo = g_AkaoSavedConfigs->tempo;
    g_AkaoConfig->tempoSlideStep = g_AkaoSavedConfigs->tempoSlideStep;
    g_AkaoConfig->tempoSlideSteps = g_AkaoSavedConfigs->tempoSlideSteps;
    g_AkaoConfig->tempoUpdate = g_AkaoSavedConfigs->tempoUpdate;
    g_AkaoConfig->musicId = g_AkaoSavedConfigs->musicId;
    g_AkaoConfig->condition = g_AkaoSavedConfigs->condition;
    g_AkaoConfig->reserved = g_AkaoSavedConfigs->reserved;
    g_AkaoConfig->finishAtJump = g_AkaoSavedConfigs->finishAtJump;
    g_AkaoConfig->reverbDepth = g_AkaoSavedConfigs->reverbDepth;
    g_AkaoConfig->reverbDepthSlideStep = g_AkaoSavedConfigs->reverbDepthSlideStep;
    g_AkaoConfig->reverbDepthSlideSteps = g_AkaoSavedConfigs->reverbDepthSlideSteps;
    g_AkaoConfig->reverbPan = g_AkaoSavedConfigs->reverbPan;
    g_AkaoConfig->reverbPanSlideStep = g_AkaoSavedConfigs->reverbPanSlideStep;
    g_AkaoConfig->reverbPanSlideSteps = g_AkaoSavedConfigs->reverbPanSlideSteps;
    g_AkaoConfig->noiseClock = g_AkaoSavedConfigs->noiseClock;
    g_AkaoConfig->noiseMask = g_AkaoSavedConfigs->noiseMask;
    g_AkaoConfig->reverbMask = g_AkaoSavedConfigs->reverbMask;
    g_AkaoConfig->pitchLfoMask = g_AkaoSavedConfigs->pitchLfoMask;
    g_AkaoConfig->muteMusic = g_AkaoSavedConfigs->muteMusic;
    g_AkaoConfig->updateFlags = g_AkaoSavedConfigs->updateFlags;
    g_AkaoConfig->beatsPerMeasure = g_AkaoSavedConfigs->beatsPerMeasure;
    g_AkaoConfig->beatCur = g_AkaoSavedConfigs->beatCur;
    g_AkaoConfig->ticksPerBeat = g_AkaoSavedConfigs->ticksPerBeat;
    g_AkaoConfig->tickCur = g_AkaoSavedConfigs->tickCur + 2;
    g_AkaoConfig->measureNumber = g_AkaoSavedConfigs->measureNumber;
    g_AkaoConfig->updateFlags |= AKAO_UPDATE_REVERB;

    active = g_AkaoSavedConfigs->activeMask;
    mask = 1 << (AKAO_NUM_VOICES - 1);
    count = AKAO_NUM_VOICES;
    while (count && !(active & mask)) {
        count--;
        mask >>= 1;
    }
    active = count;
    count = active * (sizeof(AkaoChannel) / sizeof(u32));
    src = (u32*)g_AkaoSavedChannels;
    dst = (u32*)g_Channels;
    while (count) {
        count--;
        *dst++ = *src++;
        do {
        } while (0); // a macro that expands to nothing
    }

    channel = g_Channels;
    active = g_AkaoSavedConfigs->activeMask;
    mask = 1;
    do {
        if (active & mask) {
            if (channel->keyOn = channel->keyed) {
                channel->keyOff = 0;
            } else {
                channel->keyOff = 1;
            }
            channel->length += AKAO_LENGTH(2, 2);
            channel->voiceAttr.mask |= AKAO_UPDATE_SPU_BASE | AKAO_UPDATE_SPU_VOICE | SPU_VOICE_PITCH;
            active ^= mask;
        }
        channel++;
        mask <<= 1;
    } while (active);
    AkaoUpdateNoiseVoices();
    AkaoUpdateReverbVoices();
    AkaoUpdatePitchLfoVoices();
    g_AkaoSavedConfigs->musicId = AKAO_NO_MUSIC;
    if (g_AkaoConfig->controlFlags & AKAO_CONTROL_PAUSE_MUSIC_UPDATE) {
        g_AkaoConfig->activeMaskStored = g_AkaoConfig->activeMask;
        g_AkaoConfig->activeMask = 0;
    }
}

inline void AkaoMusicCopyChannelsAndConfig(AkaoChannel* srcChannels, AkaoChannel* dstChannels, AkaoConfig* srcConfig,
                                           AkaoConfig* dstConfig) {
    u32* src;
    u32* dst;
    u32* src2;
    u32* dst2;
    u16 count;

    src = (u32*)srcChannels;
    dst = (u32*)dstChannels;
    src2 = (u32*)srcConfig;
    dst2 = (u32*)dstConfig;
    count = AKAO_NUM_VOICES * sizeof(AkaoChannel) / sizeof(u32);
    do {
        count--;
        *dst++ = *src++;
    } while (count);
    count = sizeof(AkaoConfig) / sizeof(u32);
    do {
        count--;
        *dst2++ = *src2++;
    } while (count);
}

// Queues the command in g_AkaoCmd for the next sequencer update; ignores the ones without a case.
s32 AkaoExec(void) {
    AkaoCmd* command;
    u8* data;
    u16 musicId;
    u16 dataSize;
    s32 reverbMode;
    s32 sound;

    g_AkaoMutex = 1;
    switch (g_AkaoCmd.opcode) {
    case AKAO_PLAY_MUSIC:
        data = (u8*)g_AkaoCmd.params[0];
        g_AkaoCmd.params[1] = (u_long)data;
        if (data[0] == 'A' && data[1] == 'K' && data[2] == 'A' && data[3] == 'O') {
            data += 4;
            musicId = *data++;
            musicId |= *data++ << 8;
            dataSize = *data++;
            dataSize |= *data++ << 8;
            reverbMode = *data++;
            reverbMode |= *data++ << 8;
            data += 6;
            if (g_AkaoConfig->musicId != musicId) {
                g_AkaoConfig->reverbMode = reverbMode;
                SpuSetReverb(SPU_OFF);
                g_ReverbAttr->mode = reverbMode | SPU_REV_MODE_CLEAR_WA;
                g_ReverbAttr->mask = SPU_REV_MODE | SPU_REV_DEPTHL | SPU_REV_DEPTHR;
                g_ReverbAttr->depth.left = 0;
                g_ReverbAttr->depth.right = 0;
                SpuSetReverbModeParam(g_ReverbAttr);
                SpuSetReverbDepth(g_ReverbAttr);
                SpuSetReverb(SPU_ON);
                command = AkaoGetCommandQueue();
                command->params[0] = (u_long)data;
                command->params[1] = dataSize;
                command->params[2] = musicId;
                command->opcode = AKAO_PLAY_MUSIC;
            }
        }
        break;
    case AKAO_PLAY_MUSIC_SAVE_CURR:
        data = (u8*)g_AkaoCmd.params[0];
        g_AkaoCmd.params[1] = (u_long)data;
        if (data[0] == 'A' && data[1] == 'K' && data[2] == 'A' && data[3] == 'O') {
            data += 4;
            musicId = *data++;
            musicId |= *data++ << 8;
            dataSize = *data++;
            dataSize |= *data++ << 8;
            reverbMode = *data++;
            reverbMode |= *data++ << 8;
            data += 6;
            if (g_AkaoConfig->musicId != musicId) {
                g_AkaoConfig->reverbMode = reverbMode;
                SpuSetReverb(SPU_OFF);
                g_ReverbAttr->mode = reverbMode | SPU_REV_MODE_CLEAR_WA;
                g_ReverbAttr->mask = SPU_REV_MODE | SPU_REV_DEPTHL | SPU_REV_DEPTHR;
                g_ReverbAttr->depth.left = 0;
                g_ReverbAttr->depth.right = 0;
                SpuSetReverbModeParam(g_ReverbAttr);
                SpuSetReverbDepth(g_ReverbAttr);
                SpuSetReverb(SPU_ON);
                command = AkaoGetCommandQueue();
                command->params[0] = (u_long)data;
                command->params[1] = dataSize;
                command->params[2] = musicId;
                command->opcode = AKAO_PLAY_MUSIC_SAVE_CURR;
            }
        }
        break;
    case AKAO_PLAY_MUSIC_SWAP_SAVED:
        data = (u8*)g_AkaoCmd.params[0];
        g_AkaoCmd.params[1] = (u_long)data;
        if (data[0] == 'A' && data[1] == 'K' && data[2] == 'A' && data[3] == 'O') {
            data += 4;
            musicId = *data++;
            musicId |= *data++ << 8;
            dataSize = *data++;
            dataSize |= *data++ << 8;
            reverbMode = *data++;
            reverbMode |= *data++ << 8;
            data += 6;
            if (g_AkaoConfig->musicId != musicId) {
                g_AkaoConfig->reverbMode = reverbMode;
                SpuSetReverb(SPU_OFF);
                g_ReverbAttr->mode = reverbMode | SPU_REV_MODE_CLEAR_WA;
                g_ReverbAttr->mask = SPU_REV_MODE | SPU_REV_DEPTHL | SPU_REV_DEPTHR;
                g_ReverbAttr->depth.left = 0;
                g_ReverbAttr->depth.right = 0;
                SpuSetReverbModeParam(g_ReverbAttr);
                SpuSetReverbDepth(g_ReverbAttr);
                SpuSetReverb(SPU_ON);
                command = AkaoGetCommandQueue();
                command->params[0] = (u_long)data;
                command->params[1] = dataSize;
                command->params[2] = musicId;
                command->opcode = AKAO_PLAY_MUSIC_SWAP_SAVED;
            }
        }
        break;
    case AKAO_PLAY_ONE_CONSECUTIVE_SOUND:
    case AKAO_PLAY_SOUND:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_PLAY_SOUND;
        break;
    case AKAO_PLAY_TWO_CONSECUTIVE_SOUNDS:
        sound = g_AkaoCmd.params[1];
        g_AkaoCmd.params[2] = sound + 1;
    case AKAO_PLAY_TWO_SOUNDS:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->params[2] = g_AkaoCmd.params[2];
        command->opcode = AKAO_PLAY_TWO_SOUNDS;
        break;
    case AKAO_PLAY_THREE_CONSECUTIVE_SOUNDS:
        sound = g_AkaoCmd.params[1];
        g_AkaoCmd.params[2] = sound + 1;
        g_AkaoCmd.params[3] = sound + 2;
    case AKAO_PLAY_THREE_SOUNDS:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->params[2] = g_AkaoCmd.params[2];
        command->params[3] = g_AkaoCmd.params[3];
        command->opcode = AKAO_PLAY_THREE_SOUNDS;
        break;
    case AKAO_PLAY_FOUR_CONSECUTIVE_SOUNDS:
        sound = g_AkaoCmd.params[1];
        g_AkaoCmd.params[2] = sound + 1;
        g_AkaoCmd.params[3] = sound + 2;
        g_AkaoCmd.params[4] = sound + 3;
    case AKAO_PLAY_FOUR_SOUNDS:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->params[2] = g_AkaoCmd.params[2];
        command->params[3] = g_AkaoCmd.params[3];
        command->params[4] = g_AkaoCmd.params[4];
        command->opcode = AKAO_PLAY_FOUR_SOUNDS;
        break;
    case AKAO_PLAY_MENU_SOUND:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->opcode = AKAO_PLAY_MENU_SOUND;
        break;
    case AKAO_PLAY_SLOT2:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_PLAY_SLOT2;
        break;
    case AKAO_PLAY_SLOT1:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_PLAY_SLOT1;
        break;
    case AKAO_PLAY_SLOT0:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_PLAY_SLOT0;
        break;
    case AKAO_PLAY_SLOT3:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_PLAY_SLOT3;
        break;
    case AKAO_PLAY_DIRECT:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_PLAY_DIRECT;
        break;
    case AKAO_SET_STEREO_CHANNELS:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_SET_STEREO_CHANNELS;
        break;
    case AKAO_SET_STEREO_MODE:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_SET_STEREO_MODE;
        break;
    case AKAO_SET_MONO_MODE:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_SET_MONO_MODE;
        break;
    case AKAO_VOLUME_SET:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->opcode = AKAO_VOLUME_SET;
        break;
    case AKAO_VOL_SLIDE_FROM_CURR:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_VOL_SLIDE_FROM_CURR;
        break;
    case AKAO_VOL_SLIDE_BETWEEN_TARGETS:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->params[2] = g_AkaoCmd.params[2];
        command->opcode = AKAO_VOL_SLIDE_BETWEEN_TARGETS;
        break;
    case AKAO_SET_CD_VOL:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->opcode = AKAO_SET_CD_VOL;
        break;
    case AKAO_CD_VOL_SLIDE_FROM_CURR:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->opcode = AKAO_CD_VOL_SLIDE_FROM_CURR;
        break;
    case AKAO_CD_VOL_SLIDE_BETWEEN_TARGETS:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->params[1] = g_AkaoCmd.params[1];
        command->params[2] = g_AkaoCmd.params[2];
        command->opcode = AKAO_CD_VOL_SLIDE_BETWEEN_TARGETS;
        break;
    case AKAO_STOP_MUSIC:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_STOP_MUSIC;
        break;
    case AKAO_STOP_ALL_SOUNDS:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_STOP_ALL_SOUNDS;
        break;
    case AKAO_SET_MUTE_MUSIC_MASK:
        command = AkaoGetCommandQueue();
        command->params[0] = g_AkaoCmd.params[0];
        command->opcode = AKAO_SET_MUTE_MUSIC_MASK;
        break;
    case AKAO_PAUSE_MUSIC:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_PAUSE_MUSIC;
        break;
    case AKAO_RESUME_MUSIC:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_RESUME_MUSIC;
        break;
    case AKAO_PAUSE_ALL:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_PAUSE_MUSIC;
    case AKAO_PAUSE_SFX:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_PAUSE_SFX;
        break;
    case AKAO_RESUME_ALL:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_RESUME_MUSIC;
    case AKAO_RESUME_SFX:
        command = AkaoGetCommandQueue();
        command->opcode = AKAO_RESUME_SFX;
        break;
    }
    g_AkaoMutex = 0;
    return 0;
}

// Runs the commands queued since the last update.
void AkaoExecuteCommandsQueue(void) {
    AkaoCmd* cmd;
    AkaoChannel* channel;
    u8* seq1;
    u8* seq2;
    u32 active;
    u32 mask;
    u16 i;

    cmd = g_AkaoCommandQueue;
    if (g_AkaoCommandQueueCount == 0) {
        return;
    }
    do {
        channel = g_Channels;
        switch (cmd->opcode) {
        case AKAO_PLAY_MUSIC:
            AkaoMusicChannelsStop();
            AkaoCopyMusic((s32*)cmd->params[0], cmd->params[1]);
            if (g_AkaoSavedConfigs->musicId != AKAO_NO_MUSIC && g_AkaoSavedConfigs->musicId == (u16)cmd->params[2]) {
                AkaoMusicRestoreChannelsAndConfig();
            } else {
                AkaoMusicChannelsInit();
            }
            g_AkaoConfig->musicId = cmd->params[2];
            break;
        case AKAO_PLAY_MUSIC_SAVE_CURR:
            AkaoCopyMusic((s32*)cmd->params[0], cmd->params[1]);
            AkaoMusicCopyChannelsAndConfig(g_Channels, g_AkaoSavedChannels, g_AkaoConfig, g_AkaoSavedConfigs);
            AkaoMusicChannelsStop();
            AkaoMusicChannelsInit();
            g_AkaoConfig->musicId = cmd->params[2];
            break;
        case AKAO_PLAY_MUSIC_SWAP_SAVED:
            AkaoCopyMusic((s32*)cmd->params[0], cmd->params[1]);
            if (g_AkaoSavedConfigs->musicId == (u16)cmd->params[2]) {
                AkaoMusicCopyChannelsAndConfig(g_Channels, &g_AkaoSavedChannels[AKAO_NUM_VOICES], g_AkaoConfig,
                                               &g_AkaoSavedConfigs[1]);
                AkaoMusicChannelsStop();
                AkaoMusicRestoreChannelsAndConfig();
                AkaoMusicCopyChannelsAndConfig(&g_AkaoSavedChannels[AKAO_NUM_VOICES], g_AkaoSavedChannels,
                                               &g_AkaoSavedConfigs[1], g_AkaoSavedConfigs);
            } else {
                AkaoMusicCopyChannelsAndConfig(g_Channels, g_AkaoSavedChannels, g_AkaoConfig, g_AkaoSavedConfigs);
                AkaoMusicChannelsStop();
                AkaoMusicChannelsInit();
            }
            g_AkaoConfig->musicId = cmd->params[2];
            break;
        case AKAO_PLAY_DIRECT:
            AkaoSoundChannelsClear(6, 1);
            AkaoSoundChannelsInit(AKAO_PAN_CENTER, AKAO_SFX_SLOT_2, (u8*)cmd->params[0], (u8*)cmd->params[1]);
            g_Channels[AKAO_SFX_SLOT_2].soundSize = 1;
            g_Channels[AKAO_SFX_SLOT_2 + 1].soundSize = 1;
            break;
        case AKAO_PLAY_SOUND:
            AkaoSoundChannelsClear(6, 1);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_2, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_2].soundSize = 1;
            g_Channels[AKAO_SFX_SLOT_2 + 1].soundSize = 1;
            break;
        case AKAO_PLAY_TWO_SOUNDS:
            AkaoSoundChannelsClear(0, 2);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_1, seq1, seq2);
            AkaoSoundGetSequence(&seq1, cmd->params[2] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[2] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_2, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_1].soundSize = 2;
            g_Channels[AKAO_SFX_SLOT_1 + 1].soundSize = 2;
            g_Channels[AKAO_SFX_SLOT_2].soundSize = 2;
            g_Channels[AKAO_SFX_SLOT_2 + 1].soundSize = 2;
            break;
        case AKAO_PLAY_THREE_SOUNDS:
            AkaoSoundChannelsClear(0, 3);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_0, seq1, seq2);
            AkaoSoundGetSequence(&seq1, cmd->params[2] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[2] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_1, seq1, seq2);
            AkaoSoundGetSequence(&seq1, cmd->params[3] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[3] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_2, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_0].soundSize = 3;
            g_Channels[AKAO_SFX_SLOT_0 + 1].soundSize = 3;
            g_Channels[AKAO_SFX_SLOT_1].soundSize = 3;
            g_Channels[AKAO_SFX_SLOT_1 + 1].soundSize = 3;
            g_Channels[AKAO_SFX_SLOT_2].soundSize = 3;
            g_Channels[AKAO_SFX_SLOT_2 + 1].soundSize = 3;
            break;
        case AKAO_PLAY_FOUR_SOUNDS:
            AkaoSoundChannelsClear(0, 4);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_3, seq1, seq2);
            AkaoSoundGetSequence(&seq1, cmd->params[2] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[2] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_0, seq1, seq2);
            AkaoSoundGetSequence(&seq1, cmd->params[3] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[3] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_1, seq1, seq2);
            AkaoSoundGetSequence(&seq1, cmd->params[4] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[4] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_2, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_3].soundSize = 4;
            g_Channels[AKAO_SFX_SLOT_3 + 1].soundSize = 4;
            g_Channels[AKAO_SFX_SLOT_0].soundSize = 4;
            g_Channels[AKAO_SFX_SLOT_0 + 1].soundSize = 4;
            g_Channels[AKAO_SFX_SLOT_1].soundSize = 4;
            g_Channels[AKAO_SFX_SLOT_1 + 1].soundSize = 4;
            g_Channels[AKAO_SFX_SLOT_2].soundSize = 4;
            g_Channels[AKAO_SFX_SLOT_2 + 1].soundSize = 4;
            break;
        case AKAO_PLAY_MENU_SOUND:
            AkaoSoundChannelsClear(0, 1);
            seq1 = g_AkaoEffectsAll[*cmd->params * 2] != AKAO_NO_SEQUENCE
                       ? g_AkaoEffectsAllSeq + g_AkaoEffectsAll[*cmd->params * 2]
                       : NULL;
            seq2 = g_AkaoEffectsAll[*cmd->params * 2 + 1] != AKAO_NO_SEQUENCE
                       ? g_AkaoEffectsAllSeq + g_AkaoEffectsAll[*cmd->params * 2 + 1]
                       : NULL;
            AkaoMenuChannelsInit(seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_3].soundSize = 1;
            g_Channels[AKAO_SFX_SLOT_3 + 1].soundSize = 1;
            break;
        case AKAO_PLAY_SLOT2:
            AkaoSoundChannelsClear(6, 1);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_2, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_2].soundSize = 1;
            g_Channels[AKAO_SFX_SLOT_2 + 1].soundSize = 1;
            break;
        case AKAO_PLAY_SLOT1:
            AkaoSoundChannelsClear(4, 1);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_1, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_1].soundSize = 1;
            g_Channels[AKAO_SFX_SLOT_1 + 1].soundSize = 1;
            break;
        case AKAO_PLAY_SLOT0:
            AkaoSoundChannelsClear(2, 1);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_0, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_0].soundSize = 1;
            g_Channels[AKAO_SFX_SLOT_0 + 1].soundSize = 1;
            break;
        case AKAO_PLAY_SLOT3:
            AkaoSoundChannelsClear(0, 1);
            AkaoSoundGetSequence(&seq1, cmd->params[1] * 2);
            AkaoSoundGetSequence(&seq2, cmd->params[1] * 2 | 1);
            AkaoSoundChannelsInit(cmd->params[0], AKAO_SFX_SLOT_3, seq1, seq2);
            g_Channels[AKAO_SFX_SLOT_3].soundSize = 1;
            g_Channels[AKAO_SFX_SLOT_3 + 1].soundSize = 1;
            break;
        case AKAO_VOLUME_SET:
            AkaoCmd_C0_VolumeSet(cmd);
            break;
        case AKAO_VOL_SLIDE_FROM_CURR:
            AkaoCmd_C1_VolSlideFromCurr(cmd);
            break;
        case AKAO_VOL_SLIDE_BETWEEN_TARGETS:
            AkaoCmd_C2_VolSlideBetweenTargets(cmd);
            break;
        case AKAO_SET_CD_VOL:
            AkaoCmd_C8_SetCdVol(cmd);
            break;
        case AKAO_CD_VOL_SLIDE_FROM_CURR:
            AkaoCmd_C9_CdVolSlideFromCurr(cmd);
            break;
        case AKAO_CD_VOL_SLIDE_BETWEEN_TARGETS:
            AkaoCmd_CA_CdVolSlideBetweenTargets(cmd);
            break;
        case AKAO_STOP_MUSIC:
            AkaoMusicChannelsStop();
            break;
        case AKAO_STOP_ALL_SOUNDS:
            AkaoSoundChannelsStop();
            break;
        case AKAO_SET_STEREO_MODE:
            AkaoCmd_80_SetStereoMode();
            break;
        case AKAO_SET_STEREO_CHANNELS:
            g_AkaoConfig->stereoMono = AKAO_STEREO_CHANNELS;
            AkaoResetVolume();
            break;
        case AKAO_SET_MONO_MODE:
            AkaoCmd_81_SetMonoMode();
            break;
        case AKAO_SET_MUTE_MUSIC_MASK:
            for (i = 0; i < AKAO_NUM_VOICES; i++, channel++) {
                if ((1 << i) & cmd->params[0]) {
                    channel->updateFlags |= AKAO_UPDATE_MUTE;
                    channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                } else {
                    channel->updateFlags &= (u16)~AKAO_UPDATE_MUTE;
                    channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                }
            }
            break;
        case AKAO_PAUSE_MUSIC:
            // Silences the music voices and holds the music.
            if (g_AkaoConfig->activeMask) {
                active = ((g_AkaoConfig->sfxActiveMask & AKAO_VOICES_SFX) ^ AKAO_VOICES_ALL) & g_AkaoConfig->activeMask;
                if (active) {
                    mask = 1;
                    g_AkaoVoiceAttr->mask = AKAO_UPDATE_SPU_VOICE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_SR;
                    g_AkaoVoiceAttr->volume.left = g_AkaoVoiceAttr->volume.right = 0;
                    g_AkaoVoiceAttr->sr = AKAO_SUSTAIN_RATE_MAX;
                    do {
                        if (active & mask) {
                            g_AkaoVoiceAttr->voice = mask;
                            active ^= mask;
                            SpuSetVoiceAttr(g_AkaoVoiceAttr);
                        }
                        mask <<= 1;
                    } while (active);
                }
                g_AkaoConfig->activeMaskStored = g_AkaoConfig->activeMask;
                g_AkaoConfig->activeMask = 0;
            }
            g_AkaoConfig->controlFlags |= AKAO_CONTROL_PAUSE_MUSIC_UPDATE;
            break;
        case AKAO_RESUME_MUSIC:
            // Lets the held music go on.
            active = g_AkaoConfig->activeMaskStored;
            if (active) {
                channel = g_Channels;
                mask = 1;
                do {
                    if (active & mask) {
                        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_SR;
                        active ^= mask;
                    }
                    mask <<= 1;
                    channel++;
                } while (active);
                g_AkaoConfig->activeMask = g_AkaoConfig->activeMaskStored;
                g_AkaoConfig->activeMaskStored = 0;
            }
            AkaoUpdateNoiseVoices();
            AkaoUpdateReverbVoices();
            AkaoUpdatePitchLfoVoices();
            g_AkaoConfig->controlFlags &= ~AKAO_CONTROL_PAUSE_MUSIC_UPDATE;
            break;
        case AKAO_PAUSE_SFX:
            // Silences and holds all sound effects but the menu ones.
            active = g_AkaoConfig->sfxActiveMask;
            if (active) {
                mask = 1 << AKAO_FIRST_SFX_VOICE;
                if (g_Channels[AKAO_FIRST_SFX_CHANNEL].playingType == AKAO_MENU ||
                    g_Channels[AKAO_FIRST_SFX_CHANNEL + 1].playingType == AKAO_MENU) {
                    mask = 1 << (AKAO_FIRST_SFX_VOICE + 2);
                    active &= AKAO_VOICES_NO_MENU;
                }
                g_AkaoConfig->sfxActiveMaskStored = active;
                g_AkaoConfig->sfxActiveMask -= active;
                g_AkaoVoiceAttr->mask = AKAO_UPDATE_SPU_VOICE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_SR;
                g_AkaoVoiceAttr->volume.left = g_AkaoVoiceAttr->volume.right = 0;
                g_AkaoVoiceAttr->sr = AKAO_SUSTAIN_RATE_MAX;
                do {
                    if (active & mask) {
                        g_AkaoVoiceAttr->voice = mask;
                        active ^= mask;
                        SpuSetVoiceAttr(g_AkaoVoiceAttr);
                    }
                    mask <<= 1;
                } while (active);
            }
            g_AkaoConfig->controlFlags |= AKAO_CONTROL_PAUSE_SFX;
            break;
        case AKAO_RESUME_SFX:
            // Lets the held sound effects go on.
            active = g_AkaoConfig->sfxActiveMaskStored;
            if (active) {
                mask = 1; //! @bug should be the first sound effect voice: the update goes to channels 40 to 47
                channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
                do {
                    if (active & mask) {
                        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_SR;
                        active ^= mask;
                    }
                    mask <<= 1;
                    channel++;
                } while (active);
                g_AkaoConfig->sfxActiveMask = g_AkaoConfig->sfxActiveMaskStored;
                g_AkaoConfig->sfxActiveMaskStored = 0;
            }
            AkaoUpdateNoiseVoices();
            AkaoUpdateReverbVoices();
            AkaoUpdatePitchLfoVoices();
            g_AkaoConfig->controlFlags &= ~AKAO_CONTROL_PAUSE_SFX;
            break;
        }
        cmd++;
    } while (--g_AkaoCommandQueueCount);
}
