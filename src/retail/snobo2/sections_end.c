//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

extern SnowSpot g_SnowPillars221[], g_SnowPillars222[], g_SnowPillars224[], g_SnowPillars225[];
extern SnowSpot g_SnowPillars226[], g_SnowPillars227[], g_SnowPillars228[], g_SnowPillars229[], g_SnowPosts237[];
extern SnowSpot g_SnowPosts238[], g_SnowPosts239[], g_SnowPosts240[], g_SnowPosts241[], g_SnowPosts242[];
extern SnowSpot g_SnowPosts243[], g_SnowPosts244[], g_SnowPosts245[], g_SnowPosts252[], g_SnowPosts253[];
extern SnowSpot g_SnowPosts255[], g_SnowPosts256[], g_SnowPosts257[], g_SnowPosts258[], g_SnowPosts259[];
extern SnowSpot g_SnowPosts260[], g_SnowPosts261[], g_SnowPosts262[], g_SnowPosts269[], g_SnowPosts272[];
extern SnowSpot g_SnowPosts275[];
extern SnowKindSpot g_SnowBalloons221[], g_SnowBalloons226[], g_SnowBalloons233[], g_SnowBalloons242[];
extern SnowKindSpot g_SnowBalloons248[], g_SnowBalloons254[], g_SnowBalloons260[], g_SnowBalloons265[];
extern SnowKindSpot g_SnowBalloons271[], g_SnowBalloons274[], g_SnowBalloons281[], g_SnowBalloons286[];
extern SnowKindSpot g_SnowBalloons295[], g_SnowBalloons301[], g_SnowCirclers301[], g_SnowBalloons309[];
extern SnowKindSpot g_SnowHoppers309[], g_SnowLooses309[], g_SnowMoogles314[], g_SnowLooses317[];
extern SnowKindSpot g_SnowBalloons318[], g_SnowLooses319[], g_SnowBalloons323[], g_SnowLooses323[];
extern SnowKindSpot g_SnowLooses326[], g_SnowBalloons328[], g_SnowLooses328[], g_SnowRightSigns332[];
extern SnowKindSpot g_SnowRightSigns333[], g_SnowRightSigns334[], g_SnowRightSigns335[], g_SnowRightSigns336[];
extern SnowKindSpot g_SnowRightSigns337[], g_SnowRightSigns338[], g_SnowRightSigns339[], g_SnowBalloons340[];
extern SnowKindSpot g_SnowRightSigns340[], g_SnowRightSigns341[], g_SnowRightSigns342[], g_SnowRightSigns343[];
extern SnowKindSpot g_SnowRightSigns344[], g_SnowRightSigns345[], g_SnowRightSigns346[], g_SnowRightSigns347[];
extern SnowKindSpot g_SnowRightSigns348[], g_SnowRightSigns349[], g_SnowBalloons350[], g_SnowMoogles350[];
extern SnowKindSpot g_SnowBalloons355[], g_SnowHoppers356[], g_SnowBalloons360[], g_SnowHoppers361[];
extern SnowKindSpot g_SnowMoogles364[], g_SnowHoppers366[], g_SnowBalloons371[], g_SnowHoppers373[];
extern SnowKindSpot g_SnowMoogles378[], g_SnowHoppers380[], g_SnowBalloons384[], g_SnowHoppers385[];
extern SnowKindSpot g_SnowBalloons390[], g_SnowBalloons393[], g_SnowBalloons396[], g_SnowBalloons402[];
extern SnowKindSpot g_SnowHoppers407[], g_SnowLooses410[], g_SnowMoogles416[], g_SnowBalloons418[];
extern SnowKindSpot g_SnowBalloons425[], g_SnowBalloons431[], g_SnowBalloons432[], g_SnowBalloons433[];
extern SnowKindSpot g_SnowBalloons434[], g_SnowBalloons437[], g_SnowBalloons454[], g_SnowBalloons459[];
extern SnowKindSpot g_SnowBalloons463[], g_SnowBalloons467[], g_SnowLooses473[], g_SnowBalloons488[];
extern SnowKindSpot g_SnowBalloons513[], g_SnowBalloons519[], g_SnowBalloons532[], g_SnowRocks537[];
extern SnowKindSpot g_SnowBalloons540[], g_SnowRocks540[], g_SnowRocks543[], g_SnowRocks544[], g_SnowRocks545[];
extern SnowKindSpot g_SnowBalloons546[], g_SnowRocks549[], g_SnowRocks552[], g_SnowBalloons553[];
extern SnowKindSpot g_SnowRocks553[], g_SnowRocks560[], g_SnowBalloons561[], g_SnowRocks561[], g_SnowRocks563[];
extern SnowKindSpot g_SnowLooses574[], g_SnowBalloons575[], g_SnowLooses576[], g_SnowLooses577[];
extern SnowKindSpot g_SnowBalloons578[], g_SnowLooses579[], g_SnowLooses580[], g_SnowBalloons581[];
extern SnowKindSpot g_SnowLooses582[], g_SnowBalloons589[], g_SnowBalloons603[], g_SnowBalloons611[];
extern SnowKindSpot g_SnowBalloons620[], g_SnowBalloons627[], g_SnowBalloons634[];
extern SnowHovererSpot g_SnowHoverers302[], g_SnowHoverers303[], g_SnowHoverers304[], g_SnowHoverers305[];
extern SnowHovererSpot g_SnowHoverers306[], g_SnowHoverers307[];
extern SnowModelSpot g_SnowModels420[], g_SnowModels421[], g_SnowModels425[], g_SnowModels635[];
extern SnowIcicleSpot g_SnowIcicles493[], g_SnowIcicles494[], g_SnowIcicles495[], g_SnowIcicles496[];
extern SnowIcicleSpot g_SnowIcicles497[], g_SnowIcicles498[], g_SnowIcicles499[], g_SnowIcicles500[];
extern SnowIcicleSpot g_SnowIcicles501[], g_SnowIcicles502[], g_SnowIcicles503[], g_SnowIcicles504[];
extern SnowIcicleSpot g_SnowIcicles505[], g_SnowIcicles506[], g_SnowIcicles507[], g_SnowIcicles508[];
extern SnowIcicleSpot g_SnowIcicles509[], g_SnowIcicles510[], g_SnowIcicles513[], g_SnowIcicles514[];
extern SnowIcicleSpot g_SnowIcicles515[], g_SnowIcicles516[], g_SnowIcicles519[];
extern SnowRollerSpot g_SnowRollers603[], g_SnowRollers607[], g_SnowRollers611[], g_SnowRollers616[];
extern SnowRollerSpot g_SnowRollers620[], g_SnowRollers627[], g_SnowRollers631[];
extern u32 g_SnowBestTime3;
extern u8 g_SnowShortcutOpen421;

