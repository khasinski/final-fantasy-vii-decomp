//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

extern SnowPos g_SnowPos8[], g_SnowPos16[], g_SnowPos20[], g_SnowPos26[], g_SnowPos31[], g_SnowPos32[];
extern SnowPos g_SnowPos40[], g_SnowPos48[], g_SnowPos56[], g_SnowPos58[], g_SnowPos66[], g_SnowPos73[];
extern SnowPos g_SnowPos74[], g_SnowPos75[], g_SnowPos76[], g_SnowPos79[], g_SnowPos85[], g_SnowPos132[];
extern SnowPos g_SnowPos133[], g_SnowPos138[], g_SnowPos146[], g_SnowPos148[], g_SnowPos156[], g_SnowPos161[];
extern SnowPos g_SnowPos163[], g_SnowPos236[], g_SnowPos239[], g_SnowPos243[], g_SnowPos248[], g_SnowPos252[];
extern SnowPos g_SnowPos256[], g_SnowPos265[], g_SnowPos269[], g_SnowPos270[], g_SnowPos301[], g_SnowPos316[];
extern SnowPos g_SnowPos326[], g_SnowPos327[], g_SnowPos329[], g_SnowPos331[], g_SnowPos338[], g_SnowPos340[];
extern SnowPos g_SnowPos342[], g_SnowPos344[], g_SnowPos346[], g_SnowPos383[], g_SnowPos393[], g_SnowPos401[];
extern s32 g_SnowPos358[][8], g_SnowPos359[][8], g_SnowPos360[][8], g_SnowPos361[][8], g_SnowPos362[][8];
extern s32 g_SnowPos363[][8], g_SnowPos374[][7], g_SnowPos376[][7], g_SnowPos380[][7], g_SnowPos384[][7];
extern s32 g_SnowPos394[][7];

extern SnowPos g_SnowArchPosA, g_SnowArchPosB;
extern SnowPos g_SnowBalloonPosA, g_SnowBalloonPosB, g_SnowBalloonPosC, g_SnowBalloonPosD;
extern SnowPos g_SnowMooglePosA, g_SnowMooglePosB;
extern SnowPos g_SnowFlagPos;
extern SnowOffset g_SnowFlagOffsets[4][4];
extern s16 g_SnowFlagShift[5];
extern s16 g_SnowFlagShiftIndex;

static inline void SnowSpawnRowFlag(s16 section, s32 angle, SnowPos* pos) {
    g_SnowRowFlag.model = 0xE7;
    g_SnowRowFlag.rot.vy = angle;
    g_SnowRowFlag.pos.x = pos->x;
    g_SnowRowFlag.pos.y = pos->y;
    g_SnowRowFlag.pos.z = pos->z;
    SnowSpawnProp(section, &g_SnowRowFlag);
}

void SnowSection8(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x800, &g_SnowPos8[0], 0);
    }
}

void SnowSection16(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xB42, &g_SnowPos16[0], 0);
    }
}

void SnowSection20(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xB73, &g_SnowPos20[0], 0);
    }
}

void SnowSection26(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x772, &g_SnowPos26[0], 0);
    }
}

void SnowSection31(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, 0xEA, 0x43A, &g_SnowPos31[0]);
        SnowSpawnHopper(section, 0xEA, 0x43A, &g_SnowPos31[1]);
    }
}

void SnowSection32(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x41C, &g_SnowPos32[0], 0);
    }
}

void SnowSection40(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x41D, &g_SnowPos40[0], 0);
        SnowSpawnHopper(section, 0xEA, 0x41D, &g_SnowPos40[1]);
        SnowSpawnHopper(section, 0xEA, 0x41D, &g_SnowPos40[2]);
    }
}

void SnowSection48(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, 0xEA, 0x48D, &g_SnowPos48[0]);
        SnowSpawnHopper(section, 0xEA, 0x48D, &g_SnowPos48[1]);
        SnowSpawnBalloon(section, 0x48D, &g_SnowPos48[2], 0);
    }
}

void SnowSection56(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x8C4, &g_SnowPos56[0], 0);
    }
}

void SnowSection58(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xC00, &g_SnowPos58[0], 0);
    }
}

void SnowSection66(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x858, &g_SnowPos66[0], 0);
    }
}

void SnowSection73(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, 0xEB, 0xE3A, &g_SnowPos73[0]);
    }
}

void SnowSection74(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, 0xEB, 0xD1C, &g_SnowPos74[0]);
    }
}

void SnowSection75(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, 0xEB, 0xC00, &g_SnowPos75[0]);
    }
}

void SnowSection76(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, 0xEB, 0xAE5, &g_SnowPos76[0]);
    }
}

void SnowSection79(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x83A, &g_SnowPos79[0], 0);
    }
}

void SnowSection85(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xEE5, &g_SnowPos85[0], 0);
    }
}

void SnowSection132(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos132[0], 0);
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos132[1], 1);
    }
}

void SnowSection133(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos133[0], 2);
    }
}

