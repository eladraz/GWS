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
 * dithering.cpp
 *
 * The third full-application written for GWS system.
 *
 * Testing of the dithering capabilities: the picture is scaled up and
 * converted into a 2-bit gray image (4 levels) with Floyd-Steinberg error
 * diffusion. The time of the conversion is written to the trace.
 *
 * (C) Elad Raz, T.B.A.
 * September 2002
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

/* xStl include */
#include "xStl/types.h"
#include "xStl/exceptions.h"
#include "xStl/except/exception.h"
#include "xStl/except/trace.h"
#include "xStl/data/array.h"
#include "xStl/os/os.h"
#include "xStl/os/osrand.h"
#include "xStl/stream/fileStream.h"

/* GWS and Vision include */
#include "GWS/MotifStyle/skin.h"
#include "Vision/image/imageBmp.h"

/* My application include files */
#include "dithering.h"


/*
 * The one and only global cApplication instance.
 * The application is created when the message-loop starts to run.
 */
cMyApp theapp;


cMyApp::cMyApp()
{
}

cMyApp::~cMyApp()
{
}

void cMyApp::createSkin()
{
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
}


/*
 * void cMyApp::createDithering(const cImage& source, cImage& target)
 *
 * DEPRECATED. Block based dithering: every METRIC x METRIC cell of the source
 * is converted into BITS-bit gray levels, using a random distribution of the
 * lit sub-pixels. Kept for reference, the function returns immediately.
 */
#define METRIC (2)
#define BITS   (2)
void cMyApp::createDithering(const cImage& source, cImage& target)
{
    /* DEPRECATED */
    return;


    BYTE  channel;
    BYTE  metrix[METRIC][METRIC];
    unsigned int i, value;

    /* Prepare the target image */
    target.createNewImage(source.imageWidth, source.imageHeight, 8);
    BYTE add = 255 / ((1 << BITS) - 1);  // Palette table of BITS levels
    color* palette = target.imagePalette.getBuffer();
    for (i = 0; i < (1U << BITS); i++)
    {
        palette[i].red   = i*add;
        palette[i].green = i*add;
        palette[i].blue  = i*add;
        palette[i].alpha = 0;
    }

    for (unsigned int y = 0; y < (target.imageHeight / METRIC); y++)
    for (unsigned int x = 0; x < (target.imageWidth  / METRIC); x++)
    {
        /* Average lightning value of a single cell */
        value = 0;
        for (unsigned int y1 = 0; y1 < METRIC; y1++)
        for (unsigned int x1 = 0; x1 < METRIC; x1++)
        {
            color rgba;
            source.getPixel(x*METRIC + x1, y*METRIC + y1, rgba);
            channel = ((int)rgba.red + (int)rgba.green + (int)rgba.blue) / 3;
            value += channel;
        }
        channel = (BYTE)(value / (METRIC*METRIC));

        /* Create the lightning matrix, WITH DITHERING */
        for (unsigned int y2 = 0; y2 < METRIC; y2++)
        for (unsigned int x2 = 0; x2 < METRIC; x2++)
            metrix[y2][x2] = (1 << BITS) - 1;  // Max BIT value of the pixel

        /* Reduce the lightning */
        value   = ((1 << BITS) - 1) * METRIC * METRIC;
        channel = (channel * value) >> 8;  // Convert from 8bit channel into BITS*METRIC channel
        value   = value - channel;         // Dithering, random reduce values for the matrix
        for (i = 0; i < value; i++)
        {
            // Only the first METRIC-1 bits are used. Works for METRIC == 2 only.
            unsigned int w = cOSRand::rand() & ((1 << (METRIC - 1)) - 1);
            unsigned int h = cOSRand::rand() & ((1 << (METRIC - 1)) - 1);

            while (metrix[w][h] == 0)
            {
                w = cOSRand::rand() & ((1 << (METRIC - 1)) - 1);
                h = cOSRand::rand() & ((1 << (METRIC - 1)) - 1);
            }
            metrix[w][h]--;
        }

        /* Print the matrix into the target (the value is a palette index) */
        for (unsigned int y3 = 0; y3 < METRIC; y3++)
        for (unsigned int x3 = 0; x3 < METRIC; x3++)
        {
            target.getLine(y*METRIC + y3)[x*METRIC + x3] = metrix[y3][x3];
        }
    }
}


/*
 * void ditherFloydSteinberg(const cImage& source, cImage& target)
 *
 * Error diffusion dithering to 4 gray levels (0, 85, 170, 255). Each pixel
 * is quantized and the quantization error is spread to the neighbors that
 * are not visited yet: 7/16 right, 3/16 down-left, 5/16 down, 1/16 down-right.
 *
 * The target is an 8 bits per pixel image. Its palette is the identity gray
 * ramp of createNewImage(), so the pixel value is the gray level.
 */
static const int32 DITHER_LEVEL_STEP = 85;   // 255 / (levels - 1)

