// Build with build.ps1 to embed the matching application.
#define COBJMACROS
#include <windows.h>
#include <shlobj.h>
#include <strsafe.h>
#include "i18n.h"

#define NAME L"K55 Ljus"
#define HKCU HKEY_CURRENT_USER
#define UNINST L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\K55Ljus"
#define RUN L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define FMT(dst, ...) SUCCEEDED(StringCchPrintfW(dst, ARRAYSIZE(dst), __VA_ARGS__))
static WCHAR dir[MAX_PATH], app[MAX_PATH], setup[MAX_PATH], link[MAX_PATH], self[MAX_PATH];
static WCHAR runCmd[MAX_PATH+24], unCmd[MAX_PATH+24];
static BOOL silent;
static BOOL removing;

static void localizeSetup(HWND w) {
    SetDlgItemTextW(w,211,ui->language);
    SetDlgItemTextW(w,213,removing ? ui->removePrompt : ui->prompt);
    SetDlgItemTextW(w,IDOK,removing ? ui->uninstall : ui->install);
    SetDlgItemTextW(w,IDCANCEL,ui->cancel);
    HWND box=GetDlgItem(w,212);
    SendMessageW(box,CB_DELETESTRING,0,0);
    SendMessageW(box,CB_INSERTSTRING,0,(LPARAM)languageName(0));
    SendMessageW(box,CB_SETCURSEL,languageChoice,0);
}
static INT_PTR CALLBACK confirm(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    (void)lp;
    if (msg==WM_INITDIALOG) {
        HWND box=GetDlgItem(w,212);
        for (int i=0;i<=languageCount;i++)
            SendMessageW(box,CB_ADDSTRING,0,(LPARAM)languageName(i));
        localizeSetup(w);
        if (removing) {
            SendMessageW(w,DM_SETDEFID,IDCANCEL,0);
            SetFocus(GetDlgItem(w,IDCANCEL));
            return FALSE;
        }
        return TRUE;
    }
    if (msg==WM_COMMAND && LOWORD(wp)==212 && HIWORD(wp)==CBN_SELCHANGE) {
        int index=(int)SendDlgItemMessageW(w,212,CB_GETCURSEL,0,0);
        selectLanguage(index);
        localizeSetup(w);
        return TRUE;
    }
    if (msg==WM_COMMAND && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        EndDialog(w,LOWORD(wp));
        return TRUE;
    }
    return FALSE;
}

static BOOL paths(void) {
    WCHAR local[MAX_PATH], desktop[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL,self,MAX_PATH);
    return n && n < MAX_PATH &&
        SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,local)) &&
        SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_DESKTOPDIRECTORY,NULL,0,desktop)) &&
        SetCurrentDirectoryW(local) && // Don't pin the install directory during removal.
        FMT(dir,L"%ls\\Programs\\K55Ljus",local) &&
        FMT(app,L"%ls\\K55Ljus.exe",dir) &&
        FMT(setup,L"%ls\\K55Setup.exe",dir) &&
        FMT(link,L"%ls\\K55 Ljus.lnk",desktop) &&
        FMT(runCmd,L"\"%ls\" /tray",app) &&
        FMT(unCmd,L"\"%ls\" /uninstall",setup);
}

static BOOL missing(const WCHAR *path) {
    if (GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES) return FALSE;
    DWORD e=GetLastError();
    return e==ERROR_FILE_NOT_FOUND || e==ERROR_PATH_NOT_FOUND;
}

static BOOL ownedFile(const WCHAR *path, const WCHAR *original) {
    if (GetFileAttributesW(path)&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) return FALSE;
    DWORD n=GetFileVersionInfoSizeW(path,NULL);
    if (!n || n>1048576) return FALSE;
    void *info=malloc(n), *name=NULL;
    UINT len;
    BOOL ok=info && GetFileVersionInfoW(path,0,n,info) &&
        VerQueryValueW(info,L"\\StringFileInfo\\041D04B0\\ProductName",&name,&len) &&
        len && !wcscmp(name,NAME) &&
        VerQueryValueW(info,L"\\StringFileInfo\\041D04B0\\OriginalFilename",&name,&len) &&
        len && !wcscmp(name,original);
    free(info);
    return ok;
}

// 0 absent, 1 owned, -1 reserved by something else.
static int regState(const WCHAR *key, const WCHAR *value, const WCHAR *expected) {
    WCHAR text[512];
    DWORD bytes=sizeof(text);
    LONG rc=RegGetValueW(HKCU,key,value,RRF_RT_REG_SZ,NULL,text,&bytes);
    if (rc==ERROR_FILE_NOT_FOUND || rc==ERROR_PATH_NOT_FOUND) {
        HKEY h;
        if (!wcscmp(key,UNINST) && !RegOpenKeyExW(HKCU,key,0,KEY_READ,&h)) {
            RegCloseKey(h);
            return -1;
        }
        return 0;
    }
    return rc==ERROR_SUCCESS && !_wcsicmp(text,expected) ? 1 : -1;
}

