//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

extern SnowPos g_SnowPos15[], g_SnowPos50[], g_SnowPos61[], g_SnowPos63[], g_SnowPos115[], g_SnowPos233[];
extern SnowPos g_SnowPos277[], g_SnowPos317[], g_SnowPos318[], g_SnowPos319[], g_SnowPos320[], g_SnowPos321[];
extern SnowPos g_SnowPos322[], g_SnowPos323[], g_SnowPos324[], g_SnowPos325[], g_SnowPos330[], g_SnowPos332[];
extern SnowPos g_SnowPos333[], g_SnowPos334[], g_SnowPos335[], g_SnowPos336[], g_SnowPos337[], g_SnowPos371[];
extern SnowPos g_SnowPos373[], g_SnowPos375[], g_SnowPos377[], g_SnowPos379[], g_SnowPos381[], g_SnowPos385[];
extern SnowPos g_SnowPos387[], g_SnowPos389[], g_SnowPos391[], g_SnowPos468[], g_SnowPos470[], g_SnowPos477[];
extern SnowPos g_SnowPos478[], g_SnowPos483[], g_SnowPos484[], g_SnowPos486[], g_SnowPos487[], g_SnowPos488[];
extern SnowIciclePos g_SnowPos519[], g_SnowPos520[], g_SnowPos525[], g_SnowPos526[], g_SnowPos527[];
extern SnowIciclePos g_SnowPos528[], g_SnowPos529[], g_SnowPos530[], g_SnowPos531[], g_SnowPos532[];
extern SnowIciclePos g_SnowPos533[], g_SnowPos534[], g_SnowPos535[], g_SnowPos536[];

extern s16 g_SnowWallHeight[];
extern s32 g_SnowSpeed;

// A rider below the edge of the wall falls back with at least a set speed.
static inline void SnowCheckWall(s32 section, s32 start) {
    SnowScriptState* state;
    s32 step;
    s32 speed;

    if (section == g_SnowCurSec) {
        step = (s16)g_SnowGoalTimer - start >> 1;
        if (step >= 0) {
            state = &g_SnowRider.state;
            // Without the block the compiler folds the pointer back into the global.
            do {
                if (state->bytes[0] != 11 &&
                    (g_SnowRider.ground - g_SnowRider.position.vy) >> 12 > g_SnowWallHeight[step]) {
                    speed = g_SnowSpeed;
                    state->value = 11;
                    if (speed < 0) {
                        speed = -speed;
                    }
                    if (speed < 0x40000) {
                        speed = 0x40000;
                    }
                    g_SnowSpeed = speed;
                    SnoboPlayChannelSfx(2, 0x10C, 0);
                }
            } while (0);
        }
    }
}

void SnowSection15(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSign(section, 0xED, 0xADC, &g_SnowPos15[0]);
    }
}

void SnowSection50(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, 0xEA, 0x726, &g_SnowPos50[0]);
    }
}

void SnowSection61(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSign(section, 0xED, 0xF1E, &g_SnowPos61[0]);
    }
}

void SnowSection62(s32 section, s32 enter) {
}

void SnowSection63(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSign(section, 0xEF, 0xB90, &g_SnowPos63[0]);
    }
}

void SnowSection91(s32 section, s32 enter) {
}

void SnowSection115(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, 0xEA, 0xE00, &g_SnowPos115[0]);
    }
}

void SnowSection230(s32 section, s32 enter) {
}

void SnowSection231(s32 section, s32 enter) {
}

void SnowSection233(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnFlagRow(section);
    }
}

void SnowSection277(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, 0xEC, 0xF55, &g_SnowPos277[0]);
    }
}

void SnowSection317(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos317[0]);
    }
}

void SnowSection318(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoulder(section, 0, &g_SnowPos318[1]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos318[0]);
    }
}

void SnowSection319(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos319[0]);
        SnowSpawnBoulder(section, 1, &g_SnowPos319[1]);
    }
}

void SnowSection320(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos320[0]);
        SnowSpawnBoulder(section, 0, &g_SnowPos320[1]);
    }
}

void SnowSection321(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos321[0]);
        SnowSpawnBoulder(section, 1, &g_SnowPos321[1]);
    }
}

void SnowSection322(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos322[0]);
        SnowSpawnBoulder(section, 0, &g_SnowPos322[1]);
    }
}

void SnowSection323(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos323[0]);
        SnowSpawnBoulder(section, 1, &g_SnowPos323[1]);
    }
}

void SnowSection324(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoulder(section, 0, &g_SnowPos324[0]);
    }
}

void SnowSection325(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos325[0]);
    }
}

void SnowSection330(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoulder(section, 2, &g_SnowPos330[0]);
    }
}

void SnowSection332(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoulder(section, 3, &g_SnowPos332[0]);
        SnowSpawnBoulder(section, 0, &g_SnowPos332[1]);
    }
}

void SnowSection333(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos333[0]);
    }
}

void SnowSection334(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoulder(section, 1, &g_SnowPos334[1]);
        SnowSpawnPillar(section, 0x238, &g_SnowPos334[0]);
    }
}

void SnowSection335(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos335[1]);
        SnowSpawnBoulder(section, 0, &g_SnowPos335[0]);
    }
}

