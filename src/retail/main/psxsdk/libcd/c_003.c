//! PSYQ=3.5
#include "libcd_private.h"
#include "cd_registers.h"

void StUnSetRing() {
    EnterCriticalSection();
    CdDataCallback(NULL);
    CdReadyCallback(NULL);
    *cd_index = 0;
    *cd_request = 0;
    ExitCriticalSection();
}
