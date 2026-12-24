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
 * scriptRunner.cpp
 *
 * The input script runner: executes a parsed cGwsScript one command per step(), the input and the
 * snapshot commands through the image backend's input sink, and the key name table (parseVk). The
 * application's handler sees every command first.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/keysym.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"
#include "GWS/script.h"

// The most consecutive blocked steps of run() before it gives up
#define GWS_SCRIPT_MAX_BLOCKED  (10000)

/////////////////////////////////////////////////////////////////////////////
// Helpers

// Throw GWS_ERROR_SCRIPT with "line N: <detail>"
static void runnerError(uint32 line, const cString& detail)
{
    cString message(XSTL_STRING("line "));
    message += cString((int32)line);
    message += cString(XSTL_STRING(": "));
    message += detail;
    XSTL_THROW(cGwsException, message.getBuffer(), GWS_ERROR_SCRIPT);
}

// A number: decimal, with an optional minus, or 0x hex
static bool parseNumber(const cString& text, int32& value)
{
    uint32 length = text.length();
    uint32 i = 0;
    bool negative = false;
    if ((i < length) && (text[i] == XSTL_CHAR('-')))
    {
        negative = true;
        i++;
    }
    uint32 base = 10;
    if ((i + 1 < length) && (text[i] == XSTL_CHAR('0')) &&
        ((text[i + 1] == XSTL_CHAR('x')) || (text[i + 1] == XSTL_CHAR('X'))))
    {
        base = 16;
        i += 2;
    }
    if (i >= length)
        return false;
    int64 result = 0;
    for (; i < length; i++)
    {
        character ch = text[i];
        int32 digit = -1;
        if ((ch >= XSTL_CHAR('0')) && (ch <= XSTL_CHAR('9')))
            digit = (int32)(ch - XSTL_CHAR('0'));
        else if ((base == 16) && (ch >= XSTL_CHAR('a')) && (ch <= XSTL_CHAR('f')))
            digit = (int32)(ch - XSTL_CHAR('a')) + 10;
        else if ((base == 16) && (ch >= XSTL_CHAR('A')) && (ch <= XSTL_CHAR('F')))
            digit = (int32)(ch - XSTL_CHAR('A')) + 10;
        if ((digit < 0) || (digit >= (int32)base))
            return false;
        result = result * base + digit;
        if (result > 0x7FFFFFFF)
            return false;
    }
    value = (int32)(negative ? -result : result);
    return true;
}

// The case folded text equals 'word'
static bool isWord(const cString& text, const char* word)
{
    cString w(word);
    return text.icompare(w) == 0;
}

// The client origin (root coordinates) of the topmost visible surface titled 'title' (window-relative
// commands). Only the image backend keeps the titles, so the command needs it.
static void windowOrigin(uint32 line, const cString& title, int32& originX, int32& originY)
{
    if (!cGwsImageBackend::isActive())
        runnerError(line, cString(XSTL_STRING("window-relative commands need the image backend")));
    uint32 count = cGwsImageBackend::getStackingOrder(NULL, 0, true);
    cArray<GwsSurfaceId> ids;
    ids.changeSize(count);
    if (count > 0)
        cGwsImageBackend::getStackingOrder(&ids[0], count, true);
    for (uint32 i = count; i > 0; i--)
    {
        GwsSurfaceId surface = ids[i - 1];
        if (cGwsImageBackend::getSurfaceTitle(surface) == title)
        {
            int32 x = 0, y = 0;
            uint32 width = 0, height = 0;
            cGwsLibrary::getSurfaceRect(surface, x, y, width, height);
            originX = x;
            originY = y;
            return;
        }
    }
    runnerError(line, cString(XSTL_STRING("no visible window titled \"")) + title + cString(XSTL_STRING("\"")));
}

