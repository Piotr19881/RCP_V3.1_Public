#include "i18n.h"
#include "storage/preferences.h"
#include "config.h"

// Current language (defaults to Polish)
Language currentLanguage = LANG_POLISH;

void i18nSetLanguage(Language lang) {
    currentLanguage = lang;
    storageSetLanguage((int)lang);
    DEBUG_PRINTF("[I18N] Language set to: %d\n", lang);
}

Language i18nGetLanguage() {
    return currentLanguage;
}

void i18nInit() {
    int savedLang = storageGetLanguage();
    if (savedLang >= 0 && savedLang < 2) {
        currentLanguage = (Language)savedLang;
    }
    DEBUG_PRINTF("[I18N] Language initialized: %d\n", currentLanguage);
}
