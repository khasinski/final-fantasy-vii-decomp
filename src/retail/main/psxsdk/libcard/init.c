//! PSYQ=3.5
#include "common.h"
#include <libapi.h>

void EnterCriticalSection(void);
void ExitCriticalSection(void);
void InitCARD2(long padEnabled);
void StartCARD2(void);
void StopCARD2(void);

// patch.c, end.c: assembly of Sony that corrects the kernel
void _patch_card(void);
void _patch_card2(void);
void _ExitCard(void);

void InitCARD(long padEnabled) {
    ChangeClearPAD(0);
    EnterCriticalSection();
    InitCARD2(padEnabled);
    _patch_card();
    _patch_card2();
    ExitCriticalSection();
}

long StartCARD(void) {
    EnterCriticalSection();
    StartCARD2();
    ChangeClearPAD(0);
    ExitCriticalSection();
}

long StopCARD(void) {
    StopCARD2();
    _patch_card2();
    _ExitCard();
}
