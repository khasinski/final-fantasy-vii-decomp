//! PSYQ=3.3 CC1=2.6.3
// The shapes of the poison dome of the effect bioga1, in front of its model.
#include "../magic/effect_data.h"
#include "../magic/bioga1.h"

extern SVECTOR g_Bioga1DomeShape1[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape2[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape3[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape4[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape5[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape6[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape7[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape8[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape9[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape10[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape11[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape12[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape13[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape14[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape15[DOME_VERTEX_COUNT];
extern SVECTOR g_Bioga1DomeShape16[DOME_VERTEX_COUNT];

// One for each frame, again from the first after the last.
SVECTOR* g_MagicDomeFrames[16] = {
    g_Bioga1DomeShape1, g_Bioga1DomeShape2, g_Bioga1DomeShape3, g_Bioga1DomeShape4,
    g_Bioga1DomeShape5, g_Bioga1DomeShape6, g_Bioga1DomeShape7, g_Bioga1DomeShape8,
    g_Bioga1DomeShape9, g_Bioga1DomeShape10, g_Bioga1DomeShape11, g_Bioga1DomeShape12,
    g_Bioga1DomeShape13, g_Bioga1DomeShape14, g_Bioga1DomeShape15, g_Bioga1DomeShape16,
};
