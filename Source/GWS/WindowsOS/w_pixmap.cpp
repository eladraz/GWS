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

/*
 * w_pixmap.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/os/os.h"
#include "GWS/gwsdef.h"
#include "GWS/pixmapOs.h"
#include "GWS/WindowsOS/h_pixmap.h"

/*
 * Returns true if a DIB (BI_RGB) can hold the image as is. DIBs support 1, 4
 * and 8 bits per pixel with a palette, and 24 and 32 bits per pixel true-color.
 * 2 and 16 bits per pixel images have no DIB representation.
 */
static bool isDibCompatible(const cImage& image)
{
    switch (image.imageBitsPerPixel)
    {
    case 1:
    case 4:
    case 8:
    case 24:
    case 32:
        return true;
    default:
        return false;
    }
}

/*
 * Convert an image of any depth into a top-down 32 bits per pixel image. The
 * colors are read with cImage::getPixel (palette and masks are translated).
 * The pixels are written as B,G,R,A bytes, the layout of a 32 bits DIB.
 */
static void convertTo32bpp(const cImage& source, cImage& dest)
{
    dest.createNewImage(source.imageWidth, source.imageHeight, 32);

    for (uint32 y = 0; y < source.imageHeight; y++)
    {
        uint8* line = dest.getLine(y);
        for (uint32 x = 0; x < source.imageWidth; x++)
        {
            color rgba = { 0, 0, 0, 0 };
            source.getPixel(x, y, rgba);
            line[x * 4 + 0] = rgba.blue;
            line[x * 4 + 1] = rgba.green;
            line[x * 4 + 2] = rgba.red;
            line[x * 4 + 3] = 0;
        }
    }
}

void cPixmapOs::init(const cDisplay& display,
                     const cImage& image,
                     PIXMAP& id)
{
    CHECK(image.imageCompression == GwsImageSpec::ImageCompressionNone);

    id = cSmartPtr<PixmapImplementation>(new PixmapImplementation());

    // The DIB is built from 'source', which is 'image' or its 32 bpp copy
    cImage converted;
    const cImage* source = &image;
    if (!isDibCompatible(image))
    {
        convertTo32bpp(image, converted);
        source = &converted;
    }

    /* Create header */
    id->info = reinterpret_cast<BITMAPINFO*>(
        new BYTE[sizeof(BITMAPINFOHEADER) + (sizeof(RGBQUAD) * source->imagePalette.getSize())]);

    /* Fill header */
    id->info->bmiHeader.biSize          = sizeof(BITMAPINFOHEADER);
    id->info->bmiHeader.biWidth         = source->imageWidth;
    id->info->bmiHeader.biHeight        = source->imageHeight;
    id->info->bmiHeader.biPlanes        = 1;
    id->info->bmiHeader.biBitCount      = static_cast<WORD>(source->imageBitsPerPixel);
    id->info->bmiHeader.biSizeImage     = 0;   // Updated after the bits are copied
    id->info->bmiHeader.biXPelsPerMeter = 0;
    id->info->bmiHeader.biYPelsPerMeter = 0;
    id->info->bmiHeader.biClrImportant  = 0;
    // Number of palette entries (0 for 24 and 32 bits per pixel images)
    id->info->bmiHeader.biClrUsed       = source->imagePalette.getSize();
    id->info->bmiHeader.biCompression   = BI_RGB;

    /* Fill palette table */
    for (uint32 i = 0; i < source->imagePalette.getSize(); i++)
    {
        id->info->bmiColors[i].rgbReserved = source->imagePalette.getBuffer()[i].alpha;
        id->info->bmiColors[i].rgbGreen    = source->imagePalette.getBuffer()[i].green;
        id->info->bmiColors[i].rgbBlue     = source->imagePalette.getBuffer()[i].blue;
        id->info->bmiColors[i].rgbRed      = source->imagePalette.getBuffer()[i].red;
    }

    /*
     * Copy bits. DIB rows are 4 bytes aligned and stored bottom-up. The
     * image rows are copied in that order, so no temporary buffer is needed
     * and the bits are reversed only when the image is top-down
     * (imageDirection == false).
     */
    uint32 bytesPerLine = ((source->imageBytePerLine + 3) / 4) * 4; // Align by 4
    id->biBits.changeSize(bytesPerLine * source->imageHeight);
    uint8* dst = id->biBits.getBuffer();

    for (uint32 y = 0; y < source->imageHeight; y++)
    {
        uint32 srcRow = source->imageDirection ? y : (source->imageHeight - y - 1);
        cOS::memcpy(dst + (y * bytesPerLine),
                    source->imageBits.getBuffer() + (srcRow * source->imageBytePerLine),
                    source->imageBytePerLine);
    }

    id->info->bmiHeader.biSizeImage = id->biBits.getSize();
}
