//! PSYQ=3.3 CC1=2.6.3
// The small and the large map in the corner of the screen.
#include "world_private.h"

#define NUM_MARKERS 6

extern POLY_FT4 g_WorldUiLargeMaps[2];
extern SPRT g_WorldUiSmallMaps[2];
extern POLY_G3 g_WorldUiArrows[2];
extern s32 g_WorldUiMarkerColors[NUM_MARKERS];
extern SPRT_8 g_WorldUiMarkers[2][NUM_MARKERS];
extern DR_MODE g_WorldUiMapModes[2];
extern DR_MODE g_WorldUiMarkerModes[2];
extern DR_MODE g_WorldUiArrowModes[2];

void WmUiMapCreate(void) {
    s32 i;
    s32 j;
    SPRT_8* marker;

    for (i = 0; i < 2; i++) {
        setPolyFT4(&g_WorldUiLargeMaps[i]);
        setSemiTrans(&g_WorldUiLargeMaps[i], 1);
        g_WorldUiLargeMaps[i].tpage = getTPage(0, 0, 704, 256);

        setSprt(&g_WorldUiSmallMaps[i]);
        setSemiTrans(&g_WorldUiSmallMaps[i], 1);
        SetDrawMode(&g_WorldUiMapModes[i], 0, 1, getTPage(0, 0, 576, 256), NULL);

        for (j = 0; j < NUM_MARKERS; j++) {
            marker = &g_WorldUiMarkers[i][j];
            *(s32*)&marker->r0 = g_WorldUiMarkerColors[j];
            setSprt8(marker);
            setSemiTrans(marker, 1);
            marker->u0 = 132;
            marker->clut = getClut(128, 499);
        }
        SetDrawMode(&g_WorldUiMarkerModes[i], 0, 1, getTPage(0, 0, 576, 256), NULL);

        setPolyG3(&g_WorldUiArrows[i]);
        setSemiTrans(&g_WorldUiArrows[i], 1);
        SetDrawMode(&g_WorldUiArrowModes[i], 0, 1, getTPage(0, 1, 576, 256), NULL);
    }
    g_WorldUiMode = g_WorldUiModeSaved = 0;
    g_WorldUiScale = 8;
}
