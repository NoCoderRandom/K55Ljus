#include "picker.h"
#include <commctrl.h>
#include <strsafe.h>

typedef struct {
    COLORREF value;
    const WCHAR *title, *channels[3], *cancel;
    BOOL syncing;
} Picker;

// Accept six hexadecimal digits with or without a leading '#'.
static BOOL parseHex(const WCHAR *text, COLORREF *result) {
    if (*text==L'#') ++text;
    if (wcslen(text)!=6) return FALSE;
    unsigned n=0;
    for (int i=0;i<6;i++) {
        WCHAR c=text[i];
        n<<=4;
        if (c>=L'0' && c<=L'9') n+=c-L'0';
        else if (c>=L'A' && c<=L'F') n+=c-L'A'+10;
        else if (c>=L'a' && c<=L'f') n+=c-L'a'+10;
        else return FALSE;
    }
    *result=RGB((n>>16)&255,(n>>8)&255,n&255);
    return TRUE;
}

static BOOL readNumbers(HWND w, COLORREF *result) {
    UINT rgb[3];
    for (int i=0;i<3;i++) {
        WCHAR buf[8];
        int len=GetDlgItemTextW(w,PICK_NUMBER+i,buf,ARRAYSIZE(buf));
        if (!len || (int)wcsspn(buf,L"0123456789")!=len) return FALSE;
        rgb[i]=GetDlgItemInt(w,PICK_NUMBER+i,NULL,FALSE);
        if (rgb[i]>255) return FALSE;
    }
    *result=RGB(rgb[0],rgb[1],rgb[2]);
    return TRUE;
}

// Keep the caret and in-progress text in the field that triggered the change.
static void syncFields(HWND w, Picker *p, int source) {
    p->syncing=TRUE;
    int rgb[]={GetRValue(p->value),GetGValue(p->value),GetBValue(p->value)};
    for (int i=0;i<3;i++) {
        if (source!=PICK_SLIDER+i)
            SendDlgItemMessageW(w,PICK_SLIDER+i,TBM_SETPOS,TRUE,rgb[i]);
        if (source!=PICK_NUMBER+i)
            SetDlgItemInt(w,PICK_NUMBER+i,rgb[i],FALSE);
    }
    if (source!=PICK_HEX) {
        WCHAR hex[8];
        StringCchPrintfW(hex,ARRAYSIZE(hex),L"#%02X%02X%02X",rgb[0],rgb[1],rgb[2]);
        SetDlgItemTextW(w,PICK_HEX,hex);
    }
    EnableWindow(GetDlgItem(w,IDOK),TRUE);
    InvalidateRect(GetDlgItem(w,PICK_PREVIEW),NULL,FALSE);
    p->syncing=FALSE;
}

static INT_PTR CALLBACK pickerProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    Picker *p=(Picker*)GetWindowLongPtrW(w,DWLP_USER);
    if (msg==WM_INITDIALOG) {
        p=(Picker*)lp;
        SetWindowLongPtrW(w,DWLP_USER,lp);
        WCHAR title[128];
        StringCchCopyW(title,ARRAYSIZE(title),p->title);
        size_t len=wcslen(title);
        if (len && title[len-1]==L'\x2026') title[len-1]=0;
        SetWindowTextW(w,title);
        SetDlgItemTextW(w,IDCANCEL,p->cancel);
        SendDlgItemMessageW(w,PICK_HEX,EM_SETLIMITTEXT,7,0);
        for (int i=0;i<3;i++) {
            SetDlgItemTextW(w,PICK_LABEL+i,p->channels[i]);
            SendDlgItemMessageW(w,PICK_NUMBER+i,EM_SETLIMITTEXT,3,0);
            SendDlgItemMessageW(w,PICK_SLIDER+i,TBM_SETRANGE,FALSE,MAKELONG(0,255));
            SendDlgItemMessageW(w,PICK_SLIDER+i,TBM_SETPAGESIZE,0,16);
        }
        syncFields(w,p,0);
        return TRUE;
    }
    if (!p) return FALSE;
    if (msg==WM_DRAWITEM && wp==PICK_PREVIEW) {
        const DRAWITEMSTRUCT *item=(const DRAWITEMSTRUCT*)lp;
        COLORREF old=SetDCBrushColor(item->hDC,p->value);
        FillRect(item->hDC,&item->rcItem,(HBRUSH)GetStockObject(DC_BRUSH));
        SetDCBrushColor(item->hDC,old);
        FrameRect(item->hDC,&item->rcItem,GetSysColorBrush(COLOR_3DSHADOW));
        return TRUE;
    }
    if (msg==WM_HSCROLL && lp && !p->syncing) {
        int id=GetDlgCtrlID((HWND)lp);
        if (id<PICK_SLIDER || id>=PICK_SLIDER+3) return FALSE;
        BYTE rgb[3];
        for (int i=0;i<3;i++)
            rgb[i]=(BYTE)SendDlgItemMessageW(w,PICK_SLIDER+i,TBM_GETPOS,0,0);
        p->value=RGB(rgb[0],rgb[1],rgb[2]);
        syncFields(w,p,id);
        return TRUE;
    }
    if (msg==WM_COMMAND && !p->syncing) {
        int id=LOWORD(wp);
        if (id==IDOK || id==IDCANCEL) {
            if (id==IDCANCEL || IsWindowEnabled(GetDlgItem(w,IDOK))) EndDialog(w,id);
            return TRUE;
        }
        if (HIWORD(wp)==EN_CHANGE) {
            BOOL valid;
            if (id==PICK_HEX) {
                WCHAR text[16];
                GetDlgItemTextW(w,id,text,ARRAYSIZE(text));
                valid=parseHex(text,&p->value);
            } else if (id>=PICK_NUMBER && id<PICK_NUMBER+3) {
                valid=readNumbers(w,&p->value);
            } else return FALSE;
            if (valid) syncFields(w,p,id);
            else EnableWindow(GetDlgItem(w,IDOK),FALSE);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL pickColor(HWND owner, COLORREF *color, const WCHAR *title,
               const WCHAR *red, const WCHAR *green, const WCHAR *blue,
               const WCHAR *cancel) {
    INITCOMMONCONTROLSEX init={sizeof(init),ICC_BAR_CLASSES};
    if (!InitCommonControlsEx(&init)) return FALSE;
    Picker p={.value=*color,.title=title,.channels={red,green,blue},.cancel=cancel};
    if (DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(PICK_DIALOG),
                        owner,pickerProc,(LPARAM)&p)!=IDOK) return FALSE;
    *color=p.value;
    return TRUE;
}
