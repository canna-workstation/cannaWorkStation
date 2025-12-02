#include <windows.h>

#include "theme.h"

static HBITMAP CreateMaskBitmap(int w, int h, bool opaque) {
    // Create a 1bpp mask: black (0) = opaque, white (1) = transparent
    // We want fully opaque icon, so fill with 0s when opaque == true
    const int strideBits = ((w + 31) / 32) * 32;
    const int strideBytes = strideBits / 8;
    const int sizeBytes = strideBytes * h;
    BYTE* bits = (BYTE*)GlobalAlloc(GMEM_ZEROINIT, sizeBytes);
    if (!bits) return NULL;
    if (!opaque) {
        // set all to 1s = transparent (rarely used here)
        memset(bits, 0xFF, sizeBytes);
    }
    HBITMAP mask = CreateBitmap(w, h, 1, 1, bits);
    GlobalFree(bits);
    return mask;
}

HICON CreateSolidIcon(COLORREF rgb, int size) {
    int w = size > 0 ? size : 32;
    int h = w;
    HDC hdc = GetDC(NULL);
    if (!hdc) return NULL;
    HDC memdc = CreateCompatibleDC(hdc);
    if (!memdc) { ReleaseDC(NULL, hdc); return NULL; }

    HBITMAP colorBmp = CreateCompatibleBitmap(hdc, w, h);
    if (!colorBmp) { DeleteDC(memdc); ReleaseDC(NULL, hdc); return NULL; }
    HGDIOBJ old = SelectObject(memdc, colorBmp);

    HBRUSH brush = CreateSolidBrush(rgb);
    RECT rc = {0,0,w,h};
    FillRect(memdc, &rc, brush);
    DeleteObject(brush);

    // Optional: draw a simple white border
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(255,255,255));
    HGDIOBJ oldPen = SelectObject(memdc, pen);
    MoveToEx(memdc, 0,0, NULL); LineTo(memdc, w-1, 0);
    LineTo(memdc, w-1, h-1); LineTo(memdc, 0, h-1); LineTo(memdc, 0, 0);
    SelectObject(memdc, oldPen);
    DeleteObject(pen);

    SelectObject(memdc, old);

    ICONINFO ii = {};
    ii.fIcon = TRUE;
    ii.hbmColor = colorBmp;
    ii.hbmMask = CreateMaskBitmap(w, h, true);
    HICON icon = CreateIconIndirect(&ii);

    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    if (colorBmp) DeleteObject(colorBmp);
    DeleteDC(memdc);
    ReleaseDC(NULL, hdc);
    return icon;
}

HFONT GetUIFont() {
    static HFONT s_font = NULL;
    if (s_font) return s_font;
    // 9pt Arial -> height in logical units (approx -12 for 96 DPI)
    s_font = CreateFontA(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                        ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial");
    return s_font;
}
