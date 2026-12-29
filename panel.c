#include "panel.h"
#include "i18n.h"
#include <dwmapi.h>
#include <strsafe.h>

const COLORREF palette[SWATCH_COUNT] = {
    FIRST_COLOR, RGB(255,90,0), RGB(255,211,0), RGB(0,255,48),
    RGB(0,217,255), RGB(0,58,255), RGB(172,0,255), RGB(255,255,255)
};
static const COLORREF bg=RGB(22,24,30), fg=RGB(246,247,251), sub=RGB(169,177,192);
static COLORREF current;
static K55Result state;
static int dpi;
static HFONT title, body, label;
static int px(int n) { return MulDiv(n,dpi,96); }

const WCHAR *colorName(COLORREF color, WCHAR hex[16]) {
    if (!color) return ui->off;
    for (int i=0;i<SWATCH_COUNT;i++) if (palette[i]==color) return ui->colors[i];
    StringCchPrintfW(hex,16,L"#%02X%02X%02X",GetRValue(color),GetGValue(color),GetBValue(color));
    return hex;
}

const WCHAR *statusText(K55Result r) {
    switch(r) {
    case K55_READY: return ui->connected;
    case K55_UNPLUGGED: return ui->waiting;
    case K55_BUSY: return ui->busy;
    case K55_ICUE: return ui->closeIcue;
    case K55_NO_LEVEL: case K55_LEVEL: return ui->unknown;
    default: return ui->retry;
    }
}

static HFONT uiFont(int size, int weight) {
    return CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
}

