// The question of the prompt about the other members, "yes" and "no"
#if defined(RETAIL_PAL_DE)
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("Besorgt um die anderen Mitglieder?"),
    _S("Ja, ein bißchen"),
    _S("Eigentlich nicht"),
};
#elif defined(RETAIL_PAL_FR)
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("Inquiet pour les autres membres ?"),
    _S("Ouais, un peu"),
    _S("Pas vraiment"),
};
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("¿Preocupado por los demás miembros?"),
    _S("Sí, un poco "),
    _S("Realmente no "),
};
#elif defined(RETAIL_USA) || defined(RETAIL_PAL)
u8 g_OtherPartyPromptTexts[3][OTHER_PARTY_PROMPT_SIZE] = {
    _S("Worried about the other members?"),
    _S("Yeah, a little"),
    _S("Not really"),
};
#endif
