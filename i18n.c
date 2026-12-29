#include "i18n.h"
#include <strsafe.h>
#include <wchar.h>

static const Locale languages[] = {
#include "translations.inc"
};
const int languageCount = ARRAYSIZE(languages);
static const WCHAR prefs[] = L"Software\\K55Ljus";
static WCHAR automatic[96];
static int systemChoice;
int languageChoice;
const Locale *ui;

int languageIndex(Text code) {
    if (!code || !code[0] || !code[1] ||
        (code[2] && code[2]!=L'-' && code[2]!=L'_')) return 0;
    if (!_wcsnicmp(code,L"no",2) || !_wcsnicmp(code,L"nn",2)) code=L"nb";
    for (int i=0;i<languageCount;i++)
        if (!_wcsnicmp(code,languages[i].code,2)) return i+1;
    return 0;
}

int displayLanguage(Text windowsLocale) {
    int index=languageIndex(windowsLocale);
    return index ? index : languageIndex(L"en");
}

void selectLanguage(int choice) {
    if (!systemChoice) {
        WCHAR locale[LOCALE_NAME_MAX_LENGTH]={0};
        LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(),SORT_DEFAULT),
            locale,ARRAYSIZE(locale),0);
        systemChoice=displayLanguage(locale);
    }
    languageChoice=choice>0 && choice<=languageCount ? choice : 0;
    ui=&languages[(languageChoice ? languageChoice : systemChoice)-1];
    StringCchPrintfW(automatic,ARRAYSIZE(automatic),L"%s (%s)",
        ui->automatic,languages[systemChoice-1].name);
}

Text languageName(int choice) {
    return choice>0 && choice<=languageCount ? languages[choice-1].name : automatic;
}

Text currentLanguage(void) { return languageName(languageChoice); }

void loadLanguage(void) {
    WCHAR code[LOCALE_NAME_MAX_LENGTH]={0};
    DWORD size=sizeof(code);
    if (RegGetValueW(HKEY_CURRENT_USER,prefs,L"Language",RRF_RT_REG_SZ,
                     NULL,code,&size)!=ERROR_SUCCESS) code[0]=0;
    selectLanguage(languageIndex(code));
}

BOOL saveLanguage(void) {
    if (!languageChoice) {
        LONG rc=RegDeleteKeyValueW(HKEY_CURRENT_USER,prefs,L"Language");
        return rc==ERROR_SUCCESS || rc==ERROR_FILE_NOT_FOUND || rc==ERROR_PATH_NOT_FOUND;
    }
    return RegSetKeyValueW(HKEY_CURRENT_USER,prefs,L"Language",REG_SZ,ui->code,
        (DWORD)((wcslen(ui->code)+1)*sizeof(WCHAR)))==ERROR_SUCCESS;
}
