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


#ifndef __TBA_STL_GWS_SCRIPT_H
#define __TBA_STL_GWS_SCRIPT_H

/*
 * script.h
 *
 * The GWS input scripts and their runner. A script drives the input of the headless image backend
 * (pointer, buttons, wheel, keys, text, virtual time, snapshots). The runner is independent of the
 * backend: its default input sink is cGwsImageBackend::getInput() but any cGwsInputSink works. The
 * application's cGwsScriptHandler sees every command first: it can add commands, override a built-in one,
 * or ask for a retry. Extension commands are registered with cGwsScriptRunner::registerScriptCommand().
 *
 * Grammar. A script is text, one command per line (LF or CRLF; a leading UTF-8 byte order mark is skipped).
 *
 *     line     = blank | comment | command
 *     comment  = '#' text                  (a '#' at the start of a word ends the line, so it may follow a command)
 *     command  = name { argument }         (words are separated by blanks and tabs)
 *     argument = word | "quoted text"      (the two forms may be joined: ab"c d"e is one argument)
 *
 * The escapes of a quoted part are \" \\ \n \t and \xHH (two hex digits: the character with that code). The command name
 * is case folded; so are the words left, right, middle, h, shift, ctrl, alt, win and the key names. A number is
 * decimal with an optional minus, or 0x followed by hex digits. Parsing does not check command names or
 * arguments: the runner does, and reports "line N: detail" with the 1 based line (GWS_ERROR_SCRIPT).
 *
 * Commands (coordinates are root coordinates of the virtual screen; buttons are left, right or middle):
 *
 *     move X Y                  put the pointer at X, Y
 *     down BUTTON, up BUTTON    press or release a button at the pointer
 *     click X Y [BUTTON]        move, press and release (left by default)
 *     dblclick X Y [BUTTON]     move, then two press and release pairs
 *     wheel N [h]               N notches (negative: the other way), vertical or horizontal ('h' or 'horizontal')
 *     key KEY [+MOD+MOD]        press and release KEY with the modifiers held (shift, ctrl or control, alt or menu, win)
 *     type "TEXT"               press and release the keys of each character of TEXT (US layout)
 *     advance-ms N              move the virtual clock forward by N milliseconds (timers become due)
 *     wait-idle                 block until nothing is queued and no paint is pending
 *     snapshot NAME             write the composed screen as a BMP (".bmp" is appended when NAME has no dot)
 *     quit                      request the end of the program and finish the script
 *     move-rel TITLE X Y        move, with X and Y in the client area of the topmost visible window titled
 *                               TITLE (image backend only)
 *     click-rel TITLE X Y [BUTTON], dblclick-rel TITLE X Y   the same for click and dblclick
 *
 * KEY is a number (a virtual-key code), one letter or digit, F1 to F24, or one of enter, return, esc, escape,
 * space, tab, back, backspace, delete, insert, home, end, prior, pgup, next, pgdn, left, up, right, down, shift,
 * control, ctrl, menu, alt.
 *
 * A command that is none of the above is looked up in the extension commands, then it is an error. The handler of
 * the application sees every command first, so it can also replace a built-in one.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "GWS/imageBackend.h"

/*
 * One parsed line: the command name (lower case) and its arguments, quotes and
 * escapes removed (a quoted argument may be empty). 'line' is the 1 based line number.
 */
struct cGwsScriptCommand
{
    uint32 line;
    cString name;
    cArray<cString> args;
};

/*
 * The result of a handler call.
 */
enum GwsScriptResult
{
    // The command is not the handler's: the built-in implementation runs (an unknown command is an error).
    GWS_SCRIPT_NOT_HANDLED = 0,
    // Done.
    GWS_SCRIPT_HANDLED     = 1,
    // Not finished: step() returns GWS_STEP_BLOCKED and calls the command again at the next step.
    GWS_SCRIPT_RETRY       = 2
};

/*
 * class cGwsScriptHandler
 *
 * The application's hook. Not owned by the runner.
 */
class cGwsScriptHandler
{
public:
    virtual ~cGwsScriptHandler() {}

    /*
     * Called for every command before the built-in one, so a handler can add commands
     * (menu, dialog-set) and override built-ins (snapshot with its own directory, key with the full VK name
     * table). Report a failure by throwing cGwsException(GWS_ERROR_SCRIPT) (the runner adds the line).
     */
    virtual GwsScriptResult onCommand(const cGwsScriptCommand& command) = 0;

    /*
     * 'wait-idle': true when the application has nothing queued and no pending paint. The default
     * (and the built-in rule without a handler) is: cGwsLibrary::getQueuedCount() == 0 && !hasPendingEvents().
     */
    virtual bool isIdle() { return (cGwsLibrary::getQueuedCount() == 0) && !cGwsLibrary::hasPendingEvents(); }
};

/*
 * class cGwsScriptContext
 *
 * What an extension command (cGwsScriptCommandHandler) sees besides its arguments: the library clock and the
 * time the command has been waiting, so a command can time out without blocking the pump.
 */
class cGwsScriptContext
{
public:
    cGwsScriptContext(uint32 line, uint64 firstMs) : m_line(line), m_firstMs(firstMs) {}

    // The 1 based line of the command.
    uint32 getLine() const { return m_line; }
    // The library clock (cGwsLibrary::nowMs()).
    uint64 nowMs() const;
    // Milliseconds since the command first ran (0 on its first attempt). A command that returns GWS_SCRIPT_RETRY
    // keeps its own state; the runner forgets it when the command completes.
    uint64 getElapsedMs() const;

private:
    uint32 m_line;
    uint64 m_firstMs;
};

