#include "k55.h"
#include <cfgmgr32.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <stdlib.h>
#include <wchar.h>
#ifdef TRACE_USB
#include <stdio.h>
#endif

// Only the K55 RGB PRO vendor control collection. No keyboard input interface.
BOOL k55Path(const WCHAR *path) {
    static const WCHAR prefix[] = L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_01#";
    return path && !_wcsnicmp(path, prefix, ARRAYSIZE(prefix)-1);
}

static BOOL validControl(HANDLE h) {
    HIDD_ATTRIBUTES a = {.Size = sizeof(a)};
    PHIDP_PREPARSED_DATA pp;
    HIDP_CAPS caps;
    if (!HidD_GetAttributes(h, &a) || a.VendorID != 0x1b1c ||
        a.ProductID != 0x1ba4 || !HidD_GetPreparsedData(h,&pp)) return FALSE;
    BOOL ok = HidP_GetCaps(pp, &caps)==HIDP_STATUS_SUCCESS &&
              caps.UsagePage==0xff42 && caps.Usage==1 &&
              caps.InputReportByteLength==65 && caps.OutputReportByteLength==65;
    HidD_FreePreparsedData(pp);
    return ok;
}

K55Result k55Connect(K55 *k) {
    *k = (K55){0};
    GUID hid;
    HidD_GetHidGuid(&hid);
    ULONG n = 0;
    const ULONG flags = CM_GET_DEVICE_INTERFACE_LIST_PRESENT;
    if (CM_Get_Device_Interface_List_SizeW(&n,&hid,NULL,flags)!=CR_SUCCESS || !n)
        return K55_IO;
    WCHAR *list = calloc(n+1, sizeof(WCHAR));
    if (!list) return K55_IO;
    K55Result result = K55_UNPLUGGED;
    if (CM_Get_Device_Interface_ListW(&hid,NULL,list,n,flags)==CR_SUCCESS) {
        for (const WCHAR *p=list; *p; p+=wcslen(p)+1) {
            if (!k55Path(p)) continue;
            HANDLE h = CreateFileW(p,GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE,NULL,OPEN_EXISTING,
                FILE_FLAG_OVERLAPPED,NULL);
            if (h == INVALID_HANDLE_VALUE) { result = K55_BUSY; continue; }
            if (!validControl(h)) { CloseHandle(h); continue; }
            k->event = CreateEventW(NULL,TRUE,FALSE,NULL);
            if (!k->event) { CloseHandle(h); result = K55_IO; break; }
            k->device = h;
            result = K55_READY;
            break;
        }
    } else result = K55_IO;
    free(list);
    return result;
}

static BOOL transfer(K55 *k, BOOL write, BYTE *buf) {
    OVERLAPPED ov = {.hEvent = k->event};
    DWORD done = 0;
    ResetEvent(k->event);
    BOOL ok = write ? WriteFile(k->device,buf,65,&done,&ov)
                    : ReadFile(k->device,buf,65,&done,&ov);
    if (!ok) {
        if (GetLastError()!=ERROR_IO_PENDING) return FALSE;
        if (WaitForSingleObject(k->event,350)!=WAIT_OBJECT_0) {
            CancelIoEx(k->device,&ov);
            GetOverlappedResult(k->device,&ov,&done,TRUE);
            return FALSE;
        }
        if (!GetOverlappedResult(k->device,&ov,&done,FALSE)) return FALSE;
    }
    return done==65;
}

// Bragi command/reply. Byte zero is the HID report ID on Windows.
static int exchange(K55 *k, BYTE packet[65], int *value) {
    BYTE reply[65] = {0};
    if (!k->device) return -1;
    HidD_FlushQueue(k->device);
#ifdef TRACE_USB
    printf("TX ");
    for (int i=0; i<(packet[2]==6 ? 26:7); ++i) printf("%02X ",packet[i]);
    printf("\n");
#endif
    if (!transfer(k,TRUE,packet)) return -1;
    for (int attempt=0; attempt<3; ++attempt) {
        if (!transfer(k,FALSE,reply)) return -1;
#ifdef TRACE_USB
        printf("RX ");
        for (int i=0;i<10;++i) printf("%02X ",reply[i]);
        printf("\n");
#endif
        // The wired K55 (firmware 1.02) answers with address 0 instead of 8.
        if (reply[0]!=0 || (reply[1]!=0 && reply[1]!=8) || reply[2]!=packet[2]) continue;
        if (value) *value = reply[4] | (reply[5]<<8);
        return reply[3];
    }
    return -1;
}

static int get(K55 *k, BYTE prop, int *out) {
    return exchange(k,(BYTE[65]){0,8,2,prop},out);
}
static int set(K55 *k, BYTE prop, int value) {
    return exchange(k,(BYTE[65]){0,8,1,prop,0,(BYTE)value,(BYTE)(value>>8)},NULL);
}

static K55Result fullBrightness(K55 *k) {
    int actual = -1;
    BYTE prop = 0x02;
    int top = 1000;
    int rc = get(k,prop,&actual);
    if (rc>0) {
        prop = 0x44;
        // The K55 RGB PRO has indices 0,1,2,3,4,5 for 0,20,...,100 percent.
        top = 5;
        rc = get(k,prop,&actual);
    }
    if (rc<0) return K55_IO;
    if (rc>0) return K55_NO_LEVEL;
    k->levelProperty = prop;
    k->maxLevel = top;
    if (actual!=top) {
        if (set(k,prop,top)!=0) return K55_LEVEL;
        if (get(k,prop,&actual)!=0) return K55_LEVEL;
    }
    k->level = actual;
    return actual==top ? K55_READY : K55_LEVEL;
}

static void packColor(BYTE *packet, COLORREF color) {
    // Each plane contains one lock indicator followed by the five lighting zones.
    // Leave the indicator dark. Never synthesize a Windows-lock keypress.
    for (int z=1; z<=5; ++z) {
        packet[8+z]  = GetRValue(color);
        packet[14+z] = GetGValue(color);
        packet[20+z] = GetBValue(color);
    }
}

K55Result k55Apply(K55 *k, COLORREF color) {
    if (!k->device) return K55_UNPLUGGED;
    if (!k->software) {
        if (set(k,3,2)!=0) return K55_MODE;
        k->software=TRUE;
    }
    BYTE open[65]  = {0,8,0x0d,1,1};
    BYTE close[65] = {0,8,5,1,1};
    BYTE light[65] = {0,8,6,1,18,0,0,0};
    packColor(light,color);
    int rc = exchange(k,open,NULL);
    if (rc==3) { // Leftover resource after an interrupted session.
        if (exchange(k,close,NULL)!=0) return K55_LIGHT;
        rc = exchange(k,open,NULL);
    }
    if (rc!=0) return K55_LIGHT;
    rc = exchange(k,light,NULL);
    int closed = exchange(k,close,NULL);
    if (rc || closed) return K55_LIGHT;
    return fullBrightness(k);
}

BOOL k55Pulse(K55 *k) {
    int mode=0;
    return k->software && exchange(k,(BYTE[65]){0,8,0x12},NULL)==0 &&
           get(k,3,&mode)==0 && mode==2;
}
void k55Release(K55 *k, BOOL hardware) {
    if (k->device && k->software && hardware) set(k,3,1);
    if (k->device) CloseHandle(k->device);
    if (k->event) CloseHandle(k->event);
    *k=(K55){0};
}