void SnowSection138(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos138[0], 0);
    }
}

void SnowSection146(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos146[0], 0);
    }
}

void SnowSection148(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos148[0], 1);
    }
}

void SnowSection156(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos156[0], 0);
    }
}

void SnowSection161(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnArch(section, 0xA00, &g_SnowPos161[0]);
        SnowSpawnArch(section, 0xA00, &g_SnowPos161[1]);
    }
}

// The rider ducks or trips under the arch, depending on the height.
void SnowSection163(s32 section, s32 enter) {
    s32 height;

    if (enter) {
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos163[0], 2);
    }
    if (section == g_SnowCurSec && (u32)(g_SnowGoalTimer - 24) < 24 && g_SnowRider.state.bytes[0] != 10 &&
        g_SnowRider.state.bytes[0] != 12) {
        height = (g_SnowRider.ground - g_SnowRider.position.vy) >> 12;
        if (height >= 80) {
            if (height < 448) {
                g_SnowRider.state.value = 12;
                SnoboPlayChannelSfx(2, 0xF0, 0);
            } else if (height < 456) {
                g_SnowRider.state.value = 10;
                SnoboPlayChannelSfx(2, 0xF0, 0);
            }
        }
    }
}

void SnowSection173(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowArchPosA.x = (origin->x - 0x25A) << 12;
        g_SnowArchPosA.y = (origin->y + 2) << 12;
        g_SnowArchPosA.z = (origin->z - 0x1BA) << 12;
        SnowSpawnArch(section, 0xA00, &g_SnowArchPosA);
    }
}

void SnowSection177(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowArchPosB.x = (origin->x + 0x6C1) << 12;
        g_SnowArchPosB.y = (origin->y + 2) << 12;
        g_SnowArchPosB.z = (origin->z - 0xADB) << 12;
        SnowSpawnArch(section, 0xA00, &g_SnowArchPosB);
    }
}

void SnowSection174(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowBalloonPosA.x = (origin->x + 0xF) << 12;
        g_SnowBalloonPosA.y = (origin->y - 0x13D) << 12;
        g_SnowBalloonPosA.z = (origin->z - 0x2C8) << 12;
        SnowSpawnBalloon(section, 0xA00, &g_SnowBalloonPosA, 0);
    }
}

void SnowSection178(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowBalloonPosB.x = (origin->x + 0x5B7) << 12;
        g_SnowBalloonPosB.y = (origin->y - 0x13D) << 12;
        g_SnowBalloonPosB.z = (origin->z - 0x870) << 12;
        SnowSpawnBalloon(section, 0xA00, &g_SnowBalloonPosB, 0);
    }
}

void SnowSection206(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowBalloonPosC.x = (origin->x - 0xA1) << 12;
        g_SnowBalloonPosC.y = (origin->y - 0x17A) << 12;
        g_SnowBalloonPosC.z = (origin->z - 0x377) << 12;
        SnowSpawnBalloon(section, 0xA00, &g_SnowBalloonPosC, 1);
    }
}

void SnowSection210(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowBalloonPosD.x = (origin->x + 0x507) << 12;
        g_SnowBalloonPosD.y = (origin->y - 0x17A) << 12;
        g_SnowBalloonPosD.z = (origin->z - 0x91F) << 12;
        SnowSpawnBalloon(section, 0xA00, &g_SnowBalloonPosD, 1);
    }
}

void SnowSection175(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowMooglePosA.x = (origin->x + 0xD0) << 12;
        g_SnowMooglePosA.y = (origin->y - 0x133) << 12;
        g_SnowMooglePosA.z = (origin->z - 0x7AC) << 12;
        SnowSpawnBalloon(section, 0xA00, &g_SnowMooglePosA, 1);
        g_SnowMooglePosA.y = (origin->y + 0x14D) << 12;
        SnowSpawnMoogle(section, 0xEB, 0xA00, &g_SnowMooglePosA);
    }
}

void SnowSection199(s32 section, s32 enter) {
    SnowPos* origin;

    if (enter) {
        origin = &g_SnowSectionOrigins[section];
        g_SnowMooglePosB.x = (origin->x + 0xD0) << 12;
        g_SnowMooglePosB.y = (origin->y - 0x173) << 12;
        g_SnowMooglePosB.z = (origin->z - 0x7AC) << 12;
        SnowSpawnBalloon(section, 0xA00, &g_SnowMooglePosB, 2);
        g_SnowMooglePosB.y = (origin->y + 0x14D) << 12;
        SnowSpawnMoogle(section, 0xEB, 0xA00, &g_SnowMooglePosB);
    }
}

