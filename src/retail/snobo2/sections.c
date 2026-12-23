//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

extern SnowKindSpot g_SnowBalloons3[], g_SnowBalloons12[], g_SnowBalloons18[], g_SnowBalloons22[];
extern SnowKindSpot g_SnowBalloons29[], g_SnowBalloons35[], g_SnowBalloons40[], g_SnowBalloons48[];
extern SnowKindSpot g_SnowBalloons53[], g_SnowBalloons56[], g_SnowBalloons59[], g_SnowBalloons66[];
extern SnowKindSpot g_SnowBalloons70[], g_SnowBalloons76[], g_SnowBalloons82[], g_SnowBalloons90[];
extern SnowKindSpot g_SnowBalloons99[], g_SnowBalloons106[], g_SnowHoppers108[], g_SnowLooses112[];
extern SnowKindSpot g_SnowBalloons113[], g_SnowLooses113[], g_SnowBalloons119[], g_SnowBalloons125[];
extern SnowKindSpot g_SnowBalloons137[], g_SnowBalloons140[], g_SnowLeftSigns142[], g_SnowLeftSigns143[];
extern SnowKindSpot g_SnowBalloons148[], g_SnowSnowmans149[], g_SnowSnowmans150[], g_SnowBalloons154[];
extern SnowKindSpot g_SnowBalloons159[], g_SnowBalloons167[], g_SnowLeftSigns168[], g_SnowLeftSigns169[];
extern SnowKindSpot g_SnowLeftSigns172[], g_SnowLeftSigns173[], g_SnowBalloons174[], g_SnowBalloons178[];
extern SnowKindSpot g_SnowSnowmans179[], g_SnowSnowmans180[], g_SnowSnowmans181[], g_SnowBalloons184[];
extern SnowKindSpot g_SnowSnowmans194[], g_SnowSnowmans195[], g_SnowSnowmans196[], g_SnowSnowmans197[];
extern SnowKindSpot g_SnowBalloons200[], g_SnowBalloons204[], g_SnowBalloons219[], g_SnowTrialBalloons219[];
extern SnowModelSpot g_SnowModels12[], g_SnowModels205[], g_SnowModels206[], g_SnowModels219[];
extern SnowSpot g_SnowSkierAcrosss142[], g_SnowSkierAcrosss143[], g_SnowBoarderAcrosss172[];
extern SnowSpot g_SnowBoarderAcrosss173[], g_SnowPillars219[];
extern SnowRacerSpot g_SnowSkiers149[], g_SnowSkiers150[], g_SnowBoarders179[], g_SnowBoarders180[];
extern SnowRacerSpot g_SnowBoarders181[];
extern u8 g_SnowBestScore;
extern u32 g_SnowBestTime1;
extern u32 g_SnowBestTime2;

// What was hit lies there for a while and fades away.
void SnowPropFallen(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}

void SnowSection3(s32 section, s32 enter) {
    if (enter && g_SnowBestScore >= 70) {
        SnowSpawnBalloon(section, g_SnowBalloons3);
    }
}

void SnowSection12(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnModel(section, g_SnowModels12);
        if (g_SnowTimeTrial && g_SnowBestTime1 != 0 && g_SnowBestTime1 < SNOW_TRIAL_TIME1) {
            SnowSpawnBalloon(section, g_SnowBalloons12);
        }
    }
    if (!g_SnowBranchSet && g_SnowCurSec == section) {
        g_SnowCourseIdx = 1;
        g_SnowBranchSet = 1;
    }
}

void SnowSection18(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons18);
    }
}

void SnowSection22(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons22);
    }
}

void SnowSection29(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons29);
    }
}

void SnowSection35(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons35);
    }
}

void SnowSection40(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons40);
    }
}

void SnowSection48(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons48);
    }
}

void SnowSection53(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons53);
    }
}

void SnowSection56(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons56);
    }
}

void SnowSection59(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons59);
    }
}

void SnowSection66(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons66);
    }
}

void SnowSection70(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons70);
    }
}

void SnowSection76(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons76);
    }
}

void SnowSection82(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons82);
    }
}

void SnowSection90(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons90);
    }
}

