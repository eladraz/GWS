/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * x11_pixmap.cpp
 *
 * X11 (Xlib core protocol) implementation of the pixmap conversion and of
 * the PixmapImplementation storage.
 *
 * The cImage is converted into a top-down buffer (PixmapImplementation::
 * m_pixels, 4 bytes per pixel in B,G,R,X order, alpha ignored). The server
 * side X Pixmap is created lazily on the first draw: the buffer is converted
 * into a ZPixmap XImage built for the default visual and depth, and sent
 * with XPutImage. Pixel values come from the visual masks, and the byte
 * order is taken from the server, so nothing assumes little endian.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/assert.h"
#include "xStl/data/sarray.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/rect.h"
#include "Vision/image/image.h"
#include "GWS/pixmapOs.h"
#include "GWS/hpixmap.h"

////////////////////////////////////////////////////////////////////////////
// Private helpers

/*
 * Finds the server image format of 'depth' (bits per pixel and scanline pad).
 * Only 8, 16, 24 and 32 bits per pixel are supported.
 */
static void x11GetImageFormat(Display* display,
                              int depth,
                              int& bitsPerPixel,
                              int& scanlinePad)
{
    bitsPerPixel = 0;
    scanlinePad  = 32;

    int count = 0;
    XPixmapFormatValues* formats = XListPixmapFormats(display, &count);
    if (formats != NULL)
    {
        for (int i = 0; i < count; i++)
        {
            if (formats[i].depth == depth)
            {
                bitsPerPixel = formats[i].bits_per_pixel;
                scanlinePad  = formats[i].scanline_pad;
                break;
            }
        }
        XFree(formats);
    }
    CHECK_MSG((bitsPerPixel == 8) || (bitsPerPixel == 16) ||
              (bitsPerPixel == 24) || (bitsPerPixel == 32),
              "X11Pixmap: Unsupported server pixel size");
}

/*
 * Number of bytes of one scanline of an XImage 'width' pixels wide.
 */
static uint32 x11BytesPerLine(uint32 width, int bitsPerPixel, int scanlinePad)
{
    uint32 bits   = width * (uint32)bitsPerPixel;
    uint32 padded = ((bits + scanlinePad - 1) / scanlinePad) * scanlinePad;
    return padded / 8;
}

/*
 * Writes 'pixel' into 'dst' with 'bytes' bytes, in the byte order of the
 * server (most significant byte first when 'msbFirst' is true).
 */
static void x11PutPixel(uint8* dst,
                        int bitsPerPixel,
                        bool msbFirst,
                        unsigned long pixel)
{
    int bytes = bitsPerPixel / 8;
    for (int i = 0; i < bytes; i++)
    {
        int shift = msbFirst ? (bytes - 1 - i) * 8 : i * 8;
        dst[i] = (uint8)((pixel >> shift) & 0xFF);
    }
}

/*
 * Fills 'data' (dstWidth x dstHeight pixels, 'bytesPerLine' bytes per line)
 * from the pixmap with nearest-neighbor sampling. When the sizes are equal
 * this is a plain copy.
 */
static void x11ConvertPixels(const PixmapImplementation* impl,
                             uint8* data,
                             uint32 bytesPerLine,
                             uint32 dstWidth,
                             uint32 dstHeight,
                             int bitsPerPixel,
                             bool msbFirst)
{
    const cX11PixelPacker packer;
    const uint8* src = impl->m_pixels.getBuffer();

    for (uint32 dy = 0; dy < dstHeight; dy++)
    {
        uint32 sy = (uint32)(((uint64)dy * impl->m_height) / dstHeight);
        const uint8* srcLine = src + (uint64)sy * impl->m_width * 4;
        uint8* dstLine = data + (uint64)dy * bytesPerLine;

        for (uint32 dx = 0; dx < dstWidth; dx++)
        {
            uint32 sx = (uint32)(((uint64)dx * impl->m_width) / dstWidth);
            const uint8* s = srcLine + sx * 4;   // B,G,R,X

            unsigned long pixel = packer.pack(s[2], s[1], s[0]);
            x11PutPixel(dstLine + dx * (bitsPerPixel / 8),
                        bitsPerPixel, msbFirst, pixel);
        }
    }
}

