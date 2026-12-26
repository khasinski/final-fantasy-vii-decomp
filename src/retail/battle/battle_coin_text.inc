// The words of the window where the price of Coin is chosen
#if defined(RETAIL_PAL_DE)
u8 g_BattleCoinTitleText[28] = _S("Wieviel willst du ausgeben?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("Nach");
u8 g_BattleCoinHeldText[20] = _S("Gil auf der Hand");
#elif defined(RETAIL_PAL_FR)
u8 g_BattleCoinTitleText[24] = _S("Combien vas-tu faire ?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("Après");
u8 g_BattleCoinHeldText[16] = _S("Gils en main");
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
u8 g_BattleCoinTitleText[24] = _S("¿Cuánto vas a aumentar?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("Después");
u8 g_BattleCoinHeldText[16] = _S("Gil al contado");
#elif defined(RETAIL_USA) || defined(RETAIL_PAL)
u8 g_BattleCoinTitleText[28] = _S("How much will you raise?");
u8 g_BattleCoinAmountText[4] = _S("Gil");
u8 g_BattleCoinRemainingText[8] = _S("After");
u8 g_BattleCoinHeldText[12] = _S("Gil on hand");
#endif
