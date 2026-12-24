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
 * test_scriptCommands.cpp
 *
 * The script extension commands (cGwsScriptRunner::registerScriptCommand): two test commands of the
 * embedding code. 'wait-flag NAME timeout-ms' completes when the embedding code raises the flag NAME, and fails
 * after the timeout. 'wait-quiet-test ms' completes after 'ms' without a bump of an activity counter. They answer
 * GWS_SCRIPT_RETRY ("not yet") so the pump is never blocked. Deterministic: the virtual clock.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "GWS/event.h"
#include "GWS/exception.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "GWS/script.h"
#include "tests.h"

namespace
{

// The flags the embedding code raised
cArray<cString> g_raised;
// The activity counter the embedding code bumps
uint32 g_activity = 0;

// The unsigned number of a command argument (0 when it is not one)
uint64 numberArg(const cString& text)
{
    uint64 value = 0;
    for (uint32 i = 0; i < text.length(); i++)
    {
        character ch = text[i];
        if ((ch < XSTL_CHAR('0')) || (ch > XSTL_CHAR('9')))
            return 0;
        value = value * 10 + (uint64)(ch - XSTL_CHAR('0'));
    }
    return value;
}

bool isRaised(const cString& name)
{
    for (uint32 i = 0; i < g_raised.getSize(); i++)
    {
        if (g_raised[i] == name)
            return true;
    }
    return false;
}

// wait-flag NAME timeout-ms
class cWaitFlagCommand : public cGwsScriptCommandHandler
{
public:
    virtual GwsScriptResult execute(const cGwsScriptCommand& command, cGwsScriptContext& context)
    {
        if (command.args.getSize() != 2)
            XSTL_THROW(cGwsException, XSTL_STRING("'wait-flag' needs a name and a timeout"), GWS_ERROR_SCRIPT);
        if (isRaised(command.args[0]))
            return GWS_SCRIPT_HANDLED;
        if (context.getElapsedMs() >= numberArg(command.args[1]))
            XSTL_THROW(cGwsException, XSTL_STRING("wait-flag timed out"), GWS_ERROR_SCRIPT);
        return GWS_SCRIPT_RETRY;
    }
};

// wait-quiet-test ms: done after 'ms' of the library clock without a bump of g_activity
class cWaitQuietCommand : public cGwsScriptCommandHandler
{
public:
    cWaitQuietCommand() : m_seen(false), m_last(0), m_lastChangeMs(0) {}

    virtual GwsScriptResult execute(const cGwsScriptCommand& command, cGwsScriptContext& context)
    {
        if (command.args.getSize() != 1)
            XSTL_THROW(cGwsException, XSTL_STRING("'wait-quiet-test' needs a time"), GWS_ERROR_SCRIPT);
        uint64 now = context.nowMs();
        if (!m_seen)
        {
            m_seen = true;
            m_last = g_activity;
            m_lastChangeMs = now;
        }
        if (g_activity != m_last)
        {
            m_last = g_activity;
            m_lastChangeMs = now;
            return GWS_SCRIPT_RETRY;
        }
        if (now - m_lastChangeMs >= numberArg(command.args[0]))
        {
            m_seen = false;
            return GWS_SCRIPT_HANDLED;
        }
        return GWS_SCRIPT_RETRY;
    }

private:
    bool m_seen;
    uint32 m_last;
    uint64 m_lastChangeMs;
};

// Step the script until it ends, an error or a block; returns the step result (the error text in 'error')
GwsStepResult stepOnce(cGwsScriptRunner& runner, bool& failed, cString& error)
{
    failed = false;
    try
    {
        return runner.step();
    }
    catch (cGwsException& e)
    {
        failed = true;
        error = cString(e.getMessage());
    }
    return GWS_STEP_FINISHED;
}

}

