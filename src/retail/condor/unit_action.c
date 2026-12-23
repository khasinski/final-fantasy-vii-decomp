//! PSYQ=3.3
#include "condor.h"

void CondorUpdateShooterUnit(CondorUnit* unit);
void CondorUpdateRepairUnit(CondorUnit* unit);
void CondorUpdateEnemyUnit(CondorUnit* unit);
void CondorUpdateFighterUnit(CondorUnit* unit);
void CondorUpdateGuardUnit(CondorUnit* unit);
void CondorUpdateBomberUnit(CondorUnit* unit);
s16 CondorFindNeighborNav(CondorUnit* unit);
s16 CondorSlideAlongEdge(CondorUnit* unit);
void CondorChooseUnitAction(CondorUnit* unit, s32 index);

void CondorUpdateUnitAction(CondorUnit* unit, s32 index) {
    u16 flags;

    flags = unit->flags;
    if (flags & 0x40) {
        CondorHealUnit(unit);
    }
    if (!(flags & 0x50)) {
        CondorChooseUnitAction(unit, index);
    }
}