// The button of a 'down' / 'up' / 'click' argument, or 0
static uint32 parseButton(const cString& text)
{
    if (isWord(text, "left"))
        return GWS_BUTTON_LEFT;
    if (isWord(text, "right"))
        return GWS_BUTTON_RIGHT;
    if (isWord(text, "middle"))
        return GWS_BUTTON_MIDDLE;
    return 0;
}

// The VK of a modifier word of 'key ... +shift+ctrl', or 0
static uint32 parseModifierVk(const cString& text)
{
    if (isWord(text, "shift"))
        return 0x10;
    if (isWord(text, "ctrl") || isWord(text, "control"))
        return 0x11;
    if (isWord(text, "alt") || isWord(text, "menu"))
        return 0x12;
    if (isWord(text, "win"))
        return 0x5B;
    return 0;
}

// The UTF-8 text of a code point ("" for 0)
static void utf8Of(uint32 ucs, char* out)
{
    uint32 length = gwsUtf8Encode(ucs, out);
    out[length] = '\0';
}

// The text a key press types (the input sink takes it as UTF-8)
static void keyText(uint32 vk, bool shift, bool ctrl, bool alt, char* out)
{
    out[0] = '\0';
    if (alt)
        return;
    if (ctrl && (vk >= 0x41) && (vk <= 0x5A))
    {
        utf8Of(vk - 0x40, out);
        return;
    }
    if ((vk >= 0x41) && (vk <= 0x5A))
        utf8Of(shift ? vk : vk + 0x20, out);
    else if ((vk >= 0x30) && (vk <= 0x39))
        utf8Of(vk, out);
    else if (vk == 0x20)
        utf8Of(' ', out);
    else if (vk == 0x0D)
        utf8Of('\r', out);
    else if (vk == 0x09)
        utf8Of('\t', out);
    else if (vk == 0x08)
        utf8Of(8, out);
    else if (vk == 0x1B)
        utf8Of(0x1B, out);
}

// The VK and the shift of a character on the US layout (typed text); vk 0 when there is none
static uint32 vkOfCharacter(uint32 ch, bool& shift)
{
    shift = false;
    if ((ch >= 'a') && (ch <= 'z'))
        return ch - 0x20;
    if ((ch >= 'A') && (ch <= 'Z'))
    {
        shift = true;
        return ch;
    }
    if ((ch >= '0') && (ch <= '9'))
        return ch;
    switch (ch)
    {
    case ' ':  return 0x20;
    case '\n': return 0x0D;
    case '\t': return 0x09;
    case ';':  return 0xBA;
    case ':':  shift = true; return 0xBA;
    case '=':  return 0xBB;
    case '+':  shift = true; return 0xBB;
    case ',':  return 0xBC;
    case '<':  shift = true; return 0xBC;
    case '-':  return 0xBD;
    case '_':  shift = true; return 0xBD;
    case '.':  return 0xBE;
    case '>':  shift = true; return 0xBE;
    case '/':  return 0xBF;
    case '?':  shift = true; return 0xBF;
    case '`':  return 0xC0;
    case '~':  shift = true; return 0xC0;
    case '[':  return 0xDB;
    case '{':  shift = true; return 0xDB;
    case '\\': return 0xDC;
    case '|':  shift = true; return 0xDC;
    case ']':  return 0xDD;
    case '}':  shift = true; return 0xDD;
    case '\'': return 0xDE;
    case '"':  shift = true; return 0xDE;
    case '!':  shift = true; return 0x31;
    case '@':  shift = true; return 0x32;
    case '#':  shift = true; return 0x33;
    case '$':  shift = true; return 0x34;
    case '%':  shift = true; return 0x35;
    case '^':  shift = true; return 0x36;
    case '&':  shift = true; return 0x37;
    case '*':  shift = true; return 0x38;
    case '(':  shift = true; return 0x39;
    case ')':  shift = true; return 0x30;
    default:   return 0;
    }
}

/////////////////////////////////////////////////////////////////////////////
// cGwsScriptRunner