class cTestScriptCommands : public cTestObject
{
public:
    void test_waitFlag()
    {
        cGwsLibrary::init(cString(XSTL_STRING("image")));
        cWaitFlagCommand command;
        cGwsScriptRunner::registerScriptCommand(cString(XSTL_STRING("wait-flag")), &command);

        // The flag is raised by the embedding code after the first (blocked) attempt
        cGwsScript script;
        script.parse(cString(XSTL_STRING("wait-flag ready 5000\n")));
        cGwsScriptRunner runner;
        runner.load(script);
        bool failed = false;
        cString error;
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_BLOCKED);
        TESTS_ASSERT(!failed);
        g_raised.append(cString(XSTL_STRING("ready")));
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_DONE);
        TESTS_ASSERT(!failed);
        TESTS_ASSERT(runner.isFinished());

        // Never raised: it times out on the library clock and names the line
        script.parse(cString(XSTL_STRING("\nwait-flag never 300\n")));
        runner.load(script);
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_BLOCKED);
        cGwsImageBackend::getClock().advance(200);
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_BLOCKED);
        cGwsImageBackend::getClock().advance(200);
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_FINISHED);
        TESTS_ASSERT(failed);
        TESTS_ASSERT(error == cString(XSTL_STRING("line 2: wait-flag timed out")));

        cGwsScriptRunner::registerScriptCommand(cString(XSTL_STRING("wait-flag")), NULL);
        cGwsLibrary::shutdown();
    }

    void test_waitQuiet()
    {
        cGwsLibrary::init(cString(XSTL_STRING("image")));
        cWaitQuietCommand command;
        cGwsScriptRunner::registerScriptCommand(cString(XSTL_STRING("wait-quiet-test")), &command);
        g_activity = 0;

        cGwsScript script;
        script.parse(cString(XSTL_STRING("wait-quiet-test 300\n")));
        cGwsScriptRunner runner;
        runner.load(script);
        bool failed = false;
        cString error;
        // First attempt: the quiet period starts now
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_BLOCKED);
        // Activity at +100 restarts the period
        g_activity++;
        cGwsImageBackend::getClock().advance(100);
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_BLOCKED);
        // 200 ms quiet: not yet (needs 300)
        cGwsImageBackend::getClock().advance(200);
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_BLOCKED);
        TESTS_ASSERT(!failed);
        // 350 ms quiet: done
        cGwsImageBackend::getClock().advance(150);
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_DONE);
        TESTS_ASSERT(!failed);
        TESTS_ASSERT(runner.isFinished());

        cGwsScriptRunner::registerScriptCommand(cString(XSTL_STRING("wait-quiet-test")), NULL);
        cGwsLibrary::shutdown();
    }

    void test_registry()
    {
        cGwsLibrary::init(cString(XSTL_STRING("image")));
        cWaitFlagCommand command;
        cString name(XSTL_STRING("Wait-Flag-Probe"));
        TESTS_ASSERT(cGwsScriptRunner::findScriptCommand(name) == NULL);
        cGwsScriptRunner::registerScriptCommand(name, &command);
        // Names are case folded
        TESTS_ASSERT(cGwsScriptRunner::findScriptCommand(cString(XSTL_STRING("wait-flag-probe"))) == &command);
        cGwsScriptRunner::registerScriptCommand(name, NULL);
        TESTS_ASSERT(cGwsScriptRunner::findScriptCommand(name) == NULL);

        // Removed: the command is unknown again
        cGwsScript script;
        script.parse(cString(XSTL_STRING("wait-flag-probe a 1\n")));
        cGwsScriptRunner runner;
        runner.load(script);
        bool failed = false;
        cString error;
        TESTS_ASSERT(stepOnce(runner, failed, error) == GWS_STEP_FINISHED);
        TESTS_ASSERT(failed);
        TESTS_ASSERT(error == cString(XSTL_STRING("line 1: unknown command 'wait-flag-probe'")));
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        test_waitFlag();
        test_waitQuiet();
        test_registry();
    }

    virtual cString getName() { return __FILE__; }
};

cTestScriptCommands g_globalTestScriptCommands;
