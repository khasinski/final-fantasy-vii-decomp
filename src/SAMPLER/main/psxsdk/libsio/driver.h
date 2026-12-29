#ifndef LIBSIO_DRIVER_H
#define LIBSIO_DRIVER_H

#include "common.h"

typedef struct SioFile SioFile;

void SioInit(void);
s32 SioOpen(SioFile* file);
s32 SioTransfer(SioFile* file, s32 operation);
void SioClose(SioFile* file);
void SioHandleInterrupt(void);
s32 SioCheckInterrupt(void);

#endif
