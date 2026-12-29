//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "guide.h"
#include <libetc.h>
#include <libsnd.h>

typedef struct {
    s32 headerOffset, headerSize;
    s32 bodyOffset, bodySize, transferSize;
    s32 tailOffset, tailSize, tailTransferSize;
    s32 sequenceOffset;
} GuideAudioFiles;

s16 g_GuideSequence, g_GuideVab, g_BodyTransfer;
u8 g_GuideMasterVolume, g_DeferBodyRead;
GuideAudioFiles* g_PendingBank;
extern GuideCallback g_ReadBank;
extern u8 g_BankHeader[], g_BankBody[], g_SequenceData[], g_AlternateBody[];

void SsUtReverbOff(void);
void SsVabClose(s16 vab);
s16 SsVabOpenHead(u8* header, s32 id);
void SsSeqSetVol(s16 seq, s16 left, s16 right);
void SsSeqPlay(s16 seq, s16 mode, s16 loops);
void GuideStopVoices(s32 mode);
void GuideFlushVoices(void);
void GuideWaitRead(s32 mode);
void GuideSeekFile(s32 offset);
void GuideBeginPackedRead(u8* dest);
void GuideEndPackedRead(u8* dest);
void GuideReadFile(s32 size, u8* dest);
s16 GuideOpenSequence(u8* data, s16 vab);

void GuideBeginBank(GuideAudioFiles* files) {
    SsUtReverbOff();
    if (g_GuideSequence != -1) {
        SsSeqSetVol(g_GuideSequence, 0, 0);
        VSync(0);
        SsSeqStop(g_GuideSequence);
        SsSeqClose(g_GuideSequence);
        g_GuideSequence = -1;
    }
    GuideSeekFile(files->headerOffset);
    if (g_GuideVab != -1) {
        SsVabClose(g_GuideVab);
    }
    GuideBeginPackedRead(g_BankHeader);
}

void GuideReadBank(GuideAudioFiles* files) {
    GuideWaitRead(0);
    GuideEndPackedRead(g_BankHeader);
    g_GuideVab = SsVabOpenHead(g_BankHeader, -1);
    GuideSeekFile(files->bodyOffset);
    if (g_DeferBodyRead) {
        g_PendingBank = files;
    } else {
        GuideReadFile(files->bodySize, g_BankBody);
    }
}

void GuideReadPendingBank(void) {
    if (g_DeferBodyRead) {
        GuideReadFile(g_PendingBank->bodySize, g_BankBody);
    }
}

void GuideTransferBank(GuideAudioFiles* files) {
    GuideWaitRead(0);
    g_PendingBank = NULL;
    g_BodyTransfer = SsVabTransBodyPartly(g_BankBody, files->transferSize, g_GuideVab);
    if (g_BodyTransfer == -2) {
        GuideSeekFile(files->tailOffset);
        SsVabTransCompleted(SS_WAIT_COMPLETED);
        GuideReadFile(files->tailSize, g_BankBody);
        GuideWaitRead(0);
        SsVabTransBodyPartly(g_BankBody, files->tailTransferSize, g_GuideVab);
    }
    GuideSeekFile(files->sequenceOffset);
    GuideBeginPackedRead(g_SequenceData);
}

void GuideFinishBank(GuideAudioFiles* files, s16 reverb, s16 left, s16 right) {
    SsVabTransCompleted(SS_WAIT_COMPLETED);
    if (reverb) {
        SsUtSetReverbType(reverb);
    }
    SsStart();
    if (g_GuideSequence != -1) {
        SsSeqStop(g_GuideSequence);
        SsSeqClose(g_GuideSequence);
        g_GuideSequence = -1;
    }
    GuideWaitRead(0);
    GuideEndPackedRead(g_SequenceData);
    GuideCloseFile();
    if (g_GuideSequence == -1) {
        g_GuideSequence = GuideOpenSequence(g_SequenceData, g_GuideVab);
        GuideEnableReverb(left, right);
    }
    SsSetMVol(64, 64);
}

void GuideLoadBank(GuideAudioFiles* files, s16 reverb, s16 left, s16 right) {
    g_ReadBank = NULL;
    g_DeferBodyRead = 0;
    GuideBeginBank(files);
    GuideReadBank(files);
    GuideTransferBank(files);
    GuideFinishBank(files, reverb, left, right);
    g_ReadBank = GuideReadPendingBank;
    g_DeferBodyRead = 1;
}

void GuideLoadBankAlternate(GuideAudioFiles* files, s16 reverb, s16 left, s16 right) {
    g_ReadBank = NULL;
    g_DeferBodyRead = 0;
    GuideBeginBank(files);
    GuideWaitRead(0);
    GuideEndPackedRead(g_BankHeader);
    g_GuideVab = SsVabOpenHead(g_BankHeader, -1);
    GuideSeekFile(files->bodyOffset);
    GuideReadFile(files->bodySize, g_AlternateBody);
    GuideWaitRead(0);
    g_BodyTransfer = SsVabTransBodyPartly(g_AlternateBody, files->transferSize, g_GuideVab);
    if (g_BodyTransfer == -2) {
        GuideSeekFile(files->tailOffset);
        SsVabTransCompleted(SS_WAIT_COMPLETED);
        GuideReadFile(files->tailSize, g_AlternateBody);
        GuideWaitRead(0);
        SsVabTransBodyPartly(g_AlternateBody, files->tailTransferSize, g_GuideVab);
    }
    GuideSeekFile(files->sequenceOffset);
    GuideBeginPackedRead(g_SequenceData);
    GuideFinishBank(files, reverb, left, right);
    g_ReadBank = GuideReadPendingBank;
    g_DeferBodyRead = 1;
}

void GuideCloseAudio(void) {
    SsSetMVol(0, 0);
    if (g_GuideSequence != -1) {
        SsSeqStop(g_GuideSequence);
        SsSeqClose(g_GuideSequence);
        g_GuideSequence = -1;
    }
    SsUtReverbOff();
    GuideStopVoices(0);
    GuideFlushVoices();
    if (g_GuideVab != -1) {
        SsVabClose(g_GuideVab);
        g_GuideVab = -1;
    }
}

void GuidePlaySequence(s16 seq, u8 left, u8 right) {
    SsSetSerialVol(SS_SERIAL_A, 0x3FFF, 0x3FFF);
    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    SsSetMVol(g_GuideMasterVolume, g_GuideMasterVolume);
    SsSeqSetVol(seq, left, right);
    SsSeqPlay(seq, 1, 0);
}
