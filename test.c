// Offline tests. Compile this file by itself to test the private packet writer.
#ifdef NDEBUG
#error Tests require assertions.
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "k55.c"

static void checkPaths(void) {
    static const WCHAR *const accepted[] = {
        L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_01#8&abcdef&0&0000#{4d1e55b2-f16f-11cf-88cb-001111000030}",
        L"\\\\?\\hid#vid_1b1c&pid_1ba4&mi_01#instance",
        L"\\\\?\\Hid#Vid_1b1C&Pid_1Ba4&Mi_01#instance"
    };
    static const WCHAR *const rejected[] = {
        NULL, L"", L"\\\\?\\HID#VID_1B1C&PID_1BA4",
        L"\\\\?\\HID#VID_048D&PID_C975&MI_01#instance", // Built-in keyboard
        L"\\\\?\\HID#VID_048D&PID_C102&COL02#instance",
        L"\\\\?\\HID#VID_1B1C&PID_1BA1&MI_01#instance", // PRO XT
        L"\\\\?\\HID#VID_1B1D&PID_1BA4&MI_01#instance",
        L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_00&COL01#instance",
        L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_00#instance",
        L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_02#instance",
        L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_01&COL01#instance",
        L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_010#instance",
        L"\\\\?\\HID#VID_1B1C&PID_1BA4&MI_01",
        L"\\\\?\\USB#VID_1B1C&PID_1BA4&MI_01#instance",
        L"prefix\\\\?\\HID#VID_1B1C&PID_1BA4&MI_01#instance"
    };
    for (size_t i = 0; i < ARRAYSIZE(accepted); ++i) assert(k55Path(accepted[i]));
    for (size_t i = 0; i < ARRAYSIZE(rejected); ++i) assert(!k55Path(rejected[i]));
}

static void checkColors(void) {
    // COLORREF stores red in the low byte. Specify expected channels separately.
    static const struct { COLORREF color; BYTE r, g, b; } cases[] = {
        {0x0000ff, 255, 0, 0}, {0x00ff00, 0, 255, 0}, {0xff0000, 0, 0, 255},
        {0x9a4712, 0x12, 0x47, 0x9a}, {0xffffff, 255, 255, 255}, {0, 0, 0, 0}
    };
    // Reuse the same report so that turning off must clear earlier colors.
    BYTE packet[65] = {0, 8, 6, 1, 18};
    for (size_t i = 0; i < ARRAYSIZE(cases); ++i) {
        BYTE expected[65] = {0, 8, 6, 1, 18};
        memset(expected + 9,  cases[i].r, 5);
        memset(expected + 15, cases[i].g, 5);
        memset(expected + 21, cases[i].b, 5);
        packColor(packet, cases[i].color);
        // Includes the header, three dark indicator slots and 39 padding bytes.
        assert(memcmp(packet, expected, sizeof(packet)) == 0);
    }

    // Nonzero guard bytes expose accidental writes that zero padding would hide.
    BYTE guard[67];
    memset(guard, 0xa5, sizeof(guard));
    packColor(guard + 1, RGB(1, 2, 3));
    assert(guard[0] == 0xa5 && guard[66] == 0xa5);
    for (int i = 0; i < 65; ++i) {
        if (i < 8 || i >= 26 || (i - 8) % 6 == 0) assert(guard[1+i] == 0xa5);
    }
}

int main(void) {
    checkPaths();
    checkColors();
    puts("K55 offline tests passed: HID paths, RGB planes, indicator slots and report boundaries.");
    return 0;
}
