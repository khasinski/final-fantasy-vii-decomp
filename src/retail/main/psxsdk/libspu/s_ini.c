//! PSYQ=3.5
//! SAMPLER: PSYQ=3.3
#include <kernel.h>
#include <libapi.h>
#include <libetc.h>
#include "libspu_private.h"

#ifdef VERSION_SAMPLER
// Only the startup routines, without the later initialization of the allocator and queue.
extern int _spu_startState;
extern volatile s32 _spu_initState0;
extern volatile s32 _spu_initState1;
#else
int _spu_EVdma = 0;
int _spu_keystat = 0;
int _spu_trans_mode = 0;
int _spu_rev_flag = 0;
int _spu_rev_reserve_wa = 0;
int _spu_rev_offsetaddr = 0;
SpuReverbAttr _spu_rev_attr = {0};
volatile s32 _spu_RQvoice = 0;
volatile s32 _spu_RQmask = 0;
unsigned short _spu_voice_centerNote[] = {
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
};
int _spu_zerobuf[256] = {};
int _spu_env = 0;
int _spu_isCalled = 0;
#endif

void _SpuInit(int bHot) {
#ifdef VERSION_SAMPLER
    ResetCallback();
    _spu_init(bHot);
#else
    int i;

    ResetCallback();
    _spu_init(bHot);

    if (bHot == 0) {
        for (i = 0; i < NUM_VOICES; i++) {
            _spu_voice_centerNote[i] = 0xC000;
        }
    }
#endif
    SpuStart();
    _spu_rev_flag = 0;
    _spu_rev_reserve_wa = 0;
    _spu_rev_attr.mode = 0;
    _spu_rev_attr.depth.left = 0;
    _spu_rev_attr.depth.right = 0;
    _spu_rev_attr.delay = 0;
    _spu_rev_attr.feedback = 0;
#ifdef VERSION_SAMPLER
    _spu_rev_offsetaddr = _spu_rev_startaddr[_spu_rev_attr.mode];
#else
    _spu_rev_offsetaddr = _spu_rev_startaddr[0];
#endif
    _spu_FsetRXX(SPU_RXX_REV_WA_START_ADDR, _spu_rev_offsetaddr, 0);
#ifndef VERSION_SAMPLER
    _spu_AllocBlockNum = 0;
    _spu_AllocLastNum = 0;
    _spu_memList = 0;
#endif
    _spu_trans_mode = 0;
    _spu_transMode = 0;
    _spu_keystat = 0;
#ifdef VERSION_SAMPLER
    _spu_initState0 = 0;
    _spu_initState1 = 0;
#else
    _spu_RQmask = 0;
    _spu_RQvoice = 0;
    _spu_env = 0;
#endif
}

void SpuStart(void) {
    if (_spu_isCalled == 0) {
        _spu_isCalled = 1;
        EnterCriticalSection();
#ifdef VERSION_SAMPLER
        _spu_startState = 0;
#endif
        _SpuDataCallback(_spu_FiDMA);
        _spu_EVdma = OpenEvent(HwSPU, EvSpCOMP, EvMdNOINTR, NULL);
        EnableEvent(_spu_EVdma);
        ExitCriticalSection();
    }
}
