// A 32-bit top-down DIB section with its own memory DC: every window draws into one and shows it
// with a single BitBlt. Works without a window too, which the picture harness relies on.
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdint>

struct Surface
{
    HDC dc = nullptr;
    HBITMAP bmp = nullptr, old = nullptr;
    uint32_t* px = nullptr;
    int w = 0, h = 0;

    bool Ensure(int width, int height)
    {
        if (width < 1) width = 1;
        if (height < 1) height = 1;
        if (dc && width == w && height == h) return true;
        Release();
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = width;
        bi.bmiHeader.biHeight = -height;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        dc = CreateCompatibleDC(nullptr);
        bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!dc || !bmp) { Release(); return false; }
        old = HBITMAP(SelectObject(dc, bmp));
        px = static_cast<uint32_t*>(bits);
        w = width;
        h = height;
        return true;
    }

    void Release()
    {
        if (dc && old) SelectObject(dc, old);
        if (bmp) DeleteObject(bmp);
        if (dc) DeleteDC(dc);
        dc = nullptr;
        bmp = old = nullptr;
        px = nullptr;
        w = h = 0;
    }

    static uint32_t Pack(uint8_t r, uint8_t g, uint8_t b) { return uint32_t(r) << 16 | uint32_t(g) << 8 | b; }

    // Direct pixel fill; GDI is flushed first so the two never interleave out of order.
    void FillRect(int x0, int y0, int x1, int y1, uint32_t c)
    {
        GdiFlush();
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > w) x1 = w;
        if (y1 > h) y1 = h;
        for (int y = y0; y < y1; ++y)
        {
            uint32_t* row = px + size_t(y) * size_t(w);
            for (int x = x0; x < x1; ++x) row[x] = c;
        }
    }

    ~Surface() { Release(); }
};