/*
 * Creates a ZPixmap XImage of the default visual over 'data'. The caller must
 * detach the data (image->data = NULL) before XDestroyImage().
 */
static XImage* x11CreateImage(cX11Display& display,
                              uint32 width,
                              uint32 height,
                              int scanlinePad,
                              uint32 bytesPerLine,
                              uint8* data)
{
    return XCreateImage(display.m_display, display.m_visual,
                        (unsigned int)display.m_depth, ZPixmap, 0,
                        (char*)data, width, height, scanlinePad,
                        (int)bytesPerLine);
}

/*
 * Destroys an XImage whose data is owned by the caller.
 */
static void x11DestroyImage(XImage* image)
{
    image->data = NULL;
    XDestroyImage(image);
}

////////////////////////////////////////////////////////////////////////////
// PixmapImplementation

PixmapImplementation::PixmapImplementation() :
    m_width(0),
    m_height(0),
    m_xPixmap(0)
{
}

PixmapImplementation::~PixmapImplementation()
{
    // A non-zero XID means the display is open
    if (m_xPixmap != 0)
        XFreePixmap(x11GetDisplay().m_display, (Pixmap)m_xPixmap);
    m_xPixmap = 0;
}

////////////////////////////////////////////////////////////////////////////
// cPixmapOs

void cPixmapOs::init(const cDisplay& display,
                     const cImage& image,
                     PIXMAP& id)
{
    id = cSmartPtr<PixmapImplementation>(new PixmapImplementation());
    PixmapImplementation* impl = id.getPointer();

    impl->m_width  = image.imageWidth;
    impl->m_height = image.imageHeight;

    // Empty image: nothing to convert
    if ((impl->m_width == 0) || (impl->m_height == 0))
        return;

    CHECK_MSG(image.imageCompression == GwsImageSpec::ImageCompressionNone,
              "X11Pixmap: Compressed images are not supported");
    CHECK_MSG((image.imageBitsPerPixel == 1) ||
              (image.imageBitsPerPixel == 2) ||
              (image.imageBitsPerPixel == 4) ||
              (image.imageBitsPerPixel == 8) ||
              (image.imageBitsPerPixel == 16) ||
              (image.imageBitsPerPixel == 24) ||
              (image.imageBitsPerPixel == 32),
              "X11Pixmap: Unsupported image depth");
    CHECK_MSG((uint64)image.imageBytePerLine * image.imageHeight <=
              image.imageBits.getSize(),
              "X11Pixmap: Image buffer is too small");

    const uint32 width  = image.imageWidth;
    const uint32 height = image.imageHeight;
    const uint32 bpp    = image.imageBitsPerPixel;
    const color* palette = image.imagePalette.getBuffer();
    const uint32 paletteSize = image.imagePalette.getSize();

    // Convert into top-down B,G,R,X rows. getLine() returns the logical rows
    // (row 0 is the top), so 'imageDirection' is handled by the image class.
    impl->m_pixels.changeSize(width * height * 4);
    uint8* dst = impl->m_pixels.getBuffer();

    for (uint32 y = 0; y < height; y++)
    {
        const uint8* line = image.getLine(y);

        for (uint32 x = 0; x < width; x++)
        {
            color rgba = { 0, 0, 0, 0 };
            switch (bpp)
            {
            case 8:
                // Palette index, black when the index is out of range
                if (line[x] < paletteSize)
                    rgba = palette[line[x]];
                break;
            case 24:
                // Stored as B,G,R
                rgba.blue  = line[x * 3 + 0];
                rgba.green = line[x * 3 + 1];
                rgba.red   = line[x * 3 + 2];
                break;
            case 32:
                // Stored as B,G,R,A (alpha is ignored, the pixmap is opaque)
                rgba.blue  = line[x * 4 + 0];
                rgba.green = line[x * 4 + 1];
                rgba.red   = line[x * 4 + 2];
                break;
            default:
                // 1, 2, 4 and 16 bpp: the generic translation (palette or masks)
                image.getPixel(x, y, rgba);
                break;
            }

            dst[0] = rgba.blue;
            dst[1] = rgba.green;
            dst[2] = rgba.red;
            dst[3] = 0;
            dst += 4;
        }
    }
}

