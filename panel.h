#pragma once
#include "k55.h"
#define SWATCH_BASE 120
#define SWATCH_COUNT 8
#define CUSTOM_BUTTON 140
#define POWER_BUTTON 141
#define LANGUAGE_BUTTON 142
#define FIRST_COLOR RGB(255,0,0)
extern const COLORREF palette[SWATCH_COUNT];
void panelOpen(HWND w);
void panelUpdate(HWND w, COLORREF color, K55Result result);
void panelPaint(HWND w);
void panelButton(const DRAWITEMSTRUCT *item);
void panelFree(void);
const WCHAR *colorName(COLORREF color, WCHAR hex[16]);
const WCHAR *statusText(K55Result result);
