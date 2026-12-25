#if defined(RETAIL_USA) || defined(RETAIL_PAL)
u8 g_MagicLabels[14][MAGIC_LABEL_SIZE] = {
    _S("Magic"),
    _S("Summon"),
    _S("Enemy-Skill"),
    // Support effects
    _S("Added-Ability"),
    _S("All"),
    _S("4x-M"),
    _S("Absorb MP"),
    _S("Absorb HP"),
    _S(""),
    _S("Steal as well"),
    _S("Extra cut"),
    _S("Turbo MP"),
    _S("Nothing."),
    _S("Not enough MP."),
};
#elif defined(RETAIL_PAL_FR)
u8 g_MagicLabels[14][MAGIC_LABEL_SIZE] = {
    _S("Magie"),
    _S("Invoquer"),
    _S("TalentE"),
    // Support effects
    _S("Puissance suppl."),
    _S("Tout"),
    _S("4x-M"),
    _S("Absorp.MP"),
    _S("Absorp.HP"),
    _S(""),
    _S("Voler aussi"),
    _S("Coupure+"),
    _S("Turbo MP"),
    _S("Rien."),
    _S("MP insuffisant."),
};
#elif defined(RETAIL_PAL_DE)
u8 g_MagicLabels[14][MAGIC_LABEL_SIZE] = {
    _S("Zauber"),
    _S("Aufrufen"),
    _S("Feindeskön."),
    // Support effects
    _S("Zusätzliche Fähigkeit"),
    _S("Alle"),
    _S("4x-Zber"),
    _S("MP absorb."),
    _S("HP absorb."),
    _S(""),
    _S("Auch stehl."),
    _S("Schlag"),
    _S("Turbo-MP"),
    _S("Nichts"),
    _S("Nicht genug MP."),
};
#else
u8 g_MagicLabels[14][MAGIC_LABEL_SIZE] = {
    _S("Mágico"),
    _S("Invocación"),
    _S("Habil enem"),
    // Support effects
    _S("Habilidad añadida"),
    _S("Todo"),
    _S("4x-M"),
    _S("Absorc PM"),
    _S("Absorc PG"),
    _S(""),
    _S("Robar siem"),
    _S("Corte extra"),
    _S("PM turbo "),
    _S("Ninguna"),
    _S("Sin PM suficientes."),
};
#endif

// The tables of the demo in one: the types, the effects with their heading and "none", the message
#define g_MagicTypeLabels g_MagicLabels
#define g_MagicSupportLabels (g_MagicLabels + 3)
#define g_MagicNotEnoughMp g_MagicLabels[13]
