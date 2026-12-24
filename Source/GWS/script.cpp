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
 * script.cpp
 *
 * The input script parser: lines, blanks, '#' comments, "quoted" arguments with the escapes
 * \" \\ \n \t \xHH, and the case folding of the command name (the grammar is in GWS/script.h).
 * Parsing does not check command names or arguments (the runner does).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/os/file.h"
#include "xStl/stream/fileStream.h"
#include "GWS/exception.h"
#include "GWS/script.h"

// Throw GWS_ERROR_SCRIPT with "line N: <detail>"
static void scriptError(uint32 line, const cString& detail)
{
    cString message(XSTL_STRING("line "));
    message += cString((int32)line);
    message += cString(XSTL_STRING(": "));
    message += detail;
    XSTL_THROW(cGwsException, message.getBuffer(), GWS_ERROR_SCRIPT);
}

// The value of a hex digit, or -1
static int32 hexValue(character ch)
{
    if ((ch >= XSTL_CHAR('0')) && (ch <= XSTL_CHAR('9')))
        return (int32)(ch - XSTL_CHAR('0'));
    if ((ch >= XSTL_CHAR('a')) && (ch <= XSTL_CHAR('f')))
        return (int32)(ch - XSTL_CHAR('a')) + 10;
    if ((ch >= XSTL_CHAR('A')) && (ch <= XSTL_CHAR('F')))
        return (int32)(ch - XSTL_CHAR('A')) + 10;
    return -1;
}

static bool isBlank(character ch)
{
    return (ch == XSTL_CHAR(' ')) || (ch == XSTL_CHAR('\t'));
}

// Parse one line [start, end) of 'text' into 'script'. 'line' is its 1 based number.
static void parseLine(const cString& text, uint32 start, uint32 end, uint32 line,
                      cArray<cGwsScriptCommand>& commands)
{
    cGwsScriptCommand command;
    command.line = line;
    bool haveName = false;

    uint32 p = start;
    for (;;)
    {
        while ((p < end) && isBlank(text[p]))
            p++;
        if (p >= end)
            break;
        // A '#' at the start of a token is a comment to the end of the line
        if (text[p] == XSTL_CHAR('#'))
            break;

        // One token: unquoted characters and "quoted" parts, joined
        cString token;
        while ((p < end) && !isBlank(text[p]))
        {
            character ch = text[p];
            if (ch != XSTL_CHAR('"'))
            {
                token += ch;
                p++;
                continue;
            }
            // Quoted part
            p++;
            bool closed = false;
            while (p < end)
            {
                character q = text[p];
                if (q == XSTL_CHAR('"'))
                {
                    closed = true;
                    p++;
                    break;
                }
                if (q != XSTL_CHAR('\\'))
                {
                    token += q;
                    p++;
                    continue;
                }
                // An escape: \" \\ \n \t \xHH
                if (p + 1 >= end)
                    scriptError(line, cString(XSTL_STRING("unterminated escape")));
                character e = text[p + 1];
                p += 2;
                if (e == XSTL_CHAR('"'))
                    token += XSTL_CHAR('"');
                else if (e == XSTL_CHAR('\\'))
                    token += XSTL_CHAR('\\');
                else if (e == XSTL_CHAR('n'))
                    token += XSTL_CHAR('\n');
                else if (e == XSTL_CHAR('t'))
                    token += XSTL_CHAR('\t');
                else if ((e == XSTL_CHAR('x')) && (p + 1 < end) &&
                         (hexValue(text[p]) >= 0) && (hexValue(text[p + 1]) >= 0))
                {
                    token += (character)(hexValue(text[p]) * 16 + hexValue(text[p + 1]));
                    p += 2;
                }
                else
                {
                    scriptError(line, cString(XSTL_STRING("bad escape")));
                }
            }
            if (!closed)
                scriptError(line, cString(XSTL_STRING("unterminated quote")));
        }

        if (!haveName)
        {
            token.makeLower();
            command.name = token;
            haveName = true;
        }
        else
        {
            command.args.append(token);
        }
    }

    if (haveName)
        commands.append(command);
}

void cGwsScript::parse(const cString& text)
{
    m_commands.changeSize(0);
    uint32 length = text.length();
    uint32 line = 1;
    uint32 start = 0;
    for (;;)
    {
        uint32 end = start;
        while ((end < length) && (text[end] != XSTL_CHAR('\n')))
            end++;
        // CRLF: the CR is not part of the line
        uint32 stop = end;
        if ((stop > start) && (text[stop - 1] == XSTL_CHAR('\r')))
            stop--;
        parseLine(text, start, stop, line, m_commands);
        if (end >= length)
            break;
        start = end + 1;
        line++;
    }
}

// Decode UTF-8 bytes into characters (an invalid sequence keeps its bytes as characters)
static cString decodeUtf8(const cArray<uint8>& bytes)
{
    cString text;
    uint32 i = 0;
    uint32 count = bytes.getSize();
    // A UTF-8 byte order mark (added by some editors) is not part of the text
    if ((count >= 3) && (bytes[0] == 0xEF) && (bytes[1] == 0xBB) && (bytes[2] == 0xBF))
        i = 3;
    while (i < count)
    {
        uint32 lead = bytes[i];
        uint32 extra = 0;
        uint32 code = lead;
        if ((lead >= 0xC0) && (lead < 0xE0))
        {
            extra = 1;
            code = lead & 0x1F;
        }
        else if ((lead >= 0xE0) && (lead < 0xF0))
        {
            extra = 2;
            code = lead & 0x0F;
        }
        else if ((lead >= 0xF0) && (lead < 0xF8))
        {
            extra = 3;
            code = lead & 0x07;
        }
        // A lone or truncated byte is kept as it is
        if ((extra == 0) || (i + extra >= count))
        {
            text += (character)lead;
            i++;
            continue;
        }
        bool valid = true;
        for (uint32 k = 1; k <= extra; k++)
        {
            if ((bytes[i + k] & 0xC0) != 0x80)
                valid = false;
            code = (code << 6) | (bytes[i + k] & 0x3F);
        }
        if (!valid)
        {
            text += (character)lead;
            i++;
            continue;
        }
        // Characters beyond the 16 bit range are not representable: '?'
        text += (character)((code > 0xFFFF) ? XSTL_CHAR('?') : code);
        i += extra + 1;
    }
    return text;
}

void cGwsScript::parseFile(const cString& path)
{
    cFileStream file(path, cFile::READ);
    cArray<uint8> bytes;
    uint8 chunk[1024];
    for (;;)
    {
        uint32 got = file.read(chunk, sizeof(chunk));
        if (got == 0)
            break;
        for (uint32 i = 0; i < got; i++)
            bytes.append(chunk[i]);
    }
    parse(decodeUtf8(bytes));
}