void SnowSection336(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoulder(section, 2, &g_SnowPos336[0]);
        SnowSpawnBoulder(section, 1, &g_SnowPos336[1]);
    }
}

void SnowSection337(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, 0x238, &g_SnowPos337[0]);
    }
}

void SnowSection371(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos371[0]);
    }
}

void SnowSection373(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos373[0]);
    }
}

void SnowSection375(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos375[0]);
    }
}

void SnowSection377(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos377[0]);
    }
}

void SnowSection379(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos379[0]);
    }
}

void SnowSection381(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos381[0]);
    }
}

void SnowSection385(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos385[0]);
    }
}

void SnowSection387(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos387[0]);
    }
}

void SnowSection389(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos389[0]);
    }
}

void SnowSection391(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, 0x98E, &g_SnowPos391[0]);
    }
}

void SnowSection468(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 0, &g_SnowPos468[0]);
        SnowSpawnSnowball(section, 0x600, 1, &g_SnowPos468[1]);
    }
}

void SnowSection470(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 0, &g_SnowPos470[0]);
        SnowSpawnSnowball(section, 0x600, 1, &g_SnowPos470[1]);
    }
}

void SnowSection477(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 3, &g_SnowPos477[0]);
    }
}

void SnowSection478(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 2, &g_SnowPos478[0]);
    }
}

void SnowSection483(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 1, &g_SnowPos483[0]);
        SnowSpawnSnowball(section, 0x600, 0, &g_SnowPos483[1]);
    }
}

void SnowSection484(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 3, &g_SnowPos484[0]);
    }
}

void SnowSection486(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 3, &g_SnowPos486[0]);
    }
}

void SnowSection487(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 2, &g_SnowPos487[0]);
    }
}

void SnowSection488(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 1, &g_SnowPos488[0]);
    }
}

void SnowSection491(s32 section, s32 enter) {
    SnowCheckWall(section, 60);
}

void SnowSection492(s32 section, s32 enter) {
    SnowCheckWall(section, 48);
}

void SnowSection518(s32 section, s32 enter) {
    if (enter) {
        SnoboPlayChannelSfx(4, 0xCD, 0);
    }
}

void SnowSection519(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 0, &g_SnowPos519[0]);
        SnowSpawnIcicle(section, 0xA00, 2, &g_SnowPos519[1]);
        SnowSpawnIcicle(section, 0x400, 3, &g_SnowPos519[2]);
    }
}

void SnowSection520(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0x800, 0, &g_SnowPos520[0]);
        SnowSpawnIcicle(section, 0x300, 2, &g_SnowPos520[1]);
    }
}

void SnowSection525(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0xC00, 2, &g_SnowPos525[0]);
        SnowSpawnIcicle(section, 0, 1, &g_SnowPos525[1]);
        SnowSpawnIcicle(section, 0x700, 2, &g_SnowPos525[2]);
    }
}

void SnowSection526(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0x600, 2, &g_SnowPos526[0]);
        SnowSpawnIcicle(section, 0xC00, 2, &g_SnowPos526[1]);
    }
}

void SnowSection527(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0x600, 2, &g_SnowPos527[0]);
        SnowSpawnIcicle(section, 0xC00, 2, &g_SnowPos527[1]);
    }
}

void SnowSection528(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0xE00, 0, &g_SnowPos528[0]);
        SnowSpawnIcicle(section, 0x700, 0, &g_SnowPos528[1]);
        SnowSpawnIcicle(section, 0x100, 0, (SnowIciclePos*)&g_SnowPos528[1].pos.z);
        SnowSpawnIcicle(section, 0x300, 0, &g_SnowPos528[2]);
    }
}

void SnowSection529(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 2, &g_SnowPos529[0]);
        SnowSpawnIcicle(section, 0x800, 2, &g_SnowPos529[1]);
        SnowSpawnIcicle(section, 0x400, 3, &g_SnowPos529[2]);
    }
}

void SnowSection530(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 0, &g_SnowPos530[0]);
        SnowSpawnIcicle(section, 0x100, 2, &g_SnowPos530[1]);
    }
}

void SnowSection531(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 0, &g_SnowPos531[0]);
        SnowSpawnIcicle(section, 0x500, 2, &g_SnowPos531[1]);
    }
}

void SnowSection532(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 0, &g_SnowPos532[0]);
        SnowSpawnIcicle(section, 0, 3, &g_SnowPos532[1]);
    }
}

void SnowSection533(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 2, &g_SnowPos533[0]);
        SnowSpawnIcicle(section, 0xC00, 0, &g_SnowPos533[1]);
    }
}

void SnowSection534(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0x300, 2, &g_SnowPos534[0]);
        SnowSpawnIcicle(section, 0xF00, 3, &g_SnowPos534[1]);
    }
}

void SnowSection535(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 0, &g_SnowPos535[0]);
        SnowSpawnIcicle(section, 0x400, 0, &g_SnowPos535[1]);
        SnowSpawnIcicle(section, 0x800, 2, &g_SnowPos535[2]);
        SnowSpawnIcicle(section, 0xC00, 2, &g_SnowPos535[3]);
    }
}

void SnowSection536(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, 0, 1, &g_SnowPos536[0]);
        SnowSpawnIcicle(section, 0x200, 2, &g_SnowPos536[1]);
    }
}
