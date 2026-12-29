#pragma once
#include <windows.h>

typedef enum {
    K55_READY, K55_UNPLUGGED, K55_BUSY, K55_IO, K55_MODE, K55_LIGHT,
    K55_LEVEL, K55_NO_LEVEL, K55_ICUE
} K55Result;

typedef struct {
    HANDLE device;
    HANDLE event;
    BOOL software;
    BYTE levelProperty;
    int level;
    int maxLevel;
} K55;

K55Result k55Connect(K55 *k);
K55Result k55Apply(K55 *k, COLORREF color);
BOOL k55Pulse(K55 *k);
void k55Release(K55 *k, BOOL hardware);
BOOL k55Path(const WCHAR *path);
