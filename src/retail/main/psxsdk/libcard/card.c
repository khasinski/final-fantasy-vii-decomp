//! PSYQ=3.5
#include "common.h"

void _new_card(void);
long _card_write(long chan, long block, u8* buf);

// Write to the test sector of the card, which ends its state of a newly inserted one.
long _card_clear(long chan) {
    _new_card();
    return _card_write(chan, 0x3F, NULL);
}