void SnowSection221(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars221);
        SnowSpawnBalloon(section, g_SnowBalloons221);
    }
}

void SnowSection222(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars222);
    }
}

void SnowSection224(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars224);
    }
}

void SnowSection225(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars225);
    }
}

void SnowSection226(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars226);
        SnowSpawnBalloon(section, g_SnowBalloons226);
    }
}

void SnowSection227(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars227);
    }
}

void SnowSection228(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars228);
    }
}

void SnowSection229(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPillar(section, g_SnowPillars229);
        SnowSpawnPillar(section, &g_SnowPillars229[1]);
    }
}

void SnowSection233(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons233);
    }
}

void SnowSection237(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts237);
    }
    SnowCheckFall(section);
}

void SnowSection238(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts238);
    }
    SnowCheckFall(section);
}

void SnowSection239(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts239);
    }
    SnowCheckFall(section);
}

void SnowSection240(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts240);
    }
    SnowCheckFall(section);
}

void SnowSection241(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts241);
    }
    SnowCheckFall(section);
}

void SnowSection242(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts242);
        SnowSpawnBalloon(section, g_SnowBalloons242);
    }
    SnowCheckFall(section);
}

void SnowSection243(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts243);
    }
    SnowCheckFall(section);
}

void SnowSection244(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts244);
    }
    SnowCheckFall(section);
}

void SnowSection245(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts245);
    }
    SnowCheckFall(section);
}

void SnowSection248(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons248);
    }
}

void SnowSection252(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts252);
    }
    SnowCheckFall(section);
}