static BOOL put(HKEY key, const WCHAR *name, const WCHAR *value) {
    return RegSetValueExW(key,name,0,REG_SZ,(const BYTE *)value,
        (DWORD)((wcslen(value)+1)*sizeof(*value)))==ERROR_SUCCESS;
}

static BOOL registerApp(void) {
    HKEY h;
    if (RegCreateKeyExW(HKCU,UNINST,0,NULL,0,KEY_SET_VALUE,NULL,&h,NULL)) return FALSE;
    BOOL ok=put(h,L"UninstallString",unCmd) && put(h,L"DisplayName",NAME) &&
        put(h,L"DisplayVersion",L"1.1.0") && put(h,L"DisplayIcon",app) &&
        put(h,L"InstallLocation",dir);
    RegCloseKey(h);
    if (!ok || RegCreateKeyExW(HKCU,RUN,0,NULL,0,KEY_SET_VALUE,NULL,&h,NULL)) return FALSE;
    ok=put(h,NAME,runCmd);
    RegCloseKey(h);
    return ok;
}

static BOOL unregisterApp(void) {
    if (regState(RUN,NAME,runCmd)==1 && RegDeleteKeyValueW(HKCU,RUN,NAME)) return FALSE;
    return regState(UNINST,L"UninstallString",unCmd)!=1 || !RegDeleteKeyW(HKCU,UNINST);
}

static BOOL shortcut(BOOL create) {
    IShellLinkW *s=NULL;
    IPersistFile *p=NULL;
    if (FAILED(CoCreateInstance(&CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,
                                &IID_IShellLinkW,(void **)&s))) return FALSE;
    BOOL ok=SUCCEEDED(IShellLinkW_QueryInterface(s,&IID_IPersistFile,(void **)&p));
    if (ok && create) {
        ok=SUCCEEDED(IShellLinkW_SetPath(s,app)) &&
           SUCCEEDED(IShellLinkW_SetWorkingDirectory(s,dir)) &&
           SUCCEEDED(IShellLinkW_SetDescription(s,NAME)) &&
           SUCCEEDED(IPersistFile_Save(p,link,TRUE));
    } else if (ok) {
        WCHAR target[MAX_PATH]={0};
        ok=SUCCEEDED(IPersistFile_Load(p,link,STGM_READ)) &&
           SUCCEEDED(IShellLinkW_GetPath(s,target,MAX_PATH,NULL,SLGP_RAWPATH)) &&
           !_wcsicmp(target,app);
    }
    if (p) IPersistFile_Release(p);
    IShellLinkW_Release(s);
    return ok;
}

static BOOL launch(const WCHAR *path, WCHAR *cmd, BOOL wait) {
    STARTUPINFOW si={.cb=sizeof(si)};
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(path,cmd,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi)) return FALSE;
    BOOL ok=!wait || WaitForSingleObject(pi.hProcess,4000)==WAIT_OBJECT_0;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return ok;
}

static BOOL stopApp(void) {
    WCHAR cmd[MAX_PATH+24];
    if (missing(app)) return TRUE;
    return FMT(cmd,L"\"%ls\" /exit",app) && launch(app,cmd,TRUE);
}

