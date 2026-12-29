//! PSYQ=4.0
#include "display.h"

// The library links these in place of the polygon routines that the program does not use. Each one
// prints its name on the first call and returns the packet buffer without adding anything.
#define MISSING(name)                                                                      \
    u8* Gs##name(void* polygons, SVECTOR* vertices, SVECTOR* normals, u8* packets) {       \
        static s32 reported = 0;                                                           \
                                                                                           \
        if (!reported) {                                                                   \
            printf(#name "\n");                                                            \
            reported = 1;                                                                  \
        }                                                                                  \
        return packets;                                                                    \
    }

// Most of the routines without light take no normals.
#define MISSING_UNLIT(name)                                                                \
    u8* Gs##name(void* polygons, SVECTOR* vertices, u8* packets) {                         \
        static s32 reported = 0;                                                           \
                                                                                           \
        if (!reported) {                                                                   \
            printf(#name "\n");                                                            \
            reported = 1;                                                                  \
        }                                                                                  \
        return packets;                                                                    \
    }

MISSING(PrstF3NL)
MISSING(PrstF3LFG)
MISSING(PrstF3L)
MISSING(PrstNF3)
MISSING(TMDdivF3NL)
MISSING(TMDdivF3LFG)
MISSING(TMDdivF3L)
MISSING_UNLIT(TMDdivNF3)
MISSING(PrstG3NL)
MISSING(PrstG3LFG)
MISSING(PrstG3L)
MISSING(PrstNG3)
MISSING(TMDdivG3NL)
MISSING(TMDdivG3LFG)
MISSING(TMDdivG3L)
MISSING_UNLIT(TMDdivNG3)
MISSING(PrstTF3NL)
MISSING(PrstTF3LFG)
MISSING(PrstTF3L)
MISSING(PrstTNF3)
MISSING(TMDdivTF3NL)
MISSING(TMDdivTF3LFG)
MISSING(TMDdivTF3L)
MISSING(TMDdivTNF3)
MISSING(PrstTG3NL)
MISSING(PrstTG3LFG)
MISSING(PrstTG3L)
MISSING(PrstTNG3)
MISSING(TMDdivTG3NL)
MISSING(TMDdivTG3LFG)
MISSING(TMDdivTG3L)
MISSING_UNLIT(TMDdivTNG3)
MISSING(PrstF4NL)
MISSING(PrstF4LFG)
MISSING(PrstF4L)
MISSING(PrstNF4)
MISSING(TMDdivF4NL)
MISSING(TMDdivF4LFG)
MISSING(TMDdivF4L)
MISSING_UNLIT(TMDdivNF4)
MISSING(PrstG4NL)
MISSING(PrstG4LFG)
MISSING(PrstG4L)
MISSING(PrstNG4)
MISSING(TMDdivG4NL)
MISSING(TMDdivG4LFG)
MISSING(TMDdivG4L)
MISSING_UNLIT(TMDdivNG4)
MISSING(PrstTF4NL)
MISSING(PrstTF4LFG)
MISSING(PrstTF4L)
MISSING(PrstTNF4)
MISSING(TMDdivTF4NL)
MISSING(TMDdivTF4LFG)
MISSING(TMDdivTF4L)
MISSING_UNLIT(TMDdivTNF4)
MISSING(PrstTG4NL)
MISSING(PrstTG4LFG)
MISSING(PrstTG4L)
MISSING(PrstTNG4)
MISSING(TMDdivTG4NL)
MISSING(TMDdivTG4LFG)
MISSING(TMDdivTG4L)
MISSING_UNLIT(TMDdivTNG4)
MISSING(TMDfastF3NL)
MISSING(TMDfastF3LFG)
MISSING(TMDfastF3L)
MISSING_UNLIT(TMDfastNF3)
MISSING(TMDfastG3NL)
MISSING(TMDfastG3LFG)
MISSING(TMDfastG3L)
MISSING_UNLIT(TMDfastNG3)
MISSING(TMDfastTF3NL)
MISSING(TMDfastTF3LFG)
MISSING(TMDfastTF3L)
MISSING_UNLIT(TMDfastTNF3)
MISSING(TMDfastTG3NL)
MISSING(TMDfastTG3LFG)
MISSING(TMDfastTG3L)
MISSING_UNLIT(TMDfastTNG3)
MISSING(TMDfastF4NL)
MISSING(TMDfastF4LFG)
MISSING(TMDfastF4L)
MISSING_UNLIT(TMDfastNF4)
MISSING(TMDfastG4NL)
MISSING(TMDfastG4LFG)
MISSING(TMDfastG4L)
MISSING_UNLIT(TMDfastNG4)
MISSING(TMDfastTF4NL)
MISSING(TMDfastTF4LFG)
MISSING(TMDfastTF4L)
MISSING_UNLIT(TMDfastTNF4)
MISSING(TMDfastTG4NL)
MISSING(TMDfastTG4LFG)
MISSING(TMDfastTG4L)
MISSING_UNLIT(TMDfastTNG4)
MISSING(TMDfastF3GL)
MISSING(TMDfastF3GLFG)
MISSING(TMDfastF3GNL)
MISSING(TMDfastG3GL)
MISSING(TMDfastG3GLFG)
MISSING(TMDfastG3GNL)
MISSING(PrstF3GL)
MISSING(PrstF3GLFG)
MISSING(PrstF3GNL)
MISSING(PrstG3GL)
MISSING(PrstG3GLFG)
MISSING(PrstG3GNL)
