// Offline catalog and layout checks. No device or user settings are changed.
#ifdef NDEBUG
#error Tests require assertions.
#endif
#include "i18n.h"
#include <assert.h>
#include <stdio.h>
#include <wchar.h>

static void checkWidth(HDC dc,Text s,int available,int dpi) {
    SIZE size;
    assert(GetTextExtentPoint32W(dc,s,(int)wcslen(s),&size));
    if (size.cx>MulDiv(available,dpi,96)) {
        fprintf(stderr,"%ls: %ls needs %ld pixels at %d DPI\n",ui->code,s,size.cx,dpi);
        assert(0);
    }
}
static void layout(HDC dc,int dpi,int height,int weight) {
    HFONT font=CreateFontW(-MulDiv(height,dpi,96),0,0,0,weight,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
        DEFAULT_PITCH,L"Segoe UI");
    assert(font);
    HGDIOBJ old=SelectObject(dc,font);
    if (height==14) {
        Text status[]={ui->connected,ui->waiting,ui->busy,ui->closeIcue,ui->unknown,ui->retry};
        for (size_t i=0;i<ARRAYSIZE(status);i++) checkWidth(dc,status[i],160,dpi);
        checkWidth(dc,ui->language,95,dpi);
        checkWidth(dc,ui->brightness,222,dpi);
        checkWidth(dc,ui->selected,222,dpi);
        checkWidth(dc,languageName(0),214,dpi);
    } else if (height==15) {
        checkWidth(dc,ui->custom,206,dpi);
        checkWidth(dc,ui->onAction,116,dpi);
        checkWidth(dc,ui->offAction,116,dpi);
        for (int i=0;i<8;i++) checkWidth(dc,ui->colors[i],136,dpi);
    } else checkWidth(dc,L"Corsair K55 RGB PRO",198,dpi);
    SelectObject(dc,old);
    DeleteObject(font);
}
int main(void) {
    assert(languageCount>=12);
    assert(displayLanguage(L"sv-SE")==languageIndex(L"sv"));
    assert(displayLanguage(L"de-AT")==languageIndex(L"de"));
    assert(displayLanguage(L"fr-CA")==languageIndex(L"fr"));
    assert(displayLanguage(L"en_US")==languageIndex(L"en"));
    assert(displayLanguage(L"PT-br")==languageIndex(L"pt"));
    assert(displayLanguage(L"nn-NO")==languageIndex(L"nb"));
    assert(displayLanguage(L"ja-JP")==languageIndex(L"en"));
    assert(languageIndex(L"unknown")==0 && languageIndex(L"english")==0);
    assert(languageIndex(L"")==0 && languageIndex(NULL)==0);
    HDC dc=CreateCompatibleDC(NULL);
    assert(dc);
    for (int i=1;i<=languageCount;i++) {
        selectLanguage(i);
        Text strings[]={ui->code,ui->name,ui->language,ui->automatic,ui->off,ui->connected,
            ui->waiting,ui->busy,ui->closeIcue,ui->unknown,ui->retry,ui->brightness,
            ui->selected,ui->custom,ui->onAction,ui->offAction,ui->choose,ui->reset,
            ui->exit,ui->cancel,ui->install,ui->uninstall,ui->prompt,ui->removePrompt,
            ui->done,ui->removed,ui->warning,ui->error};
        for (size_t j=0;j<ARRAYSIZE(strings);j++) assert(strings[j] && *strings[j]);
        for (int j=0;j<8;j++) assert(ui->colors[j] && *ui->colors[j]);
        assert(languageIndex(ui->code)==i && !wcscmp(currentLanguage(),ui->name));
        for (int dpi=96;dpi<=192;dpi+=24) {
            layout(dc,dpi,19,600);
            layout(dc,dpi,14,400);
            layout(dc,dpi,15,600);
        }
    }
    DeleteDC(dc);
    selectLanguage(languageIndex(L"de"));
    assert(!wcscmp(ui->colors[0],L"Rot") && !wcscmp(ui->language,L"Sprache"));
    selectLanguage(languageIndex(L"fr"));
    assert(!wcscmp(ui->colors[0],L"Rouge") && !wcscmp(ui->language,L"Langue"));
    selectLanguage(languageIndex(L"en"));
    assert(!wcscmp(ui->colors[0],L"Red") && !wcscmp(ui->language,L"Language"));
    selectLanguage(languageCount+1);
    assert(!languageChoice && wcsstr(currentLanguage(),ui->name));
    printf("%d languages passed catalog, fallback and label width tests.\n",languageCount);
    return 0;
}
