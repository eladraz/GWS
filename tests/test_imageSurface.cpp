/*
 * Copyright (c) 2000-2026, Elad Raz. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE
 */

/*
 * test_imageSurface.cpp
 *
 * Runtime tests of the image-backed top-level windows on the X11 backend.
 * The tests draw known pixels into a cImageSurfaceWindow, present them, and read
 * the window back with XGetImage on a second connection (exact comparison). They
 * need an X server (run under with_xvfb). Only compiled for GWS_BACKEND_X11.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

// Xlib first (see GWS/UnixOS/x11Internal.h)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <string.h>

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/stream/ioStream.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/imageSurface.h"
#include "GWS/exception.h"
#include "Vision/raster/rasterSurface.h"
#include "tests.h"

namespace
{

// Expect the library error 'code' from 'command'
#define TESTS_GWS_THROWS(code, command)                    \
    {                                                      \
        bool thrown_ = false;                              \
        try { command; }                                   \
        catch (cGwsException& e_) {                        \
            thrown_ = (e_.getID() == (uint32)(code));      \
        }                                                  \
        TESTS_ASSERT(thrown_);                             \
    }

// The second connection of the tests (opened by the test object)
Display* g_helper = NULL;

// The window size of the gradient tests
#define GRAD_W  (64)
#define GRAD_H  (48)

// The known pixel at (x, y): 0x00RRGGBB, every channel a different function of x and y
uint32 gradientAt(uint32 x, uint32 y)
{
    return (((x * 4) & 0xFF) << 16) | (((y * 5) & 0xFF) << 8) | ((x + y) & 0xFF);
}

// Draw the gradient into 'raster' (width x height, BGRX)
void drawGradient(cRasterSurface& raster, uint32 width, uint32 height)
{
    for (uint32 y = 0; y < height; y++)
        for (uint32 x = 0; x < width; x++)
            raster.pokePixel((int32)x, (int32)y, gradientAt(x, y));
}

// Remove every queued event (after the pump)
void drain()
{
    while (cGwsLibrary::pumpEvents(false) > 0)
    {
    }
    cGwsLibrary::clearEvents();
}

// Pump until an event of 'type' for the image window arrives; every event read goes to the window
bool pumpImage(cImageSurfaceWindow& image, uint32 type, uint32 timeoutMs)
{
    uint64 start = cGwsLibrary::nowMs();
    for (;;)
    {
        uint64 elapsed = cGwsLibrary::nowMs() - start;
        if (elapsed >= timeoutMs)
            return false;
        cGwsEvent event;
        if (!cGwsLibrary::waitEvent(event, (uint32)(timeoutMs - elapsed)))
            return false;
        image.handleEvent(event);
        if ((event.type == type) && (event.surface == image.getSurface()))
            return true;
    }
}

// The window of the image surface on the server
Window nativeOf(cImageSurfaceWindow& image)
{
    return (Window)cGwsLibrary::getSurfaceNativeHandle(image.getSurface());
}

// Read the window contents (client area, width x height) with XGetImage; pixels as 0x00RRGGBB.
// Returns false if the server gives a format other than 32 bits per pixel.
bool readBack(Window window, uint32 width, uint32 height, cArray<uint32>& out)
{
    XSync(g_helper, False);
    XImage* image = XGetImage(g_helper, window, 0, 0, width, height, AllPlanes, ZPixmap);
    if (image == NULL)
        return false;
    if (image->bits_per_pixel != 32)
    {
        XDestroyImage(image);
        return false;
    }
    out.changeSize(width * height);
    for (uint32 y = 0; y < height; y++)
    {
        const unsigned char* row = (const unsigned char*)image->data + y * image->bytes_per_line;
        for (uint32 x = 0; x < width; x++)
        {
            const unsigned char* p = row + x * 4;
            out[y * width + x] = (uint32)p[0] | ((uint32)p[1] << 8) | ((uint32)p[2] << 16);
        }
    }
    XDestroyImage(image);
    return true;
}

// true if the window shows exactly the gradient on a width x height area
bool showsGradient(Window window, uint32 width, uint32 height)
{
    cArray<uint32> pixels;
    if (!readBack(window, width, height, pixels))
        return false;
    for (uint32 y = 0; y < height; y++)
        for (uint32 x = 0; x < width; x++)
            if (pixels[y * width + x] != (gradientAt(x, y) & 0xFFFFFF))
                return false;
    return true;
}

// Read a property of a window: the raw bytes (format 32 items are longs), the type and format
bool readProperty(Window window, Atom property, Atom type,
                  cArray<unsigned char>& out, Atom& actualType, int& format)
{
    Atom actual = None;
    int fmt = 0;
    unsigned long items = 0;
    unsigned long after = 0;
    unsigned char* data = NULL;
    if (XGetWindowProperty(g_helper, window, property, 0, 4096, False, type,
                           &actual, &fmt, &items, &after, &data) != Success)
    {
        return false;
    }
    unsigned long bytes = (fmt == 32) ? items * sizeof(long) : items * (fmt / 8);
    out.changeSize((uint32)bytes);
    if (bytes > 0)
        memcpy(out.getBuffer(), data, (size_t)bytes);
    if (data != NULL)
        XFree(data);
    actualType = actual;
    format = fmt;
    return true;
}

// true if the bytes of 'out' equal the NUL-free string 'text' of 'length' bytes
bool bytesEqual(const cArray<unsigned char>& out, const char* text, uint32 length)
{
    if (out.getSize() != length)
        return false;
    return memcmp(out.getBuffer(), text, length) == 0;
}

// Create a visible image window of the given size at (100, 100) and wait until it is mapped
void openWindow(cImageSurfaceWindow& image, uint32 width, uint32 height)
{
    cGwsSurfaceParams params;
    params.x = 100;
    params.y = 100;
    params.width = width;
    params.height = height;
    params.flags = GWS_SURFACE_RESIZABLE | GWS_SURFACE_VISIBLE;
    params.title = cString("image-surface");
    image.create(params);
    TESTS_ASSERT(pumpImage(image, GWS_EVENT_EXPOSE, 2000));
    drain();
}

// Life cycle, argument checks and the backing store (no drawing)
class cTestImageLifeCycle
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            cImageSurfaceWindow image;
            TESTS_ASSERT(!image.isCreated());
            TESTS_ASSERT_EQUAL(image.getSurface(), GWS_NO_SURFACE);
            cGwsSurfaceParams zero;
            zero.width = 0;
            zero.height = 10;
            TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, image.create(zero));
            TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, image.getRaster());
            TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, image.presentDirty());

            openWindow(image, 40, 30);
            TESTS_ASSERT(image.isCreated());
            TESTS_ASSERT(cGwsLibrary::isSurface(image.getSurface()));
            TESTS_ASSERT_EQUAL(image.getRaster().getWidth(), (uint32)40);
            TESTS_ASSERT_EQUAL(image.getRaster().getHeight(), (uint32)30);
            TESTS_ASSERT_EQUAL(image.getRaster().getBitsPerPixel(), (uint8)32);
            TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, image.create(zero));

            GwsSurfaceId surface = image.getSurface();
            image.destroy();
            TESTS_ASSERT(!image.isCreated());
            TESTS_ASSERT(!cGwsLibrary::isSurface(surface));
            image.destroy();
        }
        cGwsLibrary::shutdown();
    }
};

// Drawn pixels are presented exactly, and presentDirty sends only the dirty rectangle
class cTestImagePresent
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            cImageSurfaceWindow image;
            openWindow(image, GRAD_W, GRAD_H);
            cRasterSurface& raster = image.getRaster();

            // Every pixel of the gradient, presented as a whole
            drawGradient(raster, GRAD_W, GRAD_H);
            image.present(raster.getBounds());
            TESTS_ASSERT(showsGradient(nativeOf(image), GRAD_W, GRAD_H));
            raster.clearDirty();

            // Known pixels through the dirty tracking: a filled rectangle is the dirty box
            raster.fillRect(cRasterRect(10, 10, 30, 25), 0x00FF0000);
            TESTS_ASSERT(raster.getDirty() == cRasterRect(10, 10, 30, 25));

            // Pixels changed behind the dirty tracking (rowPtr, no markDirty) are not sent
            raster.rowPtr(40)[50 * 4] = 0x55;
            image.presentDirty();
            TESTS_ASSERT(raster.getDirty().isEmpty());
            cArray<uint32> pixels;
            TESTS_ASSERT(readBack(nativeOf(image), GRAD_W, GRAD_H, pixels));
            for (uint32 y = 0; y < GRAD_H; y++)
            {
                for (uint32 x = 0; x < GRAD_W; x++)
                {
                    uint32 expected = gradientAt(x, y) & 0xFFFFFF;
                    if ((x >= 10) && (x < 30) && (y >= 10) && (y < 25))
                        expected = 0xFF0000;
                    TESTS_ASSERT_EQUAL(pixels[y * GRAD_W + x], expected);
                }
            }

            // An explicit rectangle only touches that rectangle (pixel (1,1) was changed)
            raster.pokePixel(1, 1, 0x00ABCDEF);
            raster.pokePixel(2, 2, 0x00123456);
            image.present(cRasterRect(1, 1, 2, 2));
            TESTS_ASSERT(readBack(nativeOf(image), GRAD_W, GRAD_H, pixels));
            TESTS_ASSERT_EQUAL(pixels[1 * GRAD_W + 1], (uint32)0xABCDEF);
            TESTS_ASSERT_EQUAL(pixels[2 * GRAD_W + 2], gradientAt(2, 2) & 0xFFFFFF);
            // A rectangle outside the surface is clipped, an empty one does nothing
            image.present(cRasterRect(GRAD_W, GRAD_H, GRAD_W + 10, GRAD_H + 10));
            image.present(cRasterRect(5, 5, 5, 9));
            TESTS_ASSERT(readBack(nativeOf(image), GRAD_W, GRAD_H, pixels));
            TESTS_ASSERT_EQUAL(pixels[5 * GRAD_W + 5], gradientAt(5, 5) & 0xFFFFFF);
        }
        cGwsLibrary::shutdown();
    }
};

// RESIZE reallocates the backing store, keeps the overlap and queues an EXPOSE
class cTestImageResize
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            cImageSurfaceWindow image;
            openWindow(image, GRAD_W, GRAD_H);
            drawGradient(image.getRaster(), GRAD_W, GRAD_H);
            image.present(image.getRaster().getBounds());

            cGwsLibrary::setSurfaceRect(image.getSurface(), 100, 100, 96, 80);
            TESTS_ASSERT(pumpImage(image, GWS_EVENT_RESIZE, 2000));
            TESTS_ASSERT_EQUAL(image.getRaster().getWidth(), (uint32)96);
            TESTS_ASSERT_EQUAL(image.getRaster().getHeight(), (uint32)80);
            // The overlap keeps its pixels, the new part is black
            TESTS_ASSERT_EQUAL(image.getRaster().getBitsPerPixel(), (uint8)32);
            uint32 kept = 0;
            image.getRaster().peekPixel(63, 47, kept);
            TESTS_ASSERT_EQUAL(kept, gradientAt(63, 47));
            uint32 fresh = 1;
            image.getRaster().peekPixel(80, 60, fresh);
            TESTS_ASSERT_EQUAL(fresh, (uint32)0);

            // The EXPOSE of the new size is queued through the pump
            TESTS_ASSERT(pumpImage(image, GWS_EVENT_EXPOSE, 2000));
            image.present(image.getRaster().getBounds());
            cArray<uint32> pixels;
            TESTS_ASSERT(readBack(nativeOf(image), 96, 80, pixels));
            for (uint32 y = 0; y < 80; y++)
            {
                for (uint32 x = 0; x < 96; x++)
                {
                    uint32 expected = 0;
                    if ((x < GRAD_W) && (y < GRAD_H))
                        expected = gradientAt(x, y) & 0xFFFFFF;
                    TESTS_ASSERT_EQUAL(pixels[y * 96 + x], expected);
                }
            }

            // Shrinking keeps the top-left corner
            cGwsLibrary::setSurfaceRect(image.getSurface(), 100, 100, 20, 10);
            TESTS_ASSERT(pumpImage(image, GWS_EVENT_RESIZE, 2000));
            TESTS_ASSERT_EQUAL(image.getRaster().getWidth(), (uint32)20);
            TESTS_ASSERT_EQUAL(image.getRaster().getHeight(), (uint32)10);
            image.getRaster().peekPixel(19, 9, kept);
            TESTS_ASSERT_EQUAL(kept, gradientAt(19, 9));
        }
        cGwsLibrary::shutdown();
    }
};

// The caption: UTF-8 in _NET_WM_NAME, Latin-1 (? for the rest) in WM_NAME
class cTestImageTitle
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            cImageSurfaceWindow image;
            openWindow(image, 20, 20);
            // G r u-umlaut n space check-mark (U+2713)
            character text[] = { 'G', 'r', (character)0xFC, 'n', ' ', (character)0x2713, 0 };
            image.setTitle(cString(text));

            Atom actual = None;
            int format = 0;
            cArray<unsigned char> bytes;
            Atom netName = XInternAtom(g_helper, "_NET_WM_NAME", False);
            Atom utf8 = XInternAtom(g_helper, "UTF8_STRING", False);
            TESTS_ASSERT(readProperty(nativeOf(image), netName, utf8, bytes, actual, format));
            TESTS_ASSERT_EQUAL(actual, utf8);
            TESTS_ASSERT_EQUAL(format, 8);
            TESTS_ASSERT(bytesEqual(bytes, "Gr\xC3\xBCn \xE2\x9C\x93", 9));

            TESTS_ASSERT(readProperty(nativeOf(image), XA_WM_NAME, XA_STRING, bytes, actual, format));
            TESTS_ASSERT_EQUAL(actual, XA_STRING);
            TESTS_ASSERT(bytesEqual(bytes, "Gr\xFCn ?", 6));

            // A plain ASCII caption is the same in both properties
            image.setTitle(cString("Hello"));
            TESTS_ASSERT(readProperty(nativeOf(image), netName, utf8, bytes, actual, format));
            TESTS_ASSERT(bytesEqual(bytes, "Hello", 5));
            TESTS_ASSERT(readProperty(nativeOf(image), XA_WM_NAME, XA_STRING, bytes, actual, format));
            TESTS_ASSERT(bytesEqual(bytes, "Hello", 5));
        }
        cGwsLibrary::shutdown();
    }
};

// The size limits of WM_NORMAL_HINTS, and the icon of _NET_WM_ICON
class cTestImageHintsAndIcon
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            cImageSurfaceWindow image;
            openWindow(image, 64, 48);
            Window window = nativeOf(image);

            image.setSizeLimits(32, 24, 200, 150);
            XSizeHints hints;
            long supplied = 0;
            TESTS_ASSERT(XGetWMNormalHints(g_helper, window, &hints, &supplied));
            TESTS_ASSERT((hints.flags & PMinSize) != 0);
            TESTS_ASSERT((hints.flags & PMaxSize) != 0);
            TESTS_ASSERT_EQUAL(hints.min_width, 32);
            TESTS_ASSERT_EQUAL(hints.min_height, 24);
            TESTS_ASSERT_EQUAL(hints.max_width, 200);
            TESTS_ASSERT_EQUAL(hints.max_height, 150);

            // Zero removes both limits
            image.setSizeLimits(0, 0, 0, 0);
            TESTS_ASSERT(XGetWMNormalHints(g_helper, window, &hints, &supplied));
            TESTS_ASSERT((hints.flags & (PMinSize | PMaxSize)) == 0);

            // A 4x3 raster icon: every pixel as 0xFFRRGGBB
            cRasterSurface icon;
            icon.createOwned(4, 3, cRasterFormat::makeBgrx32(), false, 4);
            for (uint32 y = 0; y < 3; y++)
                for (uint32 x = 0; x < 4; x++)
                    icon.pokePixel((int32)x, (int32)y, (x << 16) | (y << 8) | 0x40);
            image.setIcon(icon);

            Atom iconAtom = XInternAtom(g_helper, "_NET_WM_ICON", False);
            cArray<unsigned char> bytes;
            Atom actual = None;
            int format = 0;
            TESTS_ASSERT(readProperty(window, iconAtom, XA_CARDINAL, bytes, actual, format));
            TESTS_ASSERT_EQUAL(format, 32);
            TESTS_ASSERT_EQUAL(bytes.getSize(), (uint32)((2 + 12) * sizeof(long)));
            const long* items = (const long*)bytes.getBuffer();
            TESTS_ASSERT_EQUAL(items[0], 4L);
            TESTS_ASSERT_EQUAL(items[1], 3L);
            for (uint32 y = 0; y < 3; y++)
                for (uint32 x = 0; x < 4; x++)
                    TESTS_ASSERT_EQUAL((uint32)items[2 + y * 4 + x],
                                       0xFF000000u | (x << 16) | (y << 8) | 0x40u);
        }
        cGwsLibrary::shutdown();
    }
};

class cTestImageSurface : public cTestObject
{
public:
    virtual void test()
    {
        g_helper = XOpenDisplay(NULL);
        if (g_helper == NULL)
        {
            cout << "SKIP: test_imageSurface: no X display" << endl;
            return;
        }

        cTestImageLifeCycle lifeCycle;
        lifeCycle.run();
        cTestImagePresent present;
        present.run();
        cTestImageResize resize;
        resize.run();
        cTestImageTitle title;
        title.run();
        cTestImageHintsAndIcon hintsAndIcon;
        hintsAndIcon.run();

        XCloseDisplay(g_helper);
        g_helper = NULL;
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};

} // namespace

// Instance test object
cTestImageSurface g_globalTestImageSurface;
