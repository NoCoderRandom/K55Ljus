#pragma once

#define PICK_DIALOG 420
#define PICK_PREVIEW 421
#define PICK_HEX 422
#define PICK_LABEL 430
#define PICK_SLIDER 440
#define PICK_NUMBER 450

#ifndef RC_INVOKED
#include <windows.h>
BOOL pickColor(HWND owner, COLORREF *color, const WCHAR *title,
               const WCHAR *red, const WCHAR *green, const WCHAR *blue,
               const WCHAR *cancel);
#endif