void SnowSection253(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts253);
        SnowSpawnPost(section, &g_SnowPosts253[1]);
    }
    SnowCheckFall(section);
}

void SnowSection254(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons254);
    }
    SnowCheckFall(section);
}

void SnowSection255(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts255);
        SnowSpawnPost(section, &g_SnowPosts255[1]);
    }
    SnowCheckFall(section);
}

void SnowSection256(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts256);
    }
    SnowCheckFall(section);
}

void SnowSection257(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts257);
        SnowSpawnPost(section, &g_SnowPosts257[1]);
    }
    SnowCheckFall(section);
}

void SnowSection258(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts258);
        SnowSpawnPost(section, &g_SnowPosts258[1]);
    }
    SnowCheckFall(section);
}

void SnowSection259(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts259);
    }
    SnowCheckFall(section);
}

void SnowSection260(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts260);
        SnowSpawnPost(section, &g_SnowPosts260[1]);
        SnowSpawnBalloon(section, g_SnowBalloons260);
    }
    SnowCheckFall(section);
}

void SnowSection261(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts261);
    }
    SnowCheckFall(section);
}

void SnowSection262(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts262);
    }
    SnowCheckFall(section);
}

void SnowSection265(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons265);
    }
}

void SnowSection269(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts269);
        SnowSpawnPost(section, &g_SnowPosts269[1]);
        SnowSpawnPost(section, &g_SnowPosts269[2]);
    }
    SnowCheckFall(section);
}

void SnowSection270(s32 section, s32 enter) {
    SnowCheckFall(section);
}

void SnowSection271(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons271);
    }
    SnowCheckFall(section);
}

void SnowSection272(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts272);
        SnowSpawnPost(section, &g_SnowPosts272[1]);
        SnowSpawnPost(section, &g_SnowPosts272[2]);
    }
    SnowCheckFall(section);
}

void SnowSection273(s32 section, s32 enter) {
    SnowCheckFall(section);
}

void SnowSection274(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons274);
    }
    SnowCheckFall(section);
}

void SnowSection275(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnPost(section, g_SnowPosts275);
        SnowSpawnPost(section, &g_SnowPosts275[1]);
        SnowSpawnPost(section, &g_SnowPosts275[2]);
    }
    SnowCheckFall(section);
}

void SnowSection281(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons281);
    }
}

void SnowSection286(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons286);
    }
}

void SnowSection295(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons295);
    }
}

void SnowSection301(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons301);
        SnowSpawnCircler(section, g_SnowCirclers301);
        SnowSpawnCircler(section, &g_SnowCirclers301[1]);
    }
}

void SnowSection302(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHoverer(section, g_SnowHoverers302);
        SnowSpawnHoverer(section, &g_SnowHoverers302[1]);
    }
}

void SnowSection303(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHoverer(section, g_SnowHoverers303);
        SnowSpawnHoverer(section, &g_SnowHoverers303[1]);
    }
}

void SnowSection304(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHoverer(section, g_SnowHoverers304);
        SnowSpawnHoverer(section, &g_SnowHoverers304[1]);
    }
}

void SnowSection305(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHoverer(section, g_SnowHoverers305);
        SnowSpawnHoverer(section, &g_SnowHoverers305[1]);
    }
}

void SnowSection306(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHoverer(section, g_SnowHoverers306);
    }
}

void SnowSection307(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHoverer(section, g_SnowHoverers307);
        SnowSpawnHoverer(section, &g_SnowHoverers307[1]);
    }
}

void SnowSection309(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers309);
        SnowSpawnBalloon(section, g_SnowBalloons309);
        SnowSpawnLoose(section, g_SnowLooses309);
        SnowSpawnLoose(section, &g_SnowLooses309[1]);
    }
}

void SnowSection314(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, g_SnowMoogles314);
    }
}

void SnowSection317(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses317);
    }
}

void SnowSection318(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons318);
    }
}

void SnowSection319(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses319);
    }
}

void SnowSection323(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons323);
        SnowSpawnLoose(section, g_SnowLooses323);
    }
}

void SnowSection326(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses326);
    }
}