////////////////////////////////////////////////////////////////////////////
// Server-side pixmap

void x11PixmapEnsureServer(PixmapImplementation* impl)
{
    if ((impl->m_xPixmap != 0) || (impl->m_width == 0) || (impl->m_height == 0))
        return;

    cX11Display& display = x11GetDisplay();
    int bitsPerPixel = 0;
    int scanlinePad  = 0;
    x11GetImageFormat(display.m_display, display.m_depth,
                      bitsPerPixel, scanlinePad);
    const bool msbFirst = (ImageByteOrder(display.m_display) == MSBFirst);
    const uint32 bytesPerLine = x11BytesPerLine(impl->m_width, bitsPerPixel,
                                                scanlinePad);

    cBuffer data;
    data.changeSize(bytesPerLine * impl->m_height);
    x11ConvertPixels(impl, data.getBuffer(), bytesPerLine,
                     impl->m_width, impl->m_height, bitsPerPixel, msbFirst);

    Pixmap pixmap = XCreatePixmap(display.m_display, display.m_root,
                                  impl->m_width, impl->m_height,
                                  (unsigned int)display.m_depth);
    CHECK_MSG(pixmap != None, "X11Pixmap: Cannot create the server pixmap");

    XImage* image = x11CreateImage(display, impl->m_width, impl->m_height,
                                   scanlinePad, bytesPerLine,
                                   data.getBuffer());
    GC gc = XCreateGC(display.m_display, pixmap, 0, NULL);
    XPutImage(display.m_display, pixmap, gc, image, 0, 0, 0, 0,
              impl->m_width, impl->m_height);
    XFreeGC(display.m_display, gc);
    x11DestroyImage(image);

    impl->m_xPixmap = pixmap;
}

void x11PixmapCopy(PixmapImplementation* impl,
                   Drawable drawable,
                   GC gc,
                   gint x,
                   gint y)
{
    x11PixmapEnsureServer(impl);
    if (impl->m_xPixmap == 0)
        return;

    XCopyArea(x11GetDisplay().m_display, (Pixmap)impl->m_xPixmap, drawable,
              gc, 0, 0, impl->m_width, impl->m_height, x, y);
}

void x11PixmapCopyScaled(PixmapImplementation* impl,
                         Drawable drawable,
                         GC gc,
                         const cRect& region)
{
    const guint width  = region.getWidth();
    const guint height = region.getHeight();
    if ((width == 0) || (height == 0) ||
        (impl->m_width == 0) || (impl->m_height == 0))
        return;

    cX11Display& display = x11GetDisplay();
    int bitsPerPixel = 0;
    int scanlinePad  = 0;
    x11GetImageFormat(display.m_display, display.m_depth,
                      bitsPerPixel, scanlinePad);
    const bool msbFirst = (ImageByteOrder(display.m_display) == MSBFirst);
    const uint32 bytesPerLine = x11BytesPerLine(width, bitsPerPixel,
                                                scanlinePad);

    cBuffer data;
    data.changeSize(bytesPerLine * height);
    x11ConvertPixels(impl, data.getBuffer(), bytesPerLine,
                     width, height, bitsPerPixel, msbFirst);

    XImage* image = x11CreateImage(display, width, height, scanlinePad,
                                   bytesPerLine, data.getBuffer());
    XPutImage(display.m_display, drawable, gc, image, 0, 0,
              region.getUpperLeftX(), region.getUpperLeftY(), width, height);
    x11DestroyImage(image);
}
