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
 * test_realClock.cpp
 *
 * The real clock of the image backend: with virtualClock = false the library runs on the host monotonic
 * clock, pumpEvents(true, ms) really blocks (woken by wakeUp()), getNextTimerDelayMs() tells an external poll loop
 * when the next library timer is due, and advance-ms sleeps the host time. Real-time checks use bounded waits with
 * generous tolerances.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/os/os.h"
#include "GWS/event.h"
#include "GWS/exception.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "GWS/script.h"
#include "tests.h"

namespace
{

// Tolerance of the host sleeps: a sleep may end a few milliseconds early on a loaded machine
#define REAL_TOLERANCE_MS  (5)

// Open the image backend with the real clock
void initRealClock()
{
    cGwsImageOptions options;
    options.virtualClock = false;
    cGwsBackendSelect::setImageOptions(options);
    cGwsLibrary::init(cString(XSTL_STRING("image")));
}

void closeRealClock()
{
    cGwsLibrary::shutdown();
    cGwsBackendSelect::clear();
}

// Elapsed host milliseconds since 'start'
uint64 elapsedSince(uint64 start)
{
    uint64 now = cGwsLibrary::nowMs();
    return (now > start) ? (now - start) : 0;
}

}

class cTestRealClock : public cTestObject
{
public:
    void test_pumpBlocks()
    {
        initRealClock();
        // A bounded blocking pump with nothing to do waits about the requested time and returns 0
        uint64 start = cGwsLibrary::nowMs();
        uint32 handled = cGwsLibrary::pumpEvents(true, 60);
        TESTS_ASSERT_EQUAL(handled, (uint32)0);
        TESTS_ASSERT(elapsedSince(start) + REAL_TOLERANCE_MS >= 60);
        TESTS_ASSERT(elapsedSince(start) < 5000);
        // A poll never blocks
        start = cGwsLibrary::nowMs();
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT(elapsedSince(start) < 1000);
        closeRealClock();
    }

    void test_wakeUp()
    {
        initRealClock();
        // A wake up requested before the pump ends the wait at once and queues a WAKEUP event
        cGwsLibrary::wakeUp();
        uint64 start = cGwsLibrary::nowMs();
        cGwsLibrary::pumpEvents(true, 5000);
        TESTS_ASSERT(elapsedSince(start) < 2500);
        cGwsEvent event;
        bool found = false;
        while (cGwsLibrary::getEvent(event))
        {
            if (event.type == GWS_EVENT_WAKEUP)
                found = true;
        }
        TESTS_ASSERT(found);
        closeRealClock();
    }

    void test_timerDelay()
    {
        initRealClock();
        uint32 delay = 0;
        // No timer: nothing to wait for
        TESTS_ASSERT(!cGwsLibrary::getNextTimerDelayMs(delay));
        cGwsLibrary::setTimer(7, 80);
        TESTS_ASSERT(cGwsLibrary::getNextTimerDelayMs(delay));
        TESTS_ASSERT(delay <= 80);
        // An external poll loop: block for the delay (its own sleep), then poll; the timer fires on the host clock
        uint64 start = cGwsLibrary::nowMs();
        uint32 rounds = 0;
        bool fired = false;
        while (!fired && (rounds < 200))
        {
            uint32 wait = 0;
            if (cGwsLibrary::getNextTimerDelayMs(wait) && (wait > 0))
                cOS::sleepMillisecond(wait);
            cGwsLibrary::pumpEvents(false);
            cGwsEvent event;
            while (cGwsLibrary::getEvent(event))
            {
                if ((event.type == GWS_EVENT_TIMER) && (event.timerId == 7))
                    fired = true;
            }
            rounds++;
        }
        TESTS_ASSERT(fired);
        TESTS_ASSERT(elapsedSince(start) + REAL_TOLERANCE_MS >= 80);
        cGwsLibrary::killTimer(7);
        TESTS_ASSERT(!cGwsLibrary::getNextTimerDelayMs(delay));
        closeRealClock();
    }

    void test_scriptAdvance()
    {
        initRealClock();
        // advance-ms waits the host time with the real clock
        cGwsScript script;
        script.parse(cString(XSTL_STRING("advance-ms 60\n")));
        cGwsScriptRunner runner;
        runner.load(script);
        uint64 start = cGwsLibrary::nowMs();
        runner.run();
        TESTS_ASSERT(runner.isFinished());
        TESTS_ASSERT(elapsedSince(start) + REAL_TOLERANCE_MS >= 60);
        closeRealClock();
    }

    void test_virtualUnchanged()
    {
        // The default options keep the virtual clock: no sleeping, timers follow advance-ms
        cGwsLibrary::init(cString(XSTL_STRING("image")));
        cGwsLibrary::setTimer(3, 100);
        uint32 delay = 0;
        TESTS_ASSERT(cGwsLibrary::getNextTimerDelayMs(delay));
        TESTS_ASSERT_EQUAL(delay, (uint32)100);
        cGwsImageBackend::getClock().advance(100);
        TESTS_ASSERT(cGwsLibrary::getNextTimerDelayMs(delay));
        TESTS_ASSERT_EQUAL(delay, (uint32)0);
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        test_pumpBlocks();
        test_wakeUp();
        test_timerDelay();
        test_scriptAdvance();
        test_virtualUnchanged();
    }

    virtual cString getName() { return __FILE__; }
};

cTestRealClock g_globalTestRealClock;
