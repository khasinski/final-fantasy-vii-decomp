//! PSYQ=3.3 CC1=2.7.2 UNROLL=true

#include <game.h>
#include "chocobo_retail.h"

void ChocoboSetNodeStep(s16 node) {
    if (node > 0x80) {
        g_ChocoboTrackHolder.track->nodes[node - 0x80].step = -1;
    } else {
        g_ChocoboTrackHolder.track->nodes[node].step = 1;
    }
}
