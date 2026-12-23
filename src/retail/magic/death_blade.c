//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

void MagicProjectDeathBlade(MagicDeathTrail* trail, SVECTOR* grip, SVECTOR* tip) {
    trail->depth = RotTransPers(grip, &trail->points[0], &trail->depthCue, &trail->flag);
    RotTransPers(tip, &trail->points[1], &trail->depthCue, &trail->flag);
}
