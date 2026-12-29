#ifndef GUIDE_FILE_H
#define GUIDE_FILE_H

#include "guide.h"

enum { FILE_HOST, FILE_CD, FILE_STREAM, FILE_REOPEN };

s32 GuideWaitForPadInit(void);
s32 GuideReadBlock(s32 file, u8* dst, u32 size);
s32 GuideHostOpen(char* path, s32 flags, s32 mode);
void GuideHostClose(s32 file);
s32 GuideHostSeek(s32 file, s32 offset, s32 origin);
void GuideInitHost(void);
void GuideAdvancePosition(CdlLOC* pos, s32 sectors);
void GuideSetFileReader(void);
void GuideReadFileSync(s32 size, u8* dest);
s32 GuideFindIndexedFile(CdlFILE* file, char* name);
void GuideBeginDisc(void);
void GuideEndDisc(void);
void GuideSetDiscPosition(CdlLOC* position);
s32 GuidePollDisc(s32 mode);
void GuideRestartDisc(void);
void GuideSuspendSource(void);
void GuideResumeSource(void);

#endif
