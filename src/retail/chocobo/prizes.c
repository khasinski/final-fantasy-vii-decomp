#include "chocobo_retail.h"

// The special rival.
#if defined(RETAIL_JP) || defined(RETAIL_JP_INT)
u8 g_ChocoboTeiohName[8] = _S("トウホウフハイ");
#else
u8 g_ChocoboTeiohName[8] = _SF(8, "TEIOH");
#endif

ChocoboPrizePoolS g_ChocoboPrizeTableS = {
    22,
    {
        {18, 1, 5, 0}, // Turbo Ether
        {10, 0, 5, 0}, // Hero Drink
        {9, 0, 5, 1}, // Elixir
        {1, 0, 5, 1}, // Counter
        {5, 1, 5, 1}, // Enemy Away
        {6, 1, 5, 1}, // Sneak Attack
        {14, 1, 5, 0}, // Swift Bolt
        {15, 1, 5, 0}, // Fire Veil
        {11, 0, 2, 0}, // Bolt Plume
        {15, 1, 5, 0}, // Fire Veil
        {20, 0, 20, 0}, // Phoenix Down
        {16, 0, 5, 0}, // Ice Crystal
        {17, 1, 5, 1}, // Megalixir
        {18, 0, 5, 0}, // Turbo Ether
        {0, 1, 5, 1}, // Sprint Shoes
        {14, 0, 5, 0}, // Swift Bolt
        {4, 1, 5, 1}, // Cat's Bell
        {9, 0, 5, 1}, // Elixir
        {7, 1, 5, 1}, // Chocobracelet
        {16, 1, 5, 0}, // Ice Crystal
        {3, 1, 5, 1}, // Precious Watch
        {2, 1, 5, 1}, // Magic Counter
    },
};

ChocoboPrizePoolA g_ChocoboPrizeTableA = {
    20,
    {
        {8, 0, 20, 0}, // Ether
        {10, 0, 10, 0}, // Hero Drink
        {14, 1, 10, 0}, // Swift Bolt
        {15, 1, 10, 0}, // Fire Veil
        {12, 0, 10, 0}, // Fire Fang
        {16, 1, 10, 0}, // Ice Crystal
        {1, 0, 10, 1}, // Counter
        {5, 1, 5, 1}, // Enemy Away
        {11, 0, 10, 0}, // Bolt Plume
        {12, 0, 10, 0}, // Fire Fang
        {13, 0, 10, 0}, // Antarctic Wind
        {9, 0, 10, 1}, // Elixir
        {23, 0, 5, 0}, // Hi-Potion
        {8, 0, 20, 0}, // Ether
        {0, 1, 7, 1}, // Sprint Shoes
        {9, 0, 5, 1}, // Elixir
        {20, 0, 20, 0}, // Phoenix Down
        {12, 0, 10, 0}, // Fire Fang
        {4, 1, 7, 1}, // Cat's Bell
        {6, 1, 7, 1}, // Sneak Attack
    },
};

ChocoboPrizePoolB g_ChocoboPrizeTableB = {
    15,
    {
        {8, 0, 30, 0}, // Ether
        {10, 0, 10, 0}, // Hero Drink
        {20, 0, 20, 0}, // Phoenix Down
        {18, 0, 5, 1}, // Turbo Ether
        {8, 0, 30, 0}, // Ether
        {23, 0, 5, 0}, // Hi-Potion
        {21, 0, 10, 0}, // Hyper
        {22, 0, 10, 0}, // Tranquilizer
        {23, 0, 5, 0}, // Hi-Potion
        {11, 0, 10, 1}, // Bolt Plume
        {12, 0, 10, 0}, // Fire Fang
        {13, 0, 10, 0}, // Antarctic Wind
        {9, 0, 10, 1}, // Elixir
        {5, 1, 5, 1}, // Enemy Away
        {23, 0, 5, 0}, // Hi-Potion
    },
};

ChocoboPrizePoolC g_ChocoboPrizeTableC = {
    CHOCOBO_C_PRIZES,
    {
        {23, 0, 5, 1}, // Hi-Potion
        {8, 0, 20, 1}, // Ether
        {21, 0, 10, 0}, // Hyper
        {22, 0, 10, 0}, // Tranquilizer
#if CHOCOBO_C_PRIZES == 10
        {20, 0, 20, 0}, // Phoenix Down
#else
        {20, 0, 20, 1}, // Phoenix Down
#endif
        {11, 0, 5, 1}, // Bolt Plume
        {12, 0, 5, 0}, // Fire Fang
        {13, 0, 5, 0}, // Antarctic Wind
#if CHOCOBO_C_PRIZES == 10
        {19, 0, 5, 1}, // Potion
#endif
        {20, 0, 20, 1}, // Phoenix Down
    },
};
