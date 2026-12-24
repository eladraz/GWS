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
 * LibraryDemo
 *
 * The library mode of GWS: this program owns main() and its loop, and
 * uses cGwsLibrary only. It creates one native surface, starts a 500 ms library
 * timer, pumps the events until the first EXPOSE and the timer have arrived,
 * prints "EVENTS n" and exits.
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

// The longest time the demo waits for its two events
#define DEMO_TIMEOUT_MS  (4000)

int main(int argc, const char** argv)
{
    (void)argc;
    (void)argv;

    int result = 0;
    XSTL_TRY
    {
        cGwsLibrary::init();

        cGwsSurfaceParams params;
        params.width = 200;
        params.height = 100;
        params.flags = GWS_SURFACE_RESIZABLE | GWS_SURFACE_VISIBLE;
        params.title = cString("LibraryDemo");
        GwsSurfaceId surface = cGwsLibrary::createSurface(params);

        cGwsLibrary::setTimer(1, 500);

        bool sawExpose = false;
        bool sawTimer = false;
        uint32 events = 0;
        uint64 start = cGwsLibrary::nowMs();
        while (!(sawExpose && sawTimer))
        {
            uint64 elapsed = cGwsLibrary::nowMs() - start;
            if (elapsed >= DEMO_TIMEOUT_MS)
                break;

            cGwsEvent event;
            if (!cGwsLibrary::waitEvent(event, (uint32)(DEMO_TIMEOUT_MS - elapsed)))
                break;

            events++;
            if ((event.type == GWS_EVENT_EXPOSE) && (event.surface == surface))
                sawExpose = true;
            if (event.type == GWS_EVENT_TIMER)
                sawTimer = true;
        }

        cout << "EVENTS " << (uint32)events << endl;
        result = (sawExpose && sawTimer) ? 0 : 1;
        cGwsLibrary::destroySurface(surface);
        cGwsLibrary::shutdown();
    }
    XSTL_CATCH(cException& e)
    {
        e.print();
        result = 1;
    }
    XSTL_CATCH(...)
    {
        result = 1;
    }
    return result;
}
