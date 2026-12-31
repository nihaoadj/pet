#pragma once
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <memory>

// UpdateLayeredWindow expects top-down, premultiplied BGRA pixels.
// Keep the GDI handles for the lifetime of a given physical size.
class Layer {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ original = nullptr;
    unsigned* bits = nullptr;
    std::unique_ptr<Gdiplus::Bitmap> image;
    int width=0, height=0;

protected:

    void reset() {
        image.reset();
        if (original) SelectObject(dc, original);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        dc = nullptr;
        bits = nullptr;
        original = nullptr;
        bitmap = nullptr;
        width=height=0;
    }

    bool resize(int w,int h) {
        if (width==w && height==h && image) return true;
        if (w<=0 || h<=0) return false;
        reset();
        dc=CreateCompatibleDC(nullptr);
        if (!dc) return false;
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        void* pixels = nullptr;
        bitmap = CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
        if (!bitmap || !pixels) return false;
        bits = static_cast<unsigned*>(pixels);
        original = SelectObject(dc,bitmap);
        if (!original) return false;
        image = std::make_unique<Gdiplus::Bitmap>(w,h,w*4,PixelFormat32bppPARGB,
                                                 static_cast<BYTE*>(pixels));
        if (image->GetLastStatus() != Gdiplus::Ok) return false;
        width=w; height=h;
        return true;
    }

    Gdiplus::Bitmap* buffer() const { return image.get(); }
    unsigned* pixels() const { return bits; }

    bool present(HWND hwnd,POINT pos,BYTE opacity) {
        POINT src{};
        SIZE dims{width,height};
        BLENDFUNCTION blend{AC_SRC_OVER,0,opacity,AC_SRC_ALPHA};
        return UpdateLayeredWindow(hwnd,nullptr,&pos,&dims,dc,&src,0,&blend,ULW_ALPHA) != FALSE;
    }

public:
    ~Layer() { reset(); }
};

