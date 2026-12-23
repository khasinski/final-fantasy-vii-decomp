//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "sections.h"

extern SnowPos g_SnowPos415[], g_SnowPos416[], g_SnowPos417[], g_SnowPos424[], g_SnowPos425[], g_SnowPos426[];
extern SnowPos g_SnowPos427[], g_SnowPos428[], g_SnowPos429[], g_SnowPos430[], g_SnowPos431[], g_SnowPos432[];
extern SnowPos g_SnowPos439[], g_SnowPos440[], g_SnowPos441[], g_SnowPos442[], g_SnowPos465[], g_SnowPos467[];
extern SnowPos g_SnowPos469[], g_SnowPos473[], g_SnowPos474[], g_SnowPos475[], g_SnowPos479[], g_SnowPos480[];
extern SnowPos g_SnowPos485[], g_SnowPos489[], g_SnowPos490[], g_SnowPos501[], g_SnowPos557[], g_SnowPos558[];
extern SnowPos g_SnowPos559[], g_SnowPos560[], g_SnowPos561[];

void SnowSection415(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0xD1C, &g_SnowPos415[0]);
    }
    SnowCheckFall(section);
}

void SnowSection416(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0xD1C, &g_SnowPos416[0]);
        SnowSpawnTree(section, 0xFE, 0xD1C, &g_SnowPos416[1]);
    }
    SnowCheckFall(section);
}

void SnowSection417(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0xD1C, &g_SnowPos417[0]);
        SnowSpawnSmallTree(section, 0xF9, 0xD1C, &g_SnowPos417[1]);
        SnowSpawnSmallTree(section, 0xFC, 0x151C, &g_SnowPos417[2]);
    }
    SnowCheckFall(section);
}

void SnowSection424(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0x51C, &g_SnowPos424[0]);
        SnowSpawnTree(section, 0xFE, 0x51C, &g_SnowPos424[1]);
    }
    SnowCheckFall(section);
}

void SnowSection425(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0x51C, &g_SnowPos425[0]);
    }
    SnowCheckFall(section);
}

void SnowSection426(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0x51C, &g_SnowPos426[0]);
        SnowSpawnTree(section, 0xFE, 0x51C, &g_SnowPos426[1]);
    }
    SnowCheckFall(section);
}

void SnowSection427(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0x51C, &g_SnowPos427[0]);
        SnowSpawnSmallTree(section, 0xFF, 0x51C, &g_SnowPos427[1]);
        SnowSpawnSmallTree(section, 0xF9, 0xD1C, &g_SnowPos427[2]);
    }
    SnowCheckFall(section);
}

void SnowSection428(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0x51C, &g_SnowPos428[0]);
        SnowSpawnTree(section, 0xFE, 0x51C, &g_SnowPos428[1]);
    }
    SnowCheckFall(section);
}

void SnowSection429(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0x51C, &g_SnowPos429[0]);
        SnowSpawnSmallTree(section, 0xFC, 0x51C, &g_SnowPos429[1]);
        SnowSpawnSmallTree(section, 0xFF, 0xD1C, &g_SnowPos429[2]);
    }
    SnowCheckFall(section);
}

void SnowSection430(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0x51C, &g_SnowPos430[0]);
        SnowSpawnTree(section, 0xFE, 0x51C, &g_SnowPos430[1]);
    }
    SnowCheckFall(section);
}

void SnowSection431(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0x51C, &g_SnowPos431[0]);
        SnowSpawnSmallTree(section, 0xFC, 0x51C, &g_SnowPos431[1]);
        SnowSpawnSmallTree(section, 0xFF, 0xD1C, &g_SnowPos431[2]);
    }
    SnowCheckFall(section);
}

void SnowSection432(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0x51C, &g_SnowPos432[0]);
        SnowSpawnTree(section, 0xFE, 0x51C, &g_SnowPos432[1]);
        SnowSpawnSmallTree(section, 0xF9, 0x51C, &g_SnowPos432[2]);
        SnowSpawnSmallTree(section, 0xFC, 0xD1C, &g_SnowPos432[3]);
    }
    SnowCheckFall(section);
}

void SnowSection439(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0xD1C, &g_SnowPos439[0]);
    }
    SnowCheckFall(section);
}

void SnowSection440(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0xD1C, &g_SnowPos440[0]);
        SnowSpawnTree(section, 0xFE, 0xD1C, &g_SnowPos440[1]);
    }
    SnowCheckFall(section);
}

void SnowSection441(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xF8, 0xD1C, &g_SnowPos441[0]);
        SnowSpawnSmallTree(section, 0xFF, 0x151C, &g_SnowPos441[1]);
        SnowSpawnSmallTree(section, 0xFC, 0x151C, &g_SnowPos441[2]);
        SnowSpawnSmallTree(section, 0xFC, 0xD1C, &g_SnowPos441[3]);
        SnowSpawnSmallTree(section, 0xFF, 0xD1C, &g_SnowPos441[4]);
    }
    SnowCheckFall(section);
}

void SnowSection442(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnTree(section, 0xFB, 0xD1C, &g_SnowPos442[0]);
        SnowSpawnTree(section, 0xFE, 0xD1C, &g_SnowPos442[1]);
    }
    SnowCheckFall(section);
}

void SnowSection465(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos465[0]);
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos465[1]);
    }
}

void SnowSection467(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos467[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos467[1]);
    }
}

void SnowSection469(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos469[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos469[1]);
    }
}

void SnowSection473(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos473[0]);
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos473[1]);
    }
}

void SnowSection474(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos474[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos474[1]);
    }
}

void SnowSection475(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos475[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos475[1]);
    }
}

void SnowSection479(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos479[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos479[1]);
    }
}

void SnowSection480(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos480[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos480[1]);
    }
}

void SnowSection485(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnSnowball(section, 0x600, 2, &g_SnowPos485[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos485[1]);
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos485[2]);
    }
}

void SnowSection489(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos489[0]);
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos489[1]);
    }
}

void SnowSection490(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnRock(section, 0x101, 0xE00, &g_SnowPos490[0]);
        SnowSpawnRock(section, 0x102, 0xE00, &g_SnowPos490[1]);
    }
}

void SnowSection501(s32 section, s32 enter) {
    if (enter && g_SnowTotalScore > 80) {
        SnowSpawnBalloon(section, 0x785, &g_SnowPos501[0], 3);
    }
}

void SnowSection557(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos557[0]);
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos557[1]);
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos557[2]);
    }
}

void SnowSection558(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos558[0]);
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos558[1]);
    }
}

void SnowSection559(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos559[0]);
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos559[1]);
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos559[2]);
    }
}

void SnowSection560(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos560[0]);
        SnowSpawnJumper(section, 0xEC, 0x12AB, &g_SnowPos560[1]);
    }
}

void SnowSection561(s32 section, s32 enter) {
    if (enter) {
        SnowSpawnMoogle(section, 0xEC, 0x2AB, &g_SnowPos561[0]);
        SnowSpawnMoogle(section, 0xEC, 0x2AB, &g_SnowPos561[1]);
    }
}