void SnowSection328(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons328);
        SnowSpawnLoose(section, g_SnowLooses328);
        SnowSpawnLoose(section, &g_SnowLooses328[1]);
    }
}

void SnowSection332(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns332);
    }
}

void SnowSection333(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns333);
    }
}

void SnowSection334(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns334);
    }
}

void SnowSection335(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns335);
    }
}

void SnowSection336(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns336);
    }
}

void SnowSection337(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns337);
    }
}

void SnowSection338(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns338);
    }
}

void SnowSection339(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns339);
        SnowSpawnRightSign(section, &g_SnowRightSigns339[1]);
    }
}

void SnowSection340(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns340);
        SnowSpawnRightSign(section, &g_SnowRightSigns340[1]);
        SnowSpawnBalloon(section, g_SnowBalloons340);
    }
}

void SnowSection341(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns341);
    }
}

void SnowSection342(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns342);
    }
}

void SnowSection343(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns343);
    }
}

void SnowSection344(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns344);
    }
}

void SnowSection345(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns345);
    }
}

void SnowSection346(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns346);
        SnowSpawnRightSign(section, &g_SnowRightSigns346[1]);
    }
}

void SnowSection347(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns347);
    }
}

void SnowSection348(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns348);
    }
}

void SnowSection349(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRightSign(section, g_SnowRightSigns349);
    }
}

void SnowSection350(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons350);
        SnowSpawnMoogle(section, g_SnowMoogles350);
    }
}

void SnowSection355(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons355);
    }
}

void SnowSection356(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers356);
    }
}

void SnowSection360(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons360);
    }
}

void SnowSection361(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers361);
    }
}

void SnowSection364(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, g_SnowMoogles364);
    }
}

void SnowSection366(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers366);
    }
}

void SnowSection371(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons371);
    }
}

void SnowSection373(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers373);
    }
}

void SnowSection378(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, g_SnowMoogles378);
    }
}

void SnowSection380(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers380);
    }
}

void SnowSection384(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons384);
    }
}

void SnowSection385(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers385);
    }
}

void SnowSection390(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons390);
    }
}

void SnowSection393(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons393);
    }
}

void SnowSection396(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons396);
    }
}

void SnowSection402(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons402);
    }
}

void SnowSection407(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnHopper(section, g_SnowHoppers407);
    }
}

void SnowSection410(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses410);
    }
}

void SnowSection416(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, g_SnowMoogles416);
        SnowSpawnMoogle(section, &g_SnowMoogles416[1]);
    }
}

void SnowSection418(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons418);
    }
}

void SnowSection420(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnModel(section, g_SnowModels420);
    }
}

void SnowSection421(s32 section, s32 enter) {
    if (enter && g_SnowShortcutOpen421) {
        SnowSpawnModel(section, g_SnowModels421);
    }
}

void SnowSection425(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnModel(section, g_SnowModels425);
        if (g_Snow2FinishFlag && g_SnowBestTime3 != 0 && g_SnowBestTime3 < SNOW_TRIAL_TIME3) {
            SnowSpawnBalloon(section, g_SnowBalloons425);
        }
    }
    if (!g_Snow2BranchSet && g_Snow2CurSection == section) {
        g_Snow2CourseIdx = 3;
        g_Snow2BranchSet = 1;
    }
}

void SnowSection431(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons431);
        SnowSpawnBalloon(section, &g_SnowBalloons431[1]);
    }
}

void SnowSection432(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons432);
        SnowSpawnBalloon(section, &g_SnowBalloons432[1]);
    }
}

void SnowSection433(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons433);
        SnowSpawnBalloon(section, &g_SnowBalloons433[1]);
    }
}

void SnowSection434(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons434);
        SnowSpawnBalloon(section, &g_SnowBalloons434[1]);
    }
}

void SnowSection437(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons437);
    }
}

void SnowSection454(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons454);
    }
}

void SnowSection459(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons459);
    }
}

void SnowSection463(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons463);
    }
}

void SnowSection467(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons467);
    }
}

void SnowSection473(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses473);
    }
}

void SnowSection488(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons488);
    }
}

