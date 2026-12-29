#include "panel.h"
#include "i18n.h"
#include "picker.h"
#include <dbt.h>
#include <hidsdi.h>
#include <shellapi.h>
#include <strsafe.h>
#include <tlhelp32.h>
#include <wchar.h>

enum { SHOW = WM_APP+1, QUIT, TRAY, CHECK_TIMER=1, RETRY_TIMER=2,
       OPEN_ITEM=201, RED_ITEM, EXIT_ITEM, LANGUAGE_BASE=300 };
static const WCHAR winClass[]=L"K55LjusWindow_1B1C_1BA4";
static const WCHAR config[]=L"Software\\K55Ljus";
static HDEVNOTIFY deviceNotice;
static NOTIFYICONDATAW icon;
static UINT taskbarCreated;
static COLORREF color=FIRST_COLOR, previous=FIRST_COLOR;
static K55 kb;
static K55Result result=K55_UNPLUGGED;
static BOOL iconAdded, picking;

static void setIcon(void) {
    WCHAR hex[16];
    StringCchPrintfW(icon.szTip,ARRAYSIZE(icon.szTip),L"K55 Ljus · %s · %s",
        colorName(color,hex),result==K55_READY && color ? L"100 %" : statusText(result));
    if (!iconAdded || !Shell_NotifyIconW(NIM_MODIFY,&icon))
        iconAdded=Shell_NotifyIconW(NIM_ADD,&icon);
}
static void readColor(void) {
    DWORD value=FIRST_COLOR, bytes=sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER,config,L"Color",RRF_RT_REG_DWORD,NULL,
                     &value,&bytes)==ERROR_SUCCESS && value<=0xffffff) color=value;
}
static BOOL icueRunning(void) {
    DWORD session;
    if (!ProcessIdToSessionId(GetCurrentProcessId(),&session)) return FALSE;
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if (list==INVALID_HANDLE_VALUE) return FALSE;
    BOOL found=FALSE;
    PROCESSENTRY32W p={.dwSize=sizeof(p)};
    if (Process32FirstW(list,&p)) do {
        DWORD other;
        if (!_wcsicmp(p.szExeFile,L"iCUE.exe") &&
            ProcessIdToSessionId(p.th32ProcessID,&other) && other==session) {
            found=TRUE;
            break;
        }
    } while (Process32NextW(list,&p));
    CloseHandle(list);
    return found;
}
static void update(HWND w, K55Result r) {
    result=r;
    panelUpdate(w,color,r);
    setIcon();
}
static void apply(HWND w, BOOL reconnect) {
    KillTimer(w,RETRY_TIMER);
    if (icueRunning()) {
        k55Release(&kb,FALSE);
        update(w,K55_ICUE);
        SetTimer(w,RETRY_TIMER,5000,NULL);
        return;
    }
    if (reconnect) k55Release(&kb,FALSE);
    K55Result r=kb.device ? K55_READY : k55Connect(&kb);
    if (r==K55_READY) r=k55Apply(&kb,color);
    if (r!=K55_READY && r!=K55_NO_LEVEL && r!=K55_LEVEL) {
        k55Release(&kb,kb.software && !icueRunning());
        if (r!=K55_UNPLUGGED) SetTimer(w,RETRY_TIMER,5000,NULL);
    }
    update(w,r);
}
static void choose(HWND w,COLORREF c) {
    if (color) previous=color;
    color=c;
    RegSetKeyValueW(HKEY_CURRENT_USER,config,L"Color",REG_DWORD,&color,sizeof(color));
    apply(w,FALSE);
}
static void custom(HWND w) {
    COLORREF value=color;
    picking=TRUE;
    if (pickColor(w,&value,ui->custom,ui->colors[0],ui->colors[3],ui->colors[5],ui->cancel))
        choose(w,value);
    picking=FALSE;
}
static HMENU languageMenu(void) {
    HMENU m=CreatePopupMenu();
    for (int i=0;i<=languageCount;i++) {
        if (i==1) AppendMenuW(m,MF_SEPARATOR,0,NULL);
        AppendMenuW(m,MF_STRING,LANGUAGE_BASE+i,languageName(i));
    }
    CheckMenuRadioItem(m,LANGUAGE_BASE,LANGUAGE_BASE+languageCount,
        LANGUAGE_BASE+languageChoice,MF_BYCOMMAND);
    return m;
}
static void showLanguages(HWND w) {
    RECT r;
    GetWindowRect(GetDlgItem(w,LANGUAGE_BUTTON),&r);
    HMENU m=languageMenu();
    UINT command=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTALIGN,
        r.right,r.bottom,0,w,NULL);
    DestroyMenu(m);
    if (command) PostMessageW(w,WM_COMMAND,command,0);
}
static void menu(HWND w) {
    HMENU m=CreatePopupMenu();
    AppendMenuW(m,MF_STRING,OPEN_ITEM,ui->choose);
    AppendMenuW(m,MF_STRING,RED_ITEM,ui->reset);
    AppendMenuW(m,MF_STRING,POWER_BUTTON,color ? ui->offAction : ui->onAction);
    AppendMenuW(m,MF_POPUP,(UINT_PTR)languageMenu(),ui->language);
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING,EXIT_ITEM,ui->exit);
    SetMenuDefaultItem(m,OPEN_ITEM,FALSE);
    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(w);
    UINT id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_BOTTOMALIGN,
        pt.x,pt.y,0,w,NULL);
    DestroyMenu(m);
    PostMessageW(w,WM_NULL,0,0);
    if (id) PostMessageW(w,WM_COMMAND,id,0);
}
static void check(HWND w) {
    // The K55 drops software lighting after around 60 s without a command.
    if (!kb.device) {
        if (result!=K55_UNPLUGGED || !deviceNotice) apply(w,TRUE);
    } else if (result==K55_LEVEL || icueRunning() || !k55Pulse(&kb)) {
        apply(w,TRUE);
    }
    if (!iconAdded) setIcon();
}
static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if (taskbarCreated && msg==taskbarCreated) {
        iconAdded=FALSE; setIcon(); return 0;
    }
    switch(msg) {
    case WM_TIMER:
        if (wp==CHECK_TIMER) check(w);
        if (wp==RETRY_TIMER) apply(w,TRUE);
        return 0;
    case WM_POWERBROADCAST:
        if (wp==PBT_APMRESUMEAUTOMATIC || wp==PBT_APMRESUMESUSPEND)
            SetTimer(w,RETRY_TIMER,600,NULL);
        return TRUE;
    case WM_DEVICECHANGE:
        if ((wp==DBT_DEVICEARRIVAL || wp==DBT_DEVICEREMOVECOMPLETE) && lp) {
            const DEV_BROADCAST_DEVICEINTERFACE_W *d=(void*)lp;
            if (d->dbcc_devicetype==DBT_DEVTYP_DEVICEINTERFACE && k55Path(d->dbcc_name)) {
                k55Release(&kb,FALSE);
                update(w,K55_UNPLUGGED);
                SetTimer(w,RETRY_TIMER,350,NULL);
            }
        }
        return TRUE;
    case SHOW:
        if (!picking) panelOpen(w);
        else SetForegroundWindow(GetLastActivePopup(w));
        return 0;
    case TRAY:
        if (lp==WM_LBUTTONUP || lp==NIN_KEYSELECT) PostMessageW(w,SHOW,0,0);
        else if (lp==WM_RBUTTONUP && !picking) menu(w);
        return 0;
    case WM_COMMAND: {
        int id=LOWORD(wp);
        if (id>=SWATCH_BASE && id<SWATCH_BASE+SWATCH_COUNT)
            choose(w,palette[id-SWATCH_BASE]);
        else if (id==POWER_BUTTON) choose(w,color ? 0:previous);
        else if (id==CUSTOM_BUTTON) custom(w);
        else if (id==LANGUAGE_BUTTON) showLanguages(w);
        else if (id>=LANGUAGE_BASE && id<=LANGUAGE_BASE+languageCount) {
            selectLanguage(id-LANGUAGE_BASE);
            saveLanguage();
            update(w,result);
        }
        else if (id==RED_ITEM) choose(w,FIRST_COLOR);
        else if (id==OPEN_ITEM) panelOpen(w);
        else if (id==EXIT_ITEM) DestroyWindow(w);
        else if (id==IDCANCEL) ShowWindow(w,SW_HIDE);
        else if (id==IDOK && IsChild(w,GetFocus())) SendMessageW(GetFocus(),BM_CLICK,0,0);
        return 0;
    }
    case WM_PAINT: panelPaint(w); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_DRAWITEM: panelButton((DRAWITEMSTRUCT*)lp); return TRUE;
    case WM_CLOSE: ShowWindow(w,SW_HIDE); return 0;
    case QUIT: DestroyWindow(w); return 0;
    case WM_DESTROY:
        if (deviceNotice) UnregisterDeviceNotification(deviceNotice);
        Shell_NotifyIconW(NIM_DELETE,&icon);
        k55Release(&kb,!icueRunning());
        panelFree();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE prior,LPWSTR args,int show) {
    (void)prior; (void)show;
    BOOL quit=!_wcsicmp(args,L"/exit"), quiet=!_wcsicmp(args,L"/tray");
    HANDLE mutex=CreateMutexW(NULL,FALSE,L"Local\\K55Ljus_1B1C_1BA4_v1");
    if (!mutex) return 1;
    if (GetLastError()==ERROR_ALREADY_EXISTS || quit) {
        HWND existing=FindWindowW(winClass,NULL);
        if (!existing && !quit) {
            for (int i=0;i<20 && !existing;i++) {
                Sleep(30);
                existing=FindWindowW(winClass,NULL);
            }
        }
        if (existing && quit) {
            DWORD pid; GetWindowThreadProcessId(existing,&pid);
            HANDLE p=OpenProcess(SYNCHRONIZE,FALSE,pid);
            PostMessageW(existing,QUIT,0,0);
            if (p) { WaitForSingleObject(p,4000); CloseHandle(p); }
        } else if (existing && !quiet) {
            DWORD pid; GetWindowThreadProcessId(existing,&pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(existing,SHOW,0,0);
        }
        CloseHandle(mutex);
        return 0;
    }
    loadLanguage();
    HICON small=LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
    WNDCLASSEXW wc={.cbSize=sizeof(wc),.hInstance=instance,.lpfnWndProc=proc,
        .lpszClassName=winClass,.hCursor=LoadCursorW(NULL,IDC_ARROW),
        .hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1)),.hIconSm=small};
    if (!RegisterClassExW(&wc)) return 1;
    HWND w=CreateWindowExW(0,winClass,L"K55 Ljus",WS_OVERLAPPED|WS_CAPTION|
        WS_SYSMENU|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,430,370,
        NULL,NULL,instance,NULL);
    if (!w) return 1;
    DEV_BROADCAST_DEVICEINTERFACE_W d={.dbcc_size=sizeof(d),
        .dbcc_devicetype=DBT_DEVTYP_DEVICEINTERFACE};
    HidD_GetHidGuid(&d.dbcc_classguid);
    deviceNotice=RegisterDeviceNotificationW(w,&d,DEVICE_NOTIFY_WINDOW_HANDLE);
    taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
    icon.cbSize=sizeof(icon); icon.uFlags=NIF_TIP|NIF_MESSAGE|NIF_ICON;
    icon.uID=1; icon.hWnd=w; icon.uCallbackMessage=TRAY; icon.hIcon=small;
    readColor();
    apply(w,TRUE);
    SetTimer(w,CHECK_TIMER,30000,NULL);
    if (!quiet) panelOpen(w);
    MSG m;
    while (GetMessageW(&m,NULL,0,0)>0) {
        if (IsWindowVisible(w) && IsDialogMessageW(w,&m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    CloseHandle(mutex);
    return 0;
}