void SnowSpawnFlagRow(s32 section) {
    SnowPos* origin = &g_SnowSectionOrigins[section];
    SnowOffset* offset = g_SnowFlagOffsets[section & 3];
    s32 shift;
    s16 angle;
    s32 i;

    for (i = 3; i != -1; i--) {
        shift = g_SnowFlagShift[g_SnowFlagShiftIndex];
        g_SnowFlagPos.x = (offset->x + origin->x + shift) << 12;
        g_SnowFlagPos.y = (offset->y + origin->y) << 12;
        g_SnowFlagPos.z = (offset->z + origin->z + shift) << 12;
        angle = i & 1 ? 0xD80 : 0xE80;
        SnowSpawnRowFlag(section, angle, &g_SnowFlagPos);
        if (++g_SnowFlagShiftIndex >= 4) {
            g_SnowFlagShiftIndex = 0;
        }
        offset++;
    }
}

void SnowSection236(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x600, &g_SnowPos236[0], 0);
        SnowSpawnFlagRow(section);
    }
}

void SnowSection239(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x600, &g_SnowPos239[0], 0);
        SnowSpawnFlagRow(section);
    }
}

void SnowSection243(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x600, &g_SnowPos243[0], 0);
        SnowSpawnFlagRow(section);
    }
}

void SnowSection248(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x600, &g_SnowPos248[0], 0);
        SnowSpawnFlagRow(section);
    }
}

void SnowSection252(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x600, &g_SnowPos252[0], 0);
        SnowSpawnFlagRow(section);
    }
}

void SnowSection256(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, 0x600, &g_SnowPos256[0], 0);
        SnowSpawnFlagRow(section);
    }
}

void SnowSection265(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnJumper(section, 0xEC, 0xA00, &g_SnowPos265[0]);
        SnowSpawnJumper(section, 0xEC, 0xA00, &g_SnowPos265[1]);
        SnowSpawnBalloon(section, 0xA00, &g_SnowPos265[2], 0);
    }
}

void SnowSection269(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnJumper(section, 0xEC, 0xDC5, &g_SnowPos269[0]);
    }
}

void SnowSection270(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnJumper(section, 0xEC, 0xE45, &g_SnowPos270[0]);
        SnowSpawnJumper(section, 0xEC, 0xE45, &g_SnowPos270[1]);
        SnowSpawnBalloon(section, 0xE28, &g_SnowPos270[2], 1);
    }
}

void SnowSection301(s32 section, s32 enter) {
    if (enter && g_SnowTotalScore > 60) {
        SnowSpawnBalloon(section, 0xBE3, &g_SnowPos301[0], 3);
    }
}

void SnowSection316(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos316[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos316[1]);
    }
}

void SnowSection326(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos326[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos326[1]);
    }
}

void SnowSection327(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos327[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos327[1]);
    }
}

void SnowSection329(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos329[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos329[1]);
    }
}

void SnowSection331(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoulder(section, 3, &g_SnowPos331[2]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos331[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos331[1]);
    }
}

void SnowSection338(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos338[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos338[1]);
    }
}

void SnowSection340(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos340[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos340[1]);
    }
}

void SnowSection342(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos342[0]);
        SnowSpawnBoulder(section, 3, &g_SnowPos342[1]);
        SnowSpawnBoulder(section, 2, &g_SnowPos342[2]);
    }
}

void SnowSection344(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos344[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos344[1]);
    }
}

void SnowSection346(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos346[0]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos346[1]);
    }
}

void SnowSection358(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnWalker(section, 0xA38, g_SnowPos358[0]);
    }
}

void SnowSection359(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnWalker(section, 0x1238, g_SnowPos359[0]);
    }
}

void SnowSection360(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnWalker(section, 0xA38, g_SnowPos360[0]);
    }
}

void SnowSection361(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnWalker(section, 0x1238, g_SnowPos361[0]);
    }
}

void SnowSection362(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnWalker(section, 0xA38, g_SnowPos362[0]);
    }
}

void SnowSection363(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnWalker(section, 0xA38, g_SnowPos363[0]);
        SnowSpawnWalker(section, 0x1238, g_SnowPos363[1]);
    }
}

void SnowSection374(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPatrol(section, 0xD8E, g_SnowPos374[0]);
    }
}

void SnowSection376(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPatrol(section, 0x58E, g_SnowPos376[0]);
    }
}

void SnowSection380(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPatrol(section, 0xD8E, g_SnowPos380[0]);
        SnowSpawnPatrol(section, 0xD8E, g_SnowPos380[1]);
    }
}

void SnowSection383(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos383[0]);
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos383[1]);
    }
}

void SnowSection384(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPatrol(section, 0x58E, g_SnowPos384[0]);
        SnowSpawnPatrol(section, 0xD8E, g_SnowPos384[1]);
    }
}

void SnowSection393(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos393[0]);
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos393[1]);
    }
}

void SnowSection394(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPatrol(section, 0xD8E, g_SnowPos394[0]);
        SnowSpawnPatrol(section, 0x58E, g_SnowPos394[1]);
    }
}

void SnowSection401(s32 section, s32 enter) {
    if (enter && g_SnowTotalScore > 80) {
        SnowSpawnBalloon(section, 0x955, &g_SnowPos401[0], 3);
    }
}
