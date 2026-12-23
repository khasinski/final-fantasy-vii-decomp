//! PSYQ=3.3 CC1=2.7.2
#include "beam.h"

void MagicStart(); // called without a prototype

void MagicStartWhite(void) {
    g_MagicOrange = 0;
    MagicStart();
}

void MagicStartOrange(void) {
    g_MagicOrange = 1;
    MagicStart();
}
