#include "chocobo_retail.h"

// The bird of the special rival.
#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
u8 g_ChocoboTeiohName[8] = _S("トウホウフハイ");
#else
u8 g_ChocoboTeiohName[8] = _SF(8, "TEIOH");
#endif

// The prizes of each class: the prize, bonusOnly, value, exclusive. Some stand here twice and are drawn more often.
ChocoboPrizePoolS g_ChocoboPrizeTableS = {
    22,
    {
        {PRIZE_TURBO_ETHER, 1, 5, 0},
        {PRIZE_HERO_DRINK, 0, 5, 0},
        {PRIZE_ELIXIR, 0, 5, 1},
        {PRIZE_COUNTER, 0, 5, 1},
        {PRIZE_ENEMY_AWAY, 1, 5, 1},
        {PRIZE_SNEAK_ATTACK, 1, 5, 1},
        {PRIZE_SWIFT_BOLT, 1, 5, 0},
        {PRIZE_FIRE_VEIL, 1, 5, 0},
        {PRIZE_BOLT_PLUME, 0, 2, 0},
        {PRIZE_FIRE_VEIL, 1, 5, 0},
        {PRIZE_PHOENIX_DOWN, 0, 20, 0},
        {PRIZE_ICE_CRYSTAL, 0, 5, 0},
        {PRIZE_MEGALIXIR, 1, 5, 1},
        {PRIZE_TURBO_ETHER, 0, 5, 0},
        {PRIZE_SPRINT_SHOES, 1, 5, 1},
        {PRIZE_SWIFT_BOLT, 0, 5, 0},
        {PRIZE_CATS_BELL, 1, 5, 1},
        {PRIZE_ELIXIR, 0, 5, 1},
        {PRIZE_CHOCOBRACELET, 1, 5, 1},
        {PRIZE_ICE_CRYSTAL, 1, 5, 0},
        {PRIZE_PRECIOUS_WATCH, 1, 5, 1},
        {PRIZE_MAGIC_COUNTER, 1, 5, 1},
    },
};

ChocoboPrizePoolA g_ChocoboPrizeTableA = {
    20,
    {
        {PRIZE_ETHER, 0, 20, 0},
        {PRIZE_HERO_DRINK, 0, 10, 0},
        {PRIZE_SWIFT_BOLT, 1, 10, 0},
        {PRIZE_FIRE_VEIL, 1, 10, 0},
        {PRIZE_FIRE_FANG, 0, 10, 0},
        {PRIZE_ICE_CRYSTAL, 1, 10, 0},
        {PRIZE_COUNTER, 0, 10, 1},
        {PRIZE_ENEMY_AWAY, 1, 5, 1},
        {PRIZE_BOLT_PLUME, 0, 10, 0},
        {PRIZE_FIRE_FANG, 0, 10, 0},
        {PRIZE_ANTARCTIC_WIND, 0, 10, 0},
        {PRIZE_ELIXIR, 0, 10, 1},
        {PRIZE_HI_POTION, 0, 5, 0},
        {PRIZE_ETHER, 0, 20, 0},
        {PRIZE_SPRINT_SHOES, 1, 7, 1},
        {PRIZE_ELIXIR, 0, 5, 1},
        {PRIZE_PHOENIX_DOWN, 0, 20, 0},
        {PRIZE_FIRE_FANG, 0, 10, 0},
        {PRIZE_CATS_BELL, 1, 7, 1},
        {PRIZE_SNEAK_ATTACK, 1, 7, 1},
    },
};

ChocoboPrizePoolB g_ChocoboPrizeTableB = {
    15,
    {
        {PRIZE_ETHER, 0, 30, 0},
        {PRIZE_HERO_DRINK, 0, 10, 0},
        {PRIZE_PHOENIX_DOWN, 0, 20, 0},
        {PRIZE_TURBO_ETHER, 0, 5, 1},
        {PRIZE_ETHER, 0, 30, 0},
        {PRIZE_HI_POTION, 0, 5, 0},
        {PRIZE_HYPER, 0, 10, 0},
        {PRIZE_TRANQUILIZER, 0, 10, 0},
        {PRIZE_HI_POTION, 0, 5, 0},
        {PRIZE_BOLT_PLUME, 0, 10, 1},
        {PRIZE_FIRE_FANG, 0, 10, 0},
        {PRIZE_ANTARCTIC_WIND, 0, 10, 0},
        {PRIZE_ELIXIR, 0, 10, 1},
        {PRIZE_ENEMY_AWAY, 1, 5, 1},
        {PRIZE_HI_POTION, 0, 5, 0},
    },
};

ChocoboPrizePoolC g_ChocoboPrizeTableC = {
    CHOCOBO_C_PRIZES,
    {
        {PRIZE_HI_POTION, 0, 5, 1},
        {PRIZE_ETHER, 0, 20, 1},
        {PRIZE_HYPER, 0, 10, 0},
        {PRIZE_TRANQUILIZER, 0, 10, 0},
#if CHOCOBO_C_PRIZES == 10
        {PRIZE_PHOENIX_DOWN, 0, 20, 0},
#else
        {PRIZE_PHOENIX_DOWN, 0, 20, 1},
#endif
        {PRIZE_BOLT_PLUME, 0, 5, 1},
        {PRIZE_FIRE_FANG, 0, 5, 0},
        {PRIZE_ANTARCTIC_WIND, 0, 5, 0},
#if CHOCOBO_C_PRIZES == 10
        {PRIZE_POTION, 0, 5, 1},
#endif
        {PRIZE_PHOENIX_DOWN, 0, 20, 1},
    },
};
