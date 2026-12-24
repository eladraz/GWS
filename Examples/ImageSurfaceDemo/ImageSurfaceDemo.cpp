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
 * ImageSurfaceDemo.cpp
 *
 * Library mode demo of the image-backed top-level windows: a 320x200 window
 * whose content is a Vision raster surface. A library timer moves a bar across it; each
 * frame draws the bar into the backing store and presents only its dirty rectangle.
 * Resizing the window keeps the picture (the backing store is reallocated). The program
 * prints "FRAMES n" and exits with 0 after ten frames (ctest), or when the window is closed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/stream/ioStream.h"
#include "xStl/except/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/imageSurface.h"
#include "Vision/raster/rasterSurface.h"

// The frame timer and the number of frames of one run
#define DEMO_TIMER_ID  (1)
#define DEMO_INTERVAL_MS  (50)
#define DEMO_FRAMES  (10)

// The left edge of the bar of frame 'frame' (the bar is 40 pixels wide and wraps around)
static int32 barLeftOf(uint32 frame, uint32 width)
{
    return (int32)((frame * 37) % (width > 40 ? width - 40 : 1));
}

// Erase the bar at 'oldLeft' and draw it at 'left': only those two strips are changed,
// so only they are presented
static void drawFrame(cRasterSurface& raster, int32 oldLeft, int32 left)
{
    int32 height = (int32)raster.getHeight();
    if (oldLeft >= 0)
        raster.fillRect(cRasterRect(oldLeft, 0, oldLeft + 40, height), 0x00202830);
    raster.fillRect(cRasterRect(left, 0, left + 40, height), 0x0040C0FF);
}

int main(int argc, const char** argv)
{
    (void)argc;
    (void)argv;

    int result = 1;
    try
    {
        cGwsLibrary::init();

        cImageSurfaceWindow image;
        cGwsSurfaceParams params;
        params.width = 320;
        params.height = 200;
        params.flags = GWS_SURFACE_RESIZABLE | GWS_SURFACE_VISIBLE;
        params.title = cString("ImageSurfaceDemo");
        image.create(params);
        image.setSizeLimits(160, 100, 0, 0);

        // A small icon: a 16x16 gradient, opaque
        cRasterSurface icon;
        icon.createOwned(16, 16, cRasterFormat::makeBgrx32(), false, 4);
        for (uint32 y = 0; y < 16; y++)
            for (uint32 x = 0; x < 16; x++)
                icon.pokePixel((int32)x, (int32)y, ((x * 16) << 16) | ((y * 16) << 8) | 0x80);
        image.setIcon(icon);

        cGwsLibrary::setTimer(DEMO_TIMER_ID, DEMO_INTERVAL_MS);

        uint32 frames = 0;
        int32 oldLeft = -1;
        bool sawExpose = false;
        bool closed = false;
        while ((frames < DEMO_FRAMES) && !closed)
        {
            cGwsEvent event;
            if (!cGwsLibrary::waitEvent(event, 4000))
                break;
            if (image.handleEvent(event))
            {
                if (event.type == GWS_EVENT_EXPOSE)
                    sawExpose = true;
                if (event.type == GWS_EVENT_CLOSE)
                    closed = true;
                continue;
            }
            if ((event.type == GWS_EVENT_TIMER) && (event.timerId == DEMO_TIMER_ID))
            {
                int32 left = barLeftOf(frames, image.getRaster().getWidth());
                if (frames == 0)
                    image.getRaster().fillAll(0x00202830);
                drawFrame(image.getRaster(), oldLeft, left);
                oldLeft = left;
                image.presentDirty();
                frames++;
            }
        }

        cout << "FRAMES " << (uint32)frames << endl;
        result = (sawExpose && (frames == DEMO_FRAMES)) ? 0 : 1;
        image.destroy();
        cGwsLibrary::shutdown();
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
