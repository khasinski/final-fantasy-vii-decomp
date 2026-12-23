//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The releases outside Japan have longer names and codes for common pairs of letters.
#if !defined(RETAIL_JP) && !defined(RETAIL_JP_INT)
#define RETAIL
#define NAME_LENGTH 9
#endif
#include "../../PREVIEWS/overlays/field/field_dialog.c"