bool cGwsScriptRunner::parseVk(const cString& name, uint32& vk)
{
    int32 number = 0;
    if (parseNumber(name, number) && (number >= 0))
    {
        vk = (uint32)number;
        return true;
    }
    if (name.length() == 1)
    {
        character ch = name[0];
        if (((ch >= XSTL_CHAR('A')) && (ch <= XSTL_CHAR('Z'))) ||
            ((ch >= XSTL_CHAR('0')) && (ch <= XSTL_CHAR('9'))))
        {
            vk = (uint32)ch;
            return true;
        }
        if ((ch >= XSTL_CHAR('a')) && (ch <= XSTL_CHAR('z')))
        {
            vk = (uint32)ch - 0x20;
            return true;
        }
        return false;
    }

    struct cNamedVk { const char* name; uint32 vk; };
    static const cNamedVk table[] = {
        { "enter", 0x0D }, { "return", 0x0D }, { "esc", 0x1B }, { "escape", 0x1B },
        { "space", 0x20 }, { "tab", 0x09 }, { "back", 0x08 }, { "backspace", 0x08 },
        { "delete", 0x2E }, { "insert", 0x2D }, { "home", 0x24 }, { "end", 0x23 },
        { "prior", 0x21 }, { "pgup", 0x21 }, { "next", 0x22 }, { "pgdn", 0x22 },
        { "left", 0x25 }, { "up", 0x26 }, { "right", 0x27 }, { "down", 0x28 },
        { "shift", 0x10 }, { "control", 0x11 }, { "ctrl", 0x11 }, { "menu", 0x12 }, { "alt", 0x12 }
    };
    for (uint32 i = 0; i < sizeof(table) / sizeof(table[0]); i++)
    {
        if (isWord(name, table[i].name))
        {
            vk = table[i].vk;
            return true;
        }
    }

    // F1 .. F24
    if ((name.length() >= 2) && ((name[0] == XSTL_CHAR('f')) || (name[0] == XSTL_CHAR('F'))))
    {
        int32 index = 0;
        if (parseNumber(name.mid(1, name.length() - 1), index) && (index >= 1) && (index <= 24))
        {
            vk = 0x70 + (uint32)index - 1;
            return true;
        }
    }
    return false;
}

/////////////////////////////////////////////////////////////////////////////
// Extension commands

struct cGwsScriptExtension
{
    cString name;
    cGwsScriptCommandHandler* handler;
};

// Allocated on first use and never freed (like the library registries)
static cArray<cGwsScriptExtension>* g_extensions = NULL;

static cArray<cGwsScriptExtension>& extensionArray()
{
    if (g_extensions == NULL)
        g_extensions = new cArray<cGwsScriptExtension>();
    return *g_extensions;
}

uint64 cGwsScriptContext::nowMs() const
{
    return cGwsLibrary::nowMs();
}

uint64 cGwsScriptContext::getElapsedMs() const
{
    uint64 now = cGwsLibrary::nowMs();
    return (now > m_firstMs) ? (now - m_firstMs) : 0;
}

void cGwsScriptRunner::registerScriptCommand(const cString& name, cGwsScriptCommandHandler* handler)
{
    cArray<cGwsScriptExtension>& table = extensionArray();
    for (uint32 i = 0; i < table.getSize(); i++)
    {
        if (table[i].name.icompare(name) == 0)
        {
            if (handler == NULL)
            {
                table[i] = table[table.getSize() - 1];
                table.changeSize(table.getSize() - 1);
            }
            else
            {
                table[i].handler = handler;
            }
            return;
        }
    }
    if (handler == NULL)
        return;
    cGwsScriptExtension extension;
    extension.name = name;
    extension.handler = handler;
    table.append(extension);
}

cGwsScriptCommandHandler* cGwsScriptRunner::findScriptCommand(const cString& name)
{
    if (g_extensions == NULL)
        return NULL;
    for (uint32 i = 0; i < g_extensions->getSize(); i++)
    {
        if ((*g_extensions)[i].name.icompare(name) == 0)
            return (*g_extensions)[i].handler;
    }
    return NULL;
}

