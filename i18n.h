#pragma once
#include <windows.h>

typedef const WCHAR *Text;
typedef struct {
    Text code, name, language, automatic;
    Text colors[8];
    Text off, connected, waiting, busy, closeIcue, unknown, retry;
    Text brightness, selected, custom, onAction, offAction, choose, reset, exit;
    Text cancel, install, uninstall, prompt, removePrompt, done, removed, warning, error;
} Locale;

extern const Locale *ui;
extern const int languageCount;
// Item 0 follows Windows. Items 1..languageCount are fixed language choices.
extern int languageChoice;
void loadLanguage(void);
BOOL saveLanguage(void);
void selectLanguage(int choice);
int languageIndex(Text code);
int displayLanguage(Text windowsLocale);
Text languageName(int choice);
Text currentLanguage(void);