static void ditherFloydSteinberg(const cImage& source, cImage& target)
{
    const uint32 width  = source.imageWidth;
    const uint32 height = source.imageHeight;

    target.createNewImage(width, height, 8);

    /*
     * Accumulated errors of the current and the next row. Pixel x is at
     * index x+1, so the neighbors left and right never go out of bounds.
     */
    cArray<int32> currentError;
    cArray<int32> nextError;
    currentError.changeSize(width + 2);
    nextError.changeSize(width + 2);
    for (uint32 i = 0; i < width + 2; i++)
    {
        currentError.getBuffer()[i] = 0;
        nextError.getBuffer()[i]    = 0;
    }

    for (uint32 y = 0; y < height; y++)
    {
        int32* current = currentError.getBuffer();
        int32* next    = nextError.getBuffer();
        for (uint32 i = 0; i < width + 2; i++)
            next[i] = 0;

        uint8* line = target.getLine(y);
        for (uint32 x = 0; x < width; x++)
        {
            color rgba;
            source.getPixel(x, y, rgba);
            int32 luma = (int32)((77 * (uint32)rgba.red + 150 * (uint32)rgba.green + 29 * (uint32)rgba.blue) >> 8);

            // The pixel with the diffused error from its neighbors
            int32 value = luma + current[x + 1];
            if (value < 0)   value = 0;
            if (value > 255) value = 255;

            // Nearest level (levels are 0, 85, 170 and 255)
            int32 level = (value + DITHER_LEVEL_STEP / 2) / DITHER_LEVEL_STEP;
            int32 quantized = level * DITHER_LEVEL_STEP;
            line[x] = (uint8)quantized;

            int32 error = value - quantized;
            current[x + 2] += (error * 7) / 16;   // Right
            next[x]        += (error * 3) / 16;   // Down-left
            next[x + 1]    += (error * 5) / 16;   // Down
            next[x + 2]    += (error * 1) / 16;   // Down-right
        }

        // The next row becomes the current row
        for (uint32 i = 0; i < width + 2; i++)
            current[i] = next[i];
    }
}


/*
 * bool cMyApp::loadSource(cImage& image)
 *
 * Load the BMP file. If it can't be loaded, a generated gradient is used,
 * so the demo still runs.
 */
void cMyApp::loadSource(cImage& image)
{
    XSTL_TRY
    {
        cFileStream file(cApplication::getResourcePath(IMAGE_FILENAME));
        cBMPImage bmp;
        bmp.loadBMP(file);
        image = bmp;
        return;
    }
    XSTL_CATCH(cException)
    {
        TRACE(TRACE_MEDIUM, XSTL_STRING("Cannot load BMP file, using a generated image"));
    }

    image.createNewImage(256, 192, 24, 4);
    for (uint32 y = 0; y < image.imageHeight; y++)
    for (uint32 x = 0; x < image.imageWidth; x++)
    {
        color rgba = { (channelFormat)((x + y) / 2),
                       (channelFormat)y,
                       (channelFormat)x,
                       0 };   // Fields are {blue, green, red, alpha}
        image.putPixel(x, y, rgba);
    }
}


/*
 * bool cMyApp::initInstance()
 *
 * Called when the application is executed. Loads the picture, scales it up
 * 2x, dithers it and opens the main window.
 */
bool cMyApp::initInstance()
{
    cImage source;
    loadSource(source);

    cImage scaled = source;
    scaled.resize(source.imageWidth * 2, source.imageHeight * 2);

    cImage dithered;
    cOSDef::systemTime start = cOS::getSystemTime();
    ditherFloydSteinberg(scaled, dithered);
    uint32 elapsed = cOS::calculateTimesDiffMilli(cOS::getSystemTime(), start);
    TRACE(TRACE_MEDIUM, cString(XSTL_STRING("Dithering took ")) + cString(elapsed) + XSTL_STRING(" ms"));
    (void)elapsed;   // Only used by the trace, which is empty in release builds

    /* Create main window */
    cMyWnd* wnd = new cMyWnd();
    m_mainWindow = cSmartPtr<cWnd>(wnd);

    wnd->m_show = cSmartPtr<cPixmap>(new cPixmap(m_display));
    wnd->m_show->init(dithered);

    wnd->create(m_display,
                cWnd::getDesktop(m_display),
                XSTL_STRING("Dithering"),
                cWnd::getCenterLocation(m_display, dithered.imageWidth + 20, dithered.imageHeight + 10),
                cColor(255,255,255),
                cWnd::GWS_WNDFLAGS_APPLICATION |
                cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                cWnd::GWS_WNDFLAGS_WINDOW_BORDER);

    return true;
}


/*
 * void cMyWnd::onPaint(cDC& dc)
 *
 * Draw the dithered picture.
 */
void cMyWnd::onPaint(cDC& dc)
{
    cWnd::onPaint(dc);
    dc.draw(5, 5, *m_show);
}