cGwsScriptRunner::cGwsScriptRunner() :
    m_next(0), m_executed(0), m_attempting(false), m_firstMs(0), m_finished(false),
    m_input(NULL), m_handler(NULL)
{
}

void cGwsScriptRunner::load(const cGwsScript& script)
{
    m_script = script;
    m_next = 0;
    m_executed = 0;
    m_finished = false;
}

void cGwsScriptRunner::setInput(cGwsInputSink* sink)
{
    m_input = sink;
}

void cGwsScriptRunner::setHandler(cGwsScriptHandler* handler)
{
    m_handler = handler;
}

bool cGwsScriptRunner::isFinished() const
{
    return m_finished || (m_next >= m_script.getCommandCount());
}

uint32 cGwsScriptRunner::getLine() const
{
    if (isFinished())
        return 0;
    return m_script.getCommand(m_next).line;
}

uint32 cGwsScriptRunner::getExecuted() const
{
    return m_executed;
}

GwsStepResult cGwsScriptRunner::step()
{
    if (isFinished())
    {
        m_finished = true;
        return GWS_STEP_FINISHED;
    }
    const cGwsScriptCommand& command = m_script.getCommand(m_next);
    if (m_input == NULL)
        m_input = &cGwsImageBackend::getInput();
    cGwsInputSink& input = *m_input;
    // The first attempt of a command starts its waiting time (cGwsScriptContext::getElapsedMs)
    if (!m_attempting)
    {
        m_attempting = true;
        m_firstMs = cGwsLibrary::nowMs();
    }

    GwsStepResult result = GWS_STEP_DONE;
    try
    {
        // The handler first: it may handle, retry or pass the command on
        GwsScriptResult handled = GWS_SCRIPT_NOT_HANDLED;
        if (m_handler != NULL)
            handled = m_handler->onCommand(command);
        if (handled == GWS_SCRIPT_RETRY)
            return GWS_STEP_BLOCKED;
        if (handled == GWS_SCRIPT_NOT_HANDLED)
        {
            uint32 count = command.args.getSize();
            const cString& name = command.name;
            if (name == cString(XSTL_STRING("move")))
            {
                int32 x = 0, y = 0;
                if (count != 2)
                    runnerError(command.line, cString(XSTL_STRING("'move' needs 2 arguments")));
                if (!parseNumber(command.args[0], x) || !parseNumber(command.args[1], y))
                    runnerError(command.line, cString(XSTL_STRING("bad number in 'move'")));
                input.movePointer(x, y);
            }
            else if ((name == cString(XSTL_STRING("down"))) || (name == cString(XSTL_STRING("up"))))
            {
                if (count != 1)
                    runnerError(command.line, name + cString(XSTL_STRING(" needs 1 argument")));
                uint32 button = parseButton(command.args[0]);
                if (button == 0)
                    runnerError(command.line, cString(XSTL_STRING("bad button")));
                input.button(button, name == cString(XSTL_STRING("down")));
            }
            else if ((name == cString(XSTL_STRING("click"))) || (name == cString(XSTL_STRING("dblclick"))))
            {
                bool dbl = (name == cString(XSTL_STRING("dblclick")));
                if ((count < 2) || (count > (dbl ? 2u : 3u)))
                    runnerError(command.line, name + cString(XSTL_STRING(" needs 2 arguments")));
                int32 x = 0, y = 0;
                if (!parseNumber(command.args[0], x) || !parseNumber(command.args[1], y))
                    runnerError(command.line, cString(XSTL_STRING("bad number in 'click'")));
                uint32 button = GWS_BUTTON_LEFT;
                if (count == 3)
                {
                    button = parseButton(command.args[2]);
                    if (button == 0)
                        runnerError(command.line, cString(XSTL_STRING("bad button")));
                }
                input.movePointer(x, y);
                input.button(button, true);
                input.button(button, false);
                if (dbl)
                {
                    input.button(button, true);
                    input.button(button, false);
                }
            }
            else if (name == cString(XSTL_STRING("wheel")))
            {
                int32 notches = 0;
                if ((count < 1) || (count > 2) || !parseNumber(command.args[0], notches))
                    runnerError(command.line, cString(XSTL_STRING("'wheel' needs a number and an optional h")));
                bool horizontal = (count == 2) && (isWord(command.args[1], "h") || isWord(command.args[1], "horizontal"));
                if ((count == 2) && !horizontal)
                    runnerError(command.line, cString(XSTL_STRING("bad wheel direction")));
                input.wheel(notches * (int32)GWS_WHEEL_DELTA, horizontal);
            }
            else if (name == cString(XSTL_STRING("key")))
            {
                if ((count < 1) || (count > 2))
                    runnerError(command.line, cString(XSTL_STRING("'key' needs a key and optional +modifiers")));
                uint32 vk = 0;
                if (!parseVk(command.args[0], vk))
                    runnerError(command.line, cString(XSTL_STRING("unknown key")));
                // The modifiers, in the order written
                cArray<uint32> mods;
                if (count == 2)
                {
                    const cString& spec = command.args[1];
                    cString word;
                    for (uint32 i = 0; i <= spec.length(); i++)
                    {
                        if ((i == spec.length()) || (spec[i] == XSTL_CHAR('+')))
                        {
                            if (word.length() > 0)
                            {
                                uint32 mvk = parseModifierVk(word);
                                if (mvk == 0)
                                    runnerError(command.line, cString(XSTL_STRING("bad modifier")));
                                mods.append(mvk);
                            }
                            word = cString();
                        }
                        else
                        {
                            word += spec[i];
                        }
                    }
                }
                bool shift = false, ctrl = false, alt = false;
                for (uint32 i = 0; i < mods.getSize(); i++)
                {
                    shift = shift || (mods[i] == 0x10);
                    ctrl = ctrl || (mods[i] == 0x11);
                    alt = alt || (mods[i] == 0x12);
                }
                char text[8];
                keyText(vk, shift, ctrl, alt, text);
                for (uint32 i = 0; i < mods.getSize(); i++)
                    input.key(mods[i], true, "");
                input.key(vk, true, text);
                input.key(vk, false, "");
                for (uint32 i = mods.getSize(); i > 0; i--)
                    input.key(mods[i - 1], false, "");
            }
            else if (name == cString(XSTL_STRING("type")))
            {
                if (count != 1)
                    runnerError(command.line, cString(XSTL_STRING("'type' needs 1 argument")));
                const cString& typed = command.args[0];
                for (uint32 i = 0; i < typed.length(); i++)
                {
                    uint32 ch = (uint32)typed[i];
                    bool shift = false;
                    uint32 vk = vkOfCharacter(ch, shift);
                    char text[8];
                    utf8Of(ch, text);
                    input.key(vk, true, text);
                    input.key(vk, false, "");
                }
            }
            else if ((name == cString(XSTL_STRING("move-rel"))) || (name == cString(XSTL_STRING("click-rel"))) ||
                     (name == cString(XSTL_STRING("dblclick-rel"))))
            {
                // Window-relative: "<cmd>" "title" x y [button], x and y in the client area of the window
                bool move = (name == cString(XSTL_STRING("move-rel")));
                bool dbl = (name == cString(XSTL_STRING("dblclick-rel")));
                uint32 maxCount = (move || dbl) ? 3u : 4u;
                if ((count < 3) || (count > maxCount))
                    runnerError(command.line, name + cString(XSTL_STRING(" needs a title and 2 coordinates")));
                int32 x = 0, y = 0;
                if (!parseNumber(command.args[1], x) || !parseNumber(command.args[2], y))
                    runnerError(command.line, cString(XSTL_STRING("bad number in a window-relative command")));
                uint32 button = GWS_BUTTON_LEFT;
                if (count == 4)
                {
                    button = parseButton(command.args[3]);
                    if (button == 0)
                        runnerError(command.line, cString(XSTL_STRING("bad button")));
                }
                int32 originX = 0, originY = 0;
                windowOrigin(command.line, command.args[0], originX, originY);
                input.movePointer(originX + x, originY + y);
                if (!move)
                {
                    input.button(button, true);
                    input.button(button, false);
                    if (dbl)
                    {
                        input.button(button, true);
                        input.button(button, false);
                    }
                }
            }
            else if (name == cString(XSTL_STRING("wait-idle")))
            {
                if (count != 0)
                    runnerError(command.line, cString(XSTL_STRING("'wait-idle' needs no arguments")));
                bool idle = (m_handler != NULL) ? m_handler->isIdle()
                    : ((cGwsLibrary::getQueuedCount() == 0) && !cGwsLibrary::hasPendingEvents());
                if (!idle)
                    return GWS_STEP_BLOCKED;
            }
            else if (name == cString(XSTL_STRING("advance-ms")))
            {
                int32 ms = 0;
                if ((count != 1) || !parseNumber(command.args[0], ms) || (ms < 0))
                    runnerError(command.line, cString(XSTL_STRING("'advance-ms' needs a time")));
                input.advanceMs((uint32)ms);
            }
            else if (name == cString(XSTL_STRING("snapshot")))
            {
                if (count != 1)
                    runnerError(command.line, cString(XSTL_STRING("'snapshot' needs a name")));
                cString path = command.args[0];
                if (path.find(cString(XSTL_STRING(".")), 0) == (uint)-1)
                    path += cString(XSTL_STRING(".bmp"));
                cGwsImageBackend::snapshot(path);
            }
            else if (name == cString(XSTL_STRING("quit")))
            {
                if (count != 0)
                    runnerError(command.line, cString(XSTL_STRING("'quit' needs no arguments")));
                cGwsLibrary::requestQuit();
                // The pump queues the QUIT record now, so the application sees it
                cGwsLibrary::pumpEvents(false);
                result = GWS_STEP_FINISHED;
                m_finished = true;
            }
            else
            {
                cGwsScriptCommandHandler* extension = findScriptCommand(name);
                if (extension == NULL)
                    runnerError(command.line, cString(XSTL_STRING("unknown command '")) + name + cString(XSTL_STRING("'")));
                cGwsScriptContext context(command.line, m_firstMs);
                GwsScriptResult extResult = extension->execute(command, context);
                if (extResult == GWS_SCRIPT_RETRY)
                    return GWS_STEP_BLOCKED;
                if (extResult == GWS_SCRIPT_NOT_HANDLED)
                    runnerError(command.line, cString(XSTL_STRING("command '")) + name + cString(XSTL_STRING("' not handled")));
            }
        }
    }
    catch (cGwsException& e)
    {
        // The command failed: the runner is finished, the error names the line
        m_finished = true;
        cString detail(e.getMessage());
        cString prefix(XSTL_STRING("line "));
        if (detail.left((int)prefix.length()) == prefix)
            throw;
        runnerError(command.line, detail);
    }

    if (result == GWS_STEP_BLOCKED)
        return result;
    m_attempting = false;
    m_next++;
    m_executed++;
    return (result == GWS_STEP_FINISHED) ? GWS_STEP_FINISHED : GWS_STEP_DONE;
}

void cGwsScriptRunner::run()
{
    uint32 blocked = 0;
    for (;;)
    {
        GwsStepResult result = step();
        if (result == GWS_STEP_FINISHED)
            return;
        if (result == GWS_STEP_DONE)
        {
            blocked = 0;
            continue;
        }
        // Nothing else runs the application: pump, drop what it queued, and try again
        blocked++;
        if (blocked > GWS_SCRIPT_MAX_BLOCKED)
            runnerError(getLine(), cString(XSTL_STRING("wait-idle never became idle")));
        cGwsLibrary::pumpEvents(false);
        cGwsLibrary::clearEvents();
    }
}
