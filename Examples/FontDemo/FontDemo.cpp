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
 * FontDemo.cpp
 *
 * Writes a BMP sample of the image fonts: four Helvetica styles drawn with
 * cGwsImageFont on a Vision raster surface, saved as a 24 bpp BMP. No window is
 * opened, so it runs on every backend. The font path is VISION_FONT_PATH when it is
 * set (the X bitmap fonts), else the built-in fallback font.
 *
 * Usage: FontDemo [output.bmp]   (default: the file named by GWS_SCREENSHOT, else FontDemo.bmp in the
 * working directory)
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/stream/ioStream.h"
#include "xStl/except/exception.h"
#include "xStl/os/file.h"
#include "xStl/os/os.h"
#include "xStl/stream/fileStream.h"
#include "GWS/color.h"
#include "GWS/imageFont.h"
#include "Vision/raster/rasterSurface.h"
#include "Vision/image/imageBmp.h"

#define DEMO_WIDTH   (320)
#define DEMO_HEIGHT  (120)
#define DEMO_MARGIN  (8)
#define DEMO_FONTS   (4)

// Draw one line of text with 'font' at (DEMO_MARGIN, y) and advance y by the line height
static bool drawLine(cRasterSurface& raster, int32& y, const cGwsImageFont& font,
                     const char* text, const cGwsTextStyle& style)
{
    cString16 unicode;
    for (const char* p = text; *p != 0; p++)
        unicode.append((char16)(uint8)*p);
    if (!font.drawText(raster, DEMO_MARGIN, y, unicode, style))
        return false;
    y += font.getMetrics().tmHeight + 4;
    return true;
}

int main(int argc, const char** argv)
{
    int result = 1;
    try
    {
        // The output: argv[1], else GWS_SCREENSHOT, else FontDemo.bmp
        cString path;
        if (argc > 1)
            path = cString(argv[1]);
        else if (!cOS::getEnvironmentVariable("GWS_SCREENSHOT", path) || (path.length() == 0))
            path = cString("FontDemo.bmp");

        // The shared catalog: VISION_FONT_PATH or the built-in fallback
        cGwsImageFont::resetFontPath();

        cGwsImageFont fonts[DEMO_FONTS];
        bool created = fonts[0].create(XSTL_STRING("Helvetica"), 8, false, false);
        created = created && fonts[1].create(XSTL_STRING("Helvetica"), 10, true, false);
        created = created && fonts[2].create(XSTL_STRING("Helvetica"), 12, false, true);
        created = created && fonts[3].create(XSTL_STRING("Helvetica"), 12, true, true);
        if (!created)
            XSTL_THROW(cException, EXCEPTION_FAILED);

        cRasterSurface raster;
        raster.createOwned(DEMO_WIDTH, DEMO_HEIGHT, cRasterFormat::makeBgrx32(), false, 4);
        raster.fillAll(0x00FFFFFF);

        cGwsTextStyle style;
        style.textColor = GWS_RGB(0x10, 0x30, 0x80);
        style.bkColor = GWS_RGB(0xFF, 0xFF, 0xFF);
        style.opaque = true;

        int32 y = DEMO_MARGIN;
        drawLine(raster, y, fonts[0], "Helvetica 8 regular: Vision 0123456789", style);
        drawLine(raster, y, fonts[1], "Helvetica 10 bold: GWS fonts", style);
        drawLine(raster, y, fonts[2], "Helvetica 12 italic: image surfaces", style);
        drawLine(raster, y, fonts[3], "Helvetica 12 bold italic", style);

        // The BMP: 24 bpp, bottom-up, 4 byte aligned rows (as the image backend snapshot)
        cBMPImage bmp;
        bmp.createNewImage(DEMO_WIDTH, DEMO_HEIGHT, 24, 4, true);
        cRasterSurface view;
        view.attachImage(bmp);
        view.bitBlt(0, 0, DEMO_WIDTH, DEMO_HEIGHT, raster, 0, 0);
        cFileStream file(path, cFile::WRITE | cFile::CREATE);
        bmp.saveBMP(file);

        cout << "FONTDEMO OK catalog=" << (uint32)cGwsImageFont::getCatalog().getCount() << endl;
        result = 0;
    }
    catch (cException& e)
    {
        e.print();
        result = 1;
    }
    catch (...)
    {
        result = 1;
    }
    return result;
}