void SnowSection99(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons99);
    }
}

void SnowSection106(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons106);
    }
}

void SnowSection108(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers108);
    }
}

void SnowSection112(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses112);
    }
}

void SnowSection113(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons113);
        SnowSpawnLoose(section, g_SnowLooses113);
        SnowSpawnLoose(section, &g_SnowLooses113[1]);
    }
}

void SnowSection119(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons119);
    }
}

void SnowSection125(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons125);
    }
}

void SnowSection137(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons137);
    }
}

void SnowSection140(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons140);
    }
    SnowCheckArch(section);
}

void SnowSection142(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSkierAcross(section, g_SnowSkierAcrosss142);
        SnowSpawnLeftSign(section, g_SnowLeftSigns142);
    }
}

void SnowSection143(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSkierAcross(section, g_SnowSkierAcrosss143);
        SnowSpawnLeftSign(section, g_SnowLeftSigns143);
    }
}

void SnowSection148(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons148);
    }
}

void SnowSection149(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans149);
        SnowSpawnSkier(section, g_SnowSkiers149);
    }
}

void SnowSection150(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans150);
        SnowSpawnSkier(section, g_SnowSkiers150);
    }
}

void SnowSection154(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons154);
    }
}

void SnowSection159(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons159);
    }
}

void SnowSection167(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons167);
    }
}

void SnowSection168(s32 section, s32 enter) {
    s32 i;

    if (enter) {
        for (i = 0; i < 5; i++) {
            SnowSpawnLeftSign(section, &g_SnowLeftSigns168[i]);
        }
    }
}

void SnowSection169(s32 section, s32 enter) {
    s32 i;

    if (enter) {
        for (i = 0; i < 6; i++) {
            SnowSpawnLeftSign(section, &g_SnowLeftSigns169[i]);
        }
    }
}

void SnowSection172(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoarderAcross(section, g_SnowBoarderAcrosss172);
        SnowSpawnLeftSign(section, g_SnowLeftSigns172);
    }
}

void SnowSection173(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBoarderAcross(section, g_SnowBoarderAcrosss173);
        SnowSpawnLeftSign(section, g_SnowLeftSigns173);
    }
}

void SnowSection174(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons174);
    }
}

void SnowSection178(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons178);
    }
}

void SnowSection179(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans179);
        SnowSpawnBoarder(section, g_SnowBoarders179);
    }
}

void SnowSection180(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans180);
        SnowSpawnBoarder(section, g_SnowBoarders180);
    }
}

void SnowSection181(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans181);
        SnowSpawnBoarder(section, g_SnowBoarders181);
    }
}

void SnowSection184(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons184);
    }
}

void SnowSection194(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans194);
    }
}

void SnowSection195(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans195);
        SnowSpawnSnowman(section, &g_SnowSnowmans195[1]);
    }
}

void SnowSection196(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans196);
        SnowSpawnSnowman(section, &g_SnowSnowmans196[1]);
    }
}

void SnowSection197(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowman(section, g_SnowSnowmans197);
        SnowSpawnSnowman(section, &g_SnowSnowmans197[1]);
    }
}

void SnowSection200(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons200);
    }
    SnowCheckArch(section);
}

void SnowSection204(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons204);
    }
}

void SnowSection205(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnModel(section, g_SnowModels205);
    }
}

void SnowSection206(s32 section, s32 enter) {
    if (enter && g_SnowShortcutOpen206) {
        SnowSpawnModel(section, g_SnowModels206);
    }
}

void SnowSection219(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnModel(section, g_SnowModels219);
        SnowSpawnBalloon(section, g_SnowBalloons219);
        SnowSpawnPillar(section, g_SnowPillars219);
        if (g_SnowTimeTrial && g_SnowBestTime2 != 0 && g_SnowBestTime2 < SNOW_TRIAL_TIME2) {
            SnowSpawnBalloon(section, g_SnowTrialBalloons219);
        }
    }
    if (!g_SnowBranchSet && g_SnowCurSec == section) {
        g_SnowCourseIdx = 2;
        g_SnowBranchSet = 1;
    }
}
