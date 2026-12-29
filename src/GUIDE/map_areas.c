//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "map.h"

void GuideCopyMapAreas(GuideMap* map, GuideMapArea* areas) {
    s32 i;

    for (i = 0; i < map->count; i++) {
        areas[i] = map->areas[i];
    }
}