/*
 * class cGwsScriptCommandHandler
 *
 * An extension command, registered with cGwsScriptRunner::registerScriptCommand(). It is called with the
 * parsed command (name, arguments) and a context. Return:
 *  - GWS_SCRIPT_HANDLED: the command is done (the runner moves on);
 *  - GWS_SCRIPT_RETRY: "not yet": the runner returns GWS_STEP_BLOCKED and calls the command again at the next step
 *    (the caller's loop runs in between, so the pump is never blocked);
 *  - throw cGwsException(GWS_ERROR_SCRIPT) to fail (the runner adds the line; the runner is finished).
 * The handler is not owned and must outlive its registration.
 */
class cGwsScriptCommandHandler
{
public:
    virtual ~cGwsScriptCommandHandler() {}
    virtual GwsScriptResult execute(const cGwsScriptCommand& command, cGwsScriptContext& context) = 0;
};

/*
 * What step() did.
 */
enum GwsStepResult
{
    // One command was executed.
    GWS_STEP_DONE     = 0,
    // The next command cannot run yet (wait-idle with a busy application, or the handler asked for a retry);
    // the caller runs its loop and calls step() again.
    GWS_STEP_BLOCKED  = 1,
    // The script ended or 'quit' ran (a GWS_EVENT_QUIT was requested).
    GWS_STEP_FINISHED = 2
};

/*
 * class cGwsScript
 *
 * A parsed script: the list of commands.
 */
class cGwsScript
{
public:
    cGwsScript() {}

    /*
     * Parse script text (LF or CRLF lines). Blank lines and '#' comments (a line whose first non blank
     * character is '#', or text after a '#' that follows a space outside quotes) are skipped. Arguments are
     * separated by blanks; "double quotes" group an argument, with the escapes \" \\ \n \t \xHH. Throws
     * cGwsException(GWS_ERROR_SCRIPT) with the line number in the message on an unterminated quote or a bad
     * escape. Does not check command names (the runner does). Replaces the previous content.
     */
    void parse(const cString& text);

    // Read the file and parse it. Throws on a file error.
    void parseFile(const cString& path);

    uint32 getCommandCount() const { return m_commands.getSize(); }
    const cGwsScriptCommand& getCommand(uint32 index) const { return m_commands[index]; }

private:
    cArray<cGwsScriptCommand> m_commands;
};

/*
 * class cGwsScriptRunner
 *
 * Executes a cGwsScript one command per step(). Single threaded: the application
 * loop calls step() when it is idle (the event queue is empty), so the script sees the
 * effects of the previous command. Deterministic: the only time is the clock of the library.
 */
class cGwsScriptRunner
{
public:
    // Constructor: no script, the input sink of the image backend (looked up at the first step).
    cGwsScriptRunner();

    // The script to run (copied); restarts at the first command.
    void load(const cGwsScript& script);

    // Replace the sink (NULL: the image backend's). Not owned.
    void setInput(cGwsInputSink* sink);
    // Install the handler (NULL: none). Not owned.
    void setHandler(cGwsScriptHandler* handler);

    /*
     * Execute the next command (see GwsStepResult). A failing command (unknown name, bad
     * argument count or value, a handler exception, 'expect' failure) throws cGwsException(GWS_ERROR_SCRIPT) whose
     * message starts with "line N: " and the runner is finished.
     */
    GwsStepResult step();

    /*
     * Run to the end without an application: step() in a loop; on GWS_STEP_BLOCKED it pumps
     * (cGwsLibrary::pumpEvents(false)) and drains the library queue (cGwsLibrary::clearEvents()), at most
     * 10000 consecutive blocked steps, then throws GWS_ERROR_SCRIPT. For tests and for scripts without a loop.
     */
    void run();

    // true after the last command ran or after 'quit'.
    bool isFinished() const;
    // 1 based line of the next command (0 when finished).
    uint32 getLine() const;
    // Number of commands executed so far.
    uint32 getExecuted() const;

    /*
     * Parse a key argument of the built-in 'key' command: a decimal or 0x hex number, or one
     * character A-Z / 0-9 (the VK equals the ASCII code), or one of the names of the GWS table.
     * Returns false when it is not one of them.
     */
    static bool parseVk(const cString& name, uint32& vk);

    /*
     * Extension commands, process wide like the library. 'name' is case folded; 'handler' is not owned (NULL
     * removes the name). A name of a built-in command (move, click, wait-idle, snapshot, quit, ...) never reaches the
     * handler: the built-in runs. Handlers run after the application's cGwsScriptHandler::onCommand().
     */
    static void registerScriptCommand(const cString& name, cGwsScriptCommandHandler* handler);
    static cGwsScriptCommandHandler* findScriptCommand(const cString& name);

private:
    cGwsScriptRunner(const cGwsScriptRunner&);
    cGwsScriptRunner& operator = (const cGwsScriptRunner&);

    cGwsScript m_script;
    uint32 m_next;
    uint32 m_executed;
    // true while the current command has been attempted (it returned BLOCKED); m_firstMs is its first attempt
    bool m_attempting;
    uint64 m_firstMs;
    bool m_finished;
    cGwsInputSink* m_input;
    cGwsScriptHandler* m_handler;
};

#endif // __TBA_STL_GWS_SCRIPT_H
