#ifndef GUIDE_DISC_H
#define GUIDE_DISC_H

#include "guide.h"

enum { DISC_IDLE = -1, DISC_MODE = 1, DISC_SEEK, DISC_READ, DISC_PAUSE };

void GuideSendDiscCommand(s32 command, u8* arg);
void GuideInstallCdCallbacks(s32 lock);
void GuideRestoreCdCallbacks(s32 lock);
void GuideDiscReady(u8 status, u8* result);
void GuideDiscSync(u8 status, u8* result);
void GuideStopDisc(void);
void GuideRetryDisc(u8* mode);
void GuideRestartDisc(void);
void GuideFlushDisc(void);

#endif