static void button(HWND w, int id, const WCHAR *text, int x, int y, int width, int height) {
    CreateWindowExW(0,L"BUTTON",text,WS_VISIBLE|WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
        px(x),px(y),px(width),px(height),w,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}

void panelOpen(HWND w) {
    if (!title) {
        dpi=GetDpiForWindow(w);
        title=uiFont(19,600);
        body=uiFont(15,600);
        label=uiFont(14,400);
        RECT r={0,0,px(404),px(367)}, desk;
        AdjustWindowRectEx(&r,(DWORD)GetWindowLongPtrW(w,GWL_STYLE),FALSE,0);
        int width=r.right-r.left, height=r.bottom-r.top;
        SystemParametersInfoW(SPI_GETWORKAREA,0,&desk,0);
        SetWindowPos(w,NULL,(desk.left+desk.right-width)/2,(desk.top+desk.bottom-height)/2,
            width,height,SWP_NOZORDER|SWP_NOACTIVATE);
        BOOL dark=TRUE;
        DwmSetWindowAttribute(w,20,&dark,sizeof(dark));
        for (int i=0;i<SWATCH_COUNT;i++)
            button(w,SWATCH_BASE+i,ui->colors[i],17+i*47,196,41,43);
        button(w,CUSTOM_BUTTON,ui->custom,22,257,220,42);
        button(w,POWER_BUTTON,current ? ui->offAction : ui->onAction,254,257,128,42);
        button(w,LANGUAGE_BUTTON,ui->language,22,311,360,38);
        panelUpdate(w,current,state);
    }
    ShowWindow(w,SW_RESTORE);
    SetForegroundWindow(w);
    SetFocus(GetDlgItem(w,SWATCH_BASE));
}

void panelUpdate(HWND w, COLORREF color, K55Result result) {
    current=color;
    state=result;
    if (title) {
        for (int i=0;i<SWATCH_COUNT;i++)
            SetDlgItemTextW(w,SWATCH_BASE+i,ui->colors[i]);
        SetDlgItemTextW(w,CUSTOM_BUTTON,ui->custom);
        SetDlgItemTextW(w,POWER_BUTTON,current ? ui->offAction : ui->onAction);
        WCHAR language[128];
        StringCchPrintfW(language,ARRAYSIZE(language),L"%s · %s",ui->language,currentLanguage());
        SetDlgItemTextW(w,LANGUAGE_BUTTON,language);
        RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
}

// Draw a compact, static keyboard preview only while the panel is open.
static void tile(HDC dc,int x,int y,int width,int height,int round,COLORREF c) {
    SetDCBrushColor(dc,c);
    RoundRect(dc,px(x),px(y),px(x+width),px(y+height),px(round),px(round));
}
static void caption(HDC dc, HFONT font, COLORREF color, const WCHAR *s,
                    int x,int y,int width,int height,UINT align) {
    RECT r={px(x),px(y),px(x+width),px(y+height)};
    SelectObject(dc,font);
    SetTextColor(dc,color);
    DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|align);
}
static COLORREF mix(COLORREF c,int scale,int floor) {
    return RGB(floor+GetRValue(c)*scale/255,floor+GetGValue(c)*scale/255,
               floor+GetBValue(c)*scale/255);
}
static void preview(HDC dc) {
    COLORREF c=current ? mix(current,228,23) : RGB(51,55,64);
    tile(dc,22,55,361,96,16,RGB(7,8,11));
    tile(dc,28,61,349,84,10,mix(c,60,8));
    for (int r=0;r<6;r++) {
        int y=65+r*13+(r ? 2:0);
        tile(dc,32,y,10,10,4,c);
        // Key widths in units of half a key. Each row totals 30 units.
        static const int rows[6][16]={
            {2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
            {2,2,2,2,2,2,2,2,2,2,2,2,2,4},
            {3,2,2,2,2,2,2,2,2,2,2,2,2,3},
            {4,2,2,2,2,2,2,2,2,2,2,2,4},
            {5,2,2,2,2,2,2,2,2,2,2,5},
            {3,3,3,12,3,3,3}
        };
        int x=48;
        for (int j=0;rows[r][j];j++) {
            int width=rows[r][j]*7;
            tile(dc,x,y,width-3,10,4,c);
            x+=width;
        }
        for (int j=0;j<3;j++)
            if (r<3 || r==5 || (r==4 && j==1)) tile(dc,264+j*14,y,11,10,4,c);
        for (int j=0;j<4;j++) {
            if ((r==5 && j==1) || (j==3 && (r==3 || r==5))) continue;
            tile(dc,316+j*14,y,r==5 && j==0 ? 25:11,
                 j==3 && (r==2 || r==4) ? 23:10,4,c);
        }
    }
}
static void initCanvas(HDC dc, RECT area) {
    SelectObject(dc,GetStockObject(NULL_PEN));
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,bg);
    FillRect(dc,&area,(HBRUSH)GetStockObject(DC_BRUSH));
    SetBkMode(dc,TRANSPARENT);
}
void panelPaint(HWND w) {
    PAINTSTRUCT ps;
    HDC out=BeginPaint(w,&ps);
    if (title) {
        RECT area;
        GetClientRect(w,&area);
        HDC dc=CreateCompatibleDC(out);
        HBITMAP buffer=CreateCompatibleBitmap(out,area.right,area.bottom);
        HGDIOBJ old=SelectObject(dc,buffer);
        initCanvas(dc,area);
        caption(dc,title,fg,L"Corsair K55 RGB PRO",22,13,198,30,DT_LEFT);
        caption(dc,label,state==K55_READY ? RGB(106,226,172):RGB(255,198,98),
            statusText(state),222,14,160,30,DT_RIGHT);
        preview(dc);
        WCHAR hex[16];
        caption(dc,body,fg,colorName(current,hex),22,162,136,28,DT_LEFT);
        const WCHAR *power = !current ? L"0 %" :
            state==K55_READY ? ui->brightness : ui->selected;
        caption(dc,label,sub,power,160,162,222,28,DT_RIGHT);
        BitBlt(out,0,0,area.right,area.bottom,dc,0,0,SRCCOPY);
        SelectObject(dc,old);
        DeleteObject(buffer);
        DeleteDC(dc);
    }
    EndPaint(w,&ps);
}
void panelButton(const DRAWITEMSTRUCT *item) {
    HDC dc=item->hDC;
    int saved=SaveDC(dc);
    RECT rc=item->rcItem;
    initCanvas(dc,rc);
    BOOL down=(item->itemState & ODS_SELECTED)!=0;
    int idx=(int)item->CtlID-SWATCH_BASE;
    if (idx>=0 && idx<SWATCH_COUNT) {
        COLORREF c=palette[idx];
        // Supersample the swatches at 4x so the selection ring stays round.
        HDC tmp=CreateCompatibleDC(dc);
        HBITMAP bm=CreateCompatibleBitmap(dc,164,172);
        HGDIOBJ old=SelectObject(tmp,bm);
        initCanvas(tmp,(RECT){0,0,164,172});
        if (c==current) {
            SetDCBrushColor(tmp,fg); Ellipse(tmp,2,6,162,166);
            SetDCBrushColor(tmp,bg); Ellipse(tmp,10,14,154,158);
        }
        SetDCBrushColor(tmp,c);
        int d=down ? 28:20;
        Ellipse(tmp,d,d+4,164-d,168-d);
        SetStretchBltMode(dc,HALFTONE);
        SetBrushOrgEx(dc,0,0,NULL);
        StretchBlt(dc,0,0,rc.right,rc.bottom,tmp,0,0,164,172,SRCCOPY);
        SelectObject(tmp,old); DeleteObject(bm); DeleteDC(tmp);
    } else if (item->CtlID==LANGUAGE_BUTTON) {
        SetDCBrushColor(dc,down ? RGB(58,62,74):RGB(32,35,43));
        RoundRect(dc,0,0,rc.right,rc.bottom,px(16),px(16));
        caption(dc,label,sub,ui->language,14,0,95,38,DT_LEFT);
        caption(dc,label,fg,currentLanguage(),110,0,214,38,DT_RIGHT);
        HPEN pen=CreatePen(PS_SOLID,px(2),sub);
        HGDIOBJ old=SelectObject(dc,pen);
        MoveToEx(dc,px(335),px(17),NULL);
        LineTo(dc,px(340),px(22));
        LineTo(dc,px(345),px(17));
        SelectObject(dc,old);
        DeleteObject(pen);
    } else {
        SetDCBrushColor(dc,down ? RGB(70,73,84):RGB(44,48,58));
        RoundRect(dc,0,0,rc.right,rc.bottom,px(16),px(16));
        WCHAR text[80]; GetWindowTextW(item->hwndItem,text,ARRAYSIZE(text));
        SelectObject(dc,body); SetTextColor(dc,fg);
        DrawTextW(dc,text,-1,&rc,DT_SINGLELINE|DT_VCENTER|DT_CENTER);
    }
    if ((item->itemState & (ODS_FOCUS|ODS_NOFOCUSRECT))==ODS_FOCUS)
        DrawFocusRect(dc,&rc);
    RestoreDC(dc,saved);
}
void panelFree(void) {
    if (title) { DeleteObject(title); DeleteObject(body); DeleteObject(label); }
}
