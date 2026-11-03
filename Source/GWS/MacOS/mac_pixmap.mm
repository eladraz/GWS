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

// The first include must be macInternal.h (it includes macSystem.h, which
// loads the Apple SDK before xStl/types.h).
#include "GWS/MacOS/macInternal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * mac_pixmap.mm
 *
 * macOS (CoreGraphics) implementation of the pixmap conversion and of the
 * PixmapImplementation storage.
 *
 * The cImage is converted into a top-down RGBA buffer (PixmapImplementation::
 * m_pixels) and a CGImageRef is created over a copy of that buffer. Alpha
 * is ignored (always opaque) like the Win32 BI_RGB device bitmaps.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/assert.h"
#include "GWS/gwsdef.h"
#include "Vision/image/image.h"
#include "GWS/display.h"
#include "GWS/pixmapOs.h"
#include "GWS/hpixmap.h"

PixmapImplementation::PixmapImplementation() :
    m_width(0),
    m_height(0),
    m_cgImage(NULL)
{
}

PixmapImplementation::~PixmapImplementation()
{
    if (m_cgImage != NULL)
        CGImageRelease((CGImageRef)m_cgImage);
    m_cgImage = NULL;
}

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
              "MacPixmap: Compressed images are not supported");
    CHECK_MSG((image.imageBitsPerPixel == 1) ||
              (image.imageBitsPerPixel == 2) ||
              (image.imageBitsPerPixel == 4) ||
              (image.imageBitsPerPixel == 8) ||
              (image.imageBitsPerPixel == 16) ||
              (image.imageBitsPerPixel == 24) ||
              (image.imageBitsPerPixel == 32),
              "MacPixmap: Unsupported image depth");
    CHECK_MSG((uint64)image.imageBytePerLine * image.imageHeight <=
              image.imageBits.getSize(),
              "MacPixmap: Image buffer is too small");

    const uint32 width  = image.imageWidth;
    const uint32 height = image.imageHeight;
    const uint32 bpp    = image.imageBitsPerPixel;
    const color* palette = image.imagePalette.getBuffer();
    const uint32 paletteSize = image.imagePalette.getSize();

    // Convert into top-down R,G,B,A rows. getLine() returns the logical rows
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

            dst[0] = rgba.red;
            dst[1] = rgba.green;
            dst[2] = rgba.blue;
            dst[3] = 0xFF;
            dst += 4;
        }
    }

    // CGImage over a copy of the pixels (CFData keeps its own copy)
    CFDataRef data = CFDataCreate(kCFAllocatorDefault,
                                  impl->m_pixels.getBuffer(),
                                  width * height * 4);
    CGDataProviderRef provider = CGDataProviderCreateWithCFData(data);
    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();

    CGImageRef cgImage = CGImageCreate(width, height,
                                       8, 32, width * 4,
                                       colorSpace,
                                       kCGImageAlphaNoneSkipLast,
                                       provider, NULL, false,
                                       kCGRenderingIntentDefault);

    CGColorSpaceRelease(colorSpace);
    CGDataProviderRelease(provider);
    CFRelease(data);

    CHECK_MSG(cgImage != NULL, "MacPixmap: Cannot create the CGImage");
    impl->m_cgImage = cgImage;
}
