//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// The place and the rotation of the model that is drawn next.
SVECTOR g_SubDrawPos = {0, 0, 0};
SVECTOR g_SubDrawRot = {0, 0, 0};

// Two submarines: the small one in three colours, and the large one. The points, the faces and the colours lie
// behind the counters of the sea in the module; they are models and stay there.
extern SVECTOR g_SubSmallPoints[52];
extern u32 g_SubSmallFaces[104];
extern SubFaceColors g_SubSmallColors0[104];
extern SubFaceColors g_SubSmallColors1[104];
extern SubFaceColors g_SubSmallColors3[104];
extern SVECTOR g_SubLargePoints[79];
extern u32 g_SubLargeFaces[150];
extern SubFaceColors g_SubLargeColors[150];

// The counts are one higher than the numbers of faces.
SubModel g_SubModels[4] = {
    {g_SubSmallPoints, g_SubSmallFaces, g_SubSmallColors0, 104 + 1},
    {g_SubSmallPoints, g_SubSmallFaces, g_SubSmallColors1, 104 + 1},
    {g_SubLargePoints, g_SubLargeFaces, g_SubLargeColors, 150 + 1},
    {g_SubSmallPoints, g_SubSmallFaces, g_SubSmallColors3, 104 + 1},
};

#ifdef RETAIL_JP
s32 g_SubSeaNear = 3; // nearer triangles of the sea are checked for an overflow
#endif
u32 g_SubSeaLineColor = 0x001008;
// The colours of the sea from the surface down to the ground, as BGR.
u32 g_SubSeaColors[17] = {
    0xFFFFFF, 0xF0F0F0, 0xE0E0E0, 0xD0D0D0, 0xC0C080, 0xC0B060, 0xC0A040, 0xC09020, 0xC08000,
#ifdef RETAIL_JP
    0xA07000, 0x806000, 0x603000, 0x501000, 0x401000, 0x301010, 0x201010, 0x101010,
#else
    0xA07000, 0x806000, 0x604000, 0x501000, 0x401000, 0x301010, 0x201010, 0x101010,
#endif
};
s32 g_SubSeaPolyCount = 0;
s32 g_SubSeaLineBytes = 0;
s32 g_SubSeaBlend = 0;