static BOOL deploy(BOOL existing) {
    HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(101),RT_RCDATA);
    DWORD size=res ? SizeofResource(NULL,res) : 0, written=0;
    const void *data=size ? LockResource(LoadResource(NULL,res)) : NULL;
    WCHAR temp[MAX_PATH];
    if (!data || !FMT(temp,L"%ls\\K55Ljus-%lu.tmp",dir,GetCurrentProcessId())) return FALSE;
    HANDLE h=CreateFileW(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if (h==INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok=WriteFile(h,data,size,&written,NULL) && written==size;
    CloseHandle(h);
    if (ok && stopApp()) {
        for (int i=0;i<40;i++) {
            if (MoveFileExW(temp,app,existing ? MOVEFILE_REPLACE_EXISTING : 0)) return TRUE;
            Sleep(100);
        }
    }
    DeleteFileW(temp);
    return FALSE;
}

static BOOL install(BOOL existing) {
    int startup=regState(RUN,NAME,runCmd);
    if (startup<0 || (!existing && startup!=0)) return FALSE;
    if (!existing) {
        HKEY h;
        LONG status=RegOpenKeyExW(HKCU,UNINST,0,KEY_QUERY_VALUE,&h);
        if (!status) RegCloseKey(h);
        if (status!=ERROR_FILE_NOT_FOUND && status!=ERROR_PATH_NOT_FOUND) return FALSE;
    }
    BOOL newLink=missing(link), newSetup=missing(setup);
    if (!newLink && (!existing || !shortcut(FALSE))) return FALSE;
    int rc=SHCreateDirectoryExW(NULL,dir,NULL);
    if (rc!=ERROR_SUCCESS && rc!=ERROR_ALREADY_EXISTS) return FALSE;
    if (GetFileAttributesW(dir)&FILE_ATTRIBUTE_REPARSE_POINT) return FALSE;
    if (_wcsicmp(self,setup) && !CopyFileW(self,setup,newSetup)) return FALSE;
    BOOL deployed=deploy(existing);
    if (deployed && (!newLink || shortcut(TRUE)) && registerApp()) {
        if (!silent) saveLanguage();
        WCHAR cmd[ARRAYSIZE(runCmd)];
        StringCchCopyW(cmd,ARRAYSIZE(cmd),runCmd);
        if (!launch(app,cmd,FALSE) && !silent)
            MessageBoxW(NULL,ui->warning,NAME,MB_ICONWARNING);
        return TRUE;
    }
    if (!existing) {
        unregisterApp();
        if (newLink && shortcut(FALSE)) DeleteFileW(link);
        if (deployed) DeleteFileW(app);
        if (newSetup) DeleteFileW(setup);
        RemoveDirectoryW(dir);
    }
    return FALSE;
}

// The running image cannot be deleted until it exits. Move just that file
// to an OS-created .tmp name so the install directory can be removed now.
static BOOL finishCleanup(void) {
    if (missing(setup) || DeleteFileW(setup)) return TRUE;
    if (_wcsicmp(self,setup)) return FALSE;
    WCHAR temp[MAX_PATH], target[MAX_PATH];
    DWORD n=GetTempPathW(MAX_PATH,temp);
    if (!n || n>=MAX_PATH || !GetTempFileNameW(temp,L"K55",0,target)) return FALSE;
    if (MoveFileExW(setup,target,MOVEFILE_REPLACE_EXISTING)) return TRUE;
    DeleteFileW(target);
    return FALSE;
}

static void clearPreferences(void) {
    static const WCHAR path[]=L"Software\\K55Ljus";
    HKEY key;
    if (RegOpenKeyExW(HKCU,path,0,KEY_QUERY_VALUE|KEY_SET_VALUE,&key)) return;
    DWORD type, keys=0, values=0;
    if (!RegQueryValueExW(key,L"Color",NULL,&type,NULL,NULL) && type==REG_DWORD)
        RegDeleteValueW(key,L"Color");
    if (!RegQueryValueExW(key,L"Language",NULL,&type,NULL,NULL) && type==REG_SZ)
        RegDeleteValueW(key,L"Language");
    BOOL empty=!RegQueryInfoKeyW(key,NULL,NULL,NULL,&keys,NULL,NULL,&values,NULL,NULL,NULL,NULL)
               && !keys && !values;
    RegCloseKey(key);
    if (empty) RegDeleteKeyW(HKCU,path);
}

static BOOL uninstall(void) {
    if (!stopApp()) return FALSE;
    for (int i=0;i<40 && !missing(app);i++) {
        if (DeleteFileW(app)) break;
        Sleep(100);
    }
    if (!missing(app)) return FALSE;
    if (!missing(link) && shortcut(FALSE) && !DeleteFileW(link)) return FALSE;
    if (!finishCleanup() || !unregisterApp()) return FALSE;
    clearPreferences();
    RemoveDirectoryW(dir);
    return TRUE;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE prev,LPWSTR args,int show) {
    (void)prev; (void)args; (void)show;
    int argc=0;
    LPWSTR *argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if (!argv) return 1;
    for (int i=1;i<argc;i++) {
        if (!_wcsicmp(argv[i],L"/uninstall")) removing=TRUE;
        else if (!_wcsicmp(argv[i],L"/silent")) silent=TRUE;
        else { LocalFree(argv); return 1; }
    }
    LocalFree(argv);
    loadLanguage();
    if (!silent && DialogBoxW(instance,MAKEINTRESOURCEW(210),NULL,confirm)!=IDOK) return 2;

    HANDLE lock=CreateMutexW(NULL,FALSE,L"Local\\K55Ljus.Setup.1");
    BOOL ok=FALSE;
    if (lock && GetLastError()!=ERROR_ALREADY_EXISTS && paths() &&
        SUCCEEDED(CoInitializeEx(NULL,COINIT_APARTMENTTHREADED))) {
        int state=regState(UNINST,L"UninstallString",unCmd);
        if (state>=0 && (!removing || state==1) &&
            (missing(dir) || !(GetFileAttributesW(dir)&FILE_ATTRIBUTE_REPARSE_POINT)) &&
            (missing(app) || (state==1 && ownedFile(app,L"K55Ljus.exe"))) &&
            (missing(setup) || (state==1 && ownedFile(setup,L"K55Setup.exe"))))
            ok=removing ? uninstall() : install(state==1);
        CoUninitialize();
    }
    if (lock) CloseHandle(lock);
    if (!silent) MessageBoxW(NULL,ok ? (removing ? ui->removed : ui->done) : ui->error,
        NAME,ok ? MB_ICONINFORMATION : MB_ICONERROR);
    return ok ? 0 : 1;
}
