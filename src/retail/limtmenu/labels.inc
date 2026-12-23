#if defined(RETAIL_USA) || defined(RETAIL_PAL)
u8 g_LimitText[14][LIMIT_TEXT_SIZE] = {
    _S("LEVEL 1"),
    _S("LEVEL 2"),
    _S("LEVEL 3"),
    _S("LEVEL 4"),
    _S("Set BREAK LEVEL."),
    _S("Set"),
    _S("Check"),
    _S("To change BREAK LEVEL,"),
    _S("it will begin from Limit Point 0."),
    _S("Change BREAK LEVEL?"),
    _S("Yes"),
    _S("No"),
    _S("Limit set!"),
    _S("Select LEVEL."),
};
#elif defined(RETAIL_PAL_FR)
u8 g_LimitText[14][LIMIT_TEXT_SIZE] = {
    _S("NIVEAU 1"),
    _S("NIVEAU 2"),
    _S("NIVEAU 3"),
    _S("NIVEAU 4"),
    _S("Définir MAX.LIMITES"),
    _S("Configurer"),
    _S("Vérifier"),
    _S("Pour modifier le MAX.LIMITES, il"),
    _S("doit commencer au Point Limite 0."),
    _S("Modifier le MAX.LIMITES ?"),
    _S("Oui"),
    _S("Non"),
    _S("Limite définie !"),
    _S("Sélectionne un NIVEAU."),
};
#elif defined(RETAIL_PAL_DE)
u8 g_LimitText[14][LIMIT_TEXT_SIZE] = {
    _S("EBENE 1"),
    _S("EBENE 2"),
    _S("EBENE 3"),
    _S("EBENE 4"),
    _S("WECHSEL-EBENE einrichten."),
    _S("Einrichten"),
    _S("Prüfen"),
    _S("Bei Änderung der EBENE"),
    _S("Beginn bei Limit-Punkt 0."),
    _S("EBENE ändern?"),
    _S("Ja"),
    _S("Nein"),
    _S("Limit gewählt!"),
    _S("EBENE wählen"),
};
#else
u8 g_LimitText[14][LIMIT_TEXT_SIZE] = {
    _S("NIVEL 1"),
    _S("NIVEL 2"),
    _S("NIVEL 3"),
    _S("NIVEL 4"),
    _S("Fijar NIVEL DE PAUSA."),
    _S("Fijar"),
    _S("Comprobar"),
    _S("Para cambiar NIVEL DE PAUSA,"),
    _S("comenzará desde el Punto límite 0."),
    _S("¿Cambiar NIVEL DE PAUSA?"),
    _S("Sí"),
    _S("No"),
    _S("¡Límite fijado!"),
    _S("Seleccionar NIVEL."),
};
#endif
