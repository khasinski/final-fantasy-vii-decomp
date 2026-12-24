// Levels a character up. Shared by BATRES and the name menu (JoinParty), which include it after menu/levelup.h and
// declare the functions they call before it.

// The first index of g_StatGrowthRolls
enum { ROLLS_STAT, ROLLS_HP, ROLLS_MP };

static s32 CalcTotalExp(LevelUpRow* p, s32 level);
static void GrowStat(LevelUpRow* p, s32 stat);
static void GrowMaxHp(LevelUpRow* p);
static void GrowMaxMp(LevelUpRow* p);

static void LoadLevelUpRow(LevelUpRow* p, SavePartyMember* c) {
    p->charId = c->char_id;
    p->level = c->level;
    p->baseStat[STAT_STRENGTH] = c->strength;
    p->baseStat[STAT_VITALITY] = c->vitality;
    p->baseStat[STAT_MAGIC] = c->magic;
    p->baseStat[STAT_SPIRIT] = c->spirit;
    p->baseStat[STAT_DEXTERITY] = c->dexterity;
    p->baseStat[STAT_LUCK] = c->luck;
    p->baseStat[ROW_HP] = c->hp_base;
    p->baseStat[ROW_MP] = c->mp_base;
    p->expStart = c->exp;
}

static void StoreLevelUpRow(LevelUpRow* p, SavePartyMember* c) {
    c->level = p->level;
    c->strength = p->stat[STAT_STRENGTH];
    c->vitality = p->stat[STAT_VITALITY];
    c->magic = p->stat[STAT_MAGIC];
    c->spirit = p->stat[STAT_SPIRIT];
    c->dexterity = p->stat[STAT_DEXTERITY];
    c->luck = p->stat[STAT_LUCK];
    c->hp_base = p->stat[ROW_HP];
    c->mp_base = p->stat[ROW_MP];
    c->exp = p->exp;
    c->exp_to_next_level = p->expLevelEnd - p->exp;
    c->level_progress_bar = 0;
    if (p->expLevelEnd != p->expLevelStart) {
        c->level_progress_bar = (p->exp - p->expLevelStart) * LEVEL_BAR_WIDTH / (p->expLevelEnd - p->expLevelStart);
    }
    if (p->level >= MAX_LEVEL) {
        c->exp_to_next_level = 0;
        c->level_progress_bar = LEVEL_BAR_WIDTH;
    }
}

static void InitLevelUpRow(LevelUpRow* p) {
    s32 i;

    p->curve = g_CharacterTable[p->charId].curve;
    for (i = 0; i < LEN(p->stat); i++) {
        if (p->baseStat[i] == 0) {
            p->baseStat[i] = 1;
        }
        p->stat[i] = p->baseStat[i];
    }
    for (i = 0; i < LEN(p->nextLevelExp); i++) {
        p->nextLevelExp[i] = 0;
    }
}

// Adds expGain and levels the character up as far as it goes.
static void GiveExp(LevelUpRow* p) {
    s32 n = 0;
    s32 i;
    u32 next;

    p->exp = p->expStart + p->expGain;
    if (p->exp > MAX_EXP) {
        p->exp = MAX_EXP;
    }
    p->startLevelExp = CalcTotalExp(p, p->level - 1);
    p->expLevelStart = p->startLevelExp;
    while ((s16)p->level < MAX_LEVEL) {
        next = CalcTotalExp(p, p->level);
        p->expLevelEnd = next;
        if (n < LEN(p->nextLevelExp)) {
            p->nextLevelExp[n] = next;
            n++;
        }
        if (p->exp < next) {
            break;
        }
        for (i = 0; i < ROW_HP; i++) {
            GrowStat(p, i);
        }
        GrowMaxHp(p);
        GrowMaxMp(p);
        p->level++;
        p->expLevelStart = next;
    }
}

// Experience needed to rise from level 1 past `level`. Also picks the level bracket.
static s32 CalcTotalExp(LevelUpRow* p, s32 level) {
    s32 sum = 0;
    s32 i;

    p->tier = 0;
    if (level != 0) {
        if (level <= 60) {
            p->tier = (level - 1) / 10;
        } else {
            p->tier = (level - 61) / 20 + 6;
        }
    }
    for (i = 1; i <= level; i++) {
        sum += g_StatGrowthCurves[p->curve[CURVE_EXP]][p->tier].mul * i * i / 10;
    }
    return sum;
}

// Column of g_StatGrowthRolls: how far a stat is behind its curve, plus a random number from 1 to 8.
static s32 RollGrowthRank(s32 difference) {
    s32 value;

    value = difference + (SysGetRandomByteFromTable() & 7) + 1;
    if (value < 0) {
        value = 0;
    } else if (value >= sizeof(g_StatGrowthRolls[0]) / sizeof(g_StatGrowthRolls[0][0])) { // LEN would compare signed
        value = LEN(g_StatGrowthRolls[0]) - 1;
    }
    return value;
}

static s32 CalcStatGrowth(LevelUpRow* p, s32 level, s32 stat) {
    return g_StatGrowthCurves[p->curve[stat]][p->tier].mul * level / 100 +
           g_StatGrowthCurves[p->curve[stat]][p->tier].add;
}

static s32 CalcHpGrowth(LevelUpRow* p, s32 level) {
    return g_StatGrowthCurves[p->curve[ROW_HP]][p->tier].mul * level +
           g_StatGrowthCurves[p->curve[ROW_HP]][p->tier].add * 40;
}

static s32 CalcMpGrowth(LevelUpRow* p, s32 level) {
    return g_StatGrowthCurves[p->curve[ROW_MP]][p->tier].mul * level / 10 +
           g_StatGrowthCurves[p->curve[ROW_MP]][p->tier].add * 2;
}

static void GrowStat(LevelUpRow* p, s32 stat) {
    s32 value;

    value = p->stat[stat] +
            g_StatGrowthRolls[ROLLS_STAT][RollGrowthRank(CalcStatGrowth(p, p->level + 1, stat) - p->stat[stat])];
    if (value > 100) {
        value = 100;
    }
    p->stat[stat] = value;
}

static void GrowMaxHp(LevelUpRow* p) {
    s32 cur;
    s32 next;
    s32 value;

    cur = CalcHpGrowth(p, p->level);
    next = CalcHpGrowth(p, p->level + 1);
    value = p->stat[ROW_HP] +
            (next - cur) * g_StatGrowthRolls[ROLLS_HP][RollGrowthRank(cur * 100 / p->stat[ROW_HP] - 100)] / 100;
    if (value > MAX_HP) {
        value = MAX_HP;
    }
    p->stat[ROW_HP] = value;
}

static void GrowMaxMp(LevelUpRow* p) {
    s32 cur;
    s32 next;
    s32 value;

    cur = CalcMpGrowth(p, p->level);
    next = CalcMpGrowth(p, p->level + 1);
    value = p->stat[ROW_MP] +
            (next - cur) * g_StatGrowthRolls[ROLLS_MP][RollGrowthRank(cur * 100 / p->stat[ROW_MP] - 100)] / 100;
    if (value > MAX_MP) {
        value = MAX_MP;
    }
    p->stat[ROW_MP] = value;
}