void SnowSection493(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles493);
    }
}

void SnowSection494(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles494);
    }
}

void SnowSection495(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles495);
    }
}

void SnowSection496(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles496);
    }
}

void SnowSection497(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles497);
    }
}

void SnowSection498(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles498);
    }
}

void SnowSection499(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles499);
    }
}

void SnowSection500(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles500);
    }
}

void SnowSection501(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles501);
    }
}

void SnowSection502(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles502);
    }
}

void SnowSection503(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles503);
    }
}

void SnowSection504(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles504);
    }
}

void SnowSection505(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles505);
    }
}

void SnowSection506(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles506);
    }
}

void SnowSection507(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles507);
    }
}

void SnowSection508(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles508);
    }
}

void SnowSection509(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles509);
    }
}

void SnowSection510(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles510);
    }
}

void SnowSection513(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles513);
        SnowSpawnBalloon(section, g_SnowBalloons513);
    }
}

void SnowSection514(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles514);
    }
}

void SnowSection515(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles515);
    }
}

void SnowSection516(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles516);
    }
}

void SnowSection519(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnIcicle(section, g_SnowIcicles519);
        SnowSpawnBalloon(section, g_SnowBalloons519);
    }
}

void SnowSection532(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons532);
    }
}

void SnowSection537(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks537);
    }
}

void SnowSection539(s32 section, s32 enter) {
}

void SnowSection540(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks540);
        SnowSpawnBalloon(section, g_SnowBalloons540);
    }
}

void SnowSection543(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks543);
    }
}

void SnowSection544(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks544);
    }
}

void SnowSection545(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks545);
    }
}

void SnowSection546(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons546);
    }
}

void SnowSection547(s32 section, s32 enter) {
}

void SnowSection548(s32 section, s32 enter) {
}

void SnowSection549(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks549);
    }
}

void SnowSection550(s32 section, s32 enter) {
}

void SnowSection551(s32 section, s32 enter) {
}

void SnowSection552(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks552);
    }
}

void SnowSection553(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks553);
        SnowSpawnBalloon(section, g_SnowBalloons553);
    }
}

void SnowSection554(s32 section, s32 enter) {
}

void SnowSection557(s32 section, s32 enter) {
}

void SnowSection560(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks560);
    }
}

void SnowSection561(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks561);
        SnowSpawnBalloon(section, g_SnowBalloons561);
    }
}

void SnowSection563(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, g_SnowRocks563);
        SnowSpawnRock(section, &g_SnowRocks563[1]);
    }
}

void SnowSection574(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses574);
    }
}

void SnowSection575(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons575);
    }
}

void SnowSection576(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses576);
    }
}

void SnowSection577(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses577);
    }
}

void SnowSection578(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons578);
    }
}

void SnowSection579(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses579);
    }
}

void SnowSection580(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses580);
    }
}

void SnowSection581(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons581);
    }
}

void SnowSection582(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnLoose(section, g_SnowLooses582);
    }
}

void SnowSection589(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons589);
    }
}

void SnowSection603(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRoller(section, g_SnowRollers603);
        SnowSpawnBalloon(section, g_SnowBalloons603);
    }
}

void SnowSection607(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRoller(section, g_SnowRollers607);
    }
}

void SnowSection611(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRoller(section, g_SnowRollers611);
        SnowSpawnRoller(section, &g_SnowRollers611[1]);
        SnowSpawnBalloon(section, g_SnowBalloons611);
    }
}

void SnowSection616(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRoller(section, g_SnowRollers616);
    }
}

void SnowSection620(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRoller(section, g_SnowRollers620);
        SnowSpawnRoller(section, &g_SnowRollers620[1]);
        SnowSpawnBalloon(section, g_SnowBalloons620);
    }
}

void SnowSection627(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRoller(section, g_SnowRollers627);
        SnowSpawnBalloon(section, g_SnowBalloons627);
    }
}

void SnowSection631(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRoller(section, g_SnowRollers631);
    }
}

void SnowSection634(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnBalloon(section, g_SnowBalloons634);
    }
}

void SnowSection635(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnModel(section, g_SnowModels635);
    }
}
