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
 * clipboard.cpp
 *
 * The owner side of the portable clipboard: the selections this process owns (their items),
 * the text conversions between UTF8_STRING and STRING, and the loss of a selection. The backends
 * (X11 in UnixOS/x11_clipboard.cpp, the image backend in imageBackendClipboard.cpp) claim and release
 * the selection through the cGwsLibraryOs clipboard seam. The requests and the replies are in
 * clipboardRequest.cpp.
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
#include "GWS/clipboard.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"

/////////////////////////////////////////////////////////////////////////////
// State. Allocated on first use and never freed (as library.cpp does).

// One owned selection: the items it serves while 'owned' is true
struct cGwsClipboardOwned
{
    cGwsClipboardOwned() : owned(false) {}

    bool owned;
    cArray<cGwsClipboardItem> items;
};

static cGwsClipboardOwned*        g_clipStates = NULL;

static cGwsClipboardOwned* clipboardStates()
{
    if (g_clipStates == NULL)
        g_clipStates = new cGwsClipboardOwned[2];
    return g_clipStates;
}

static cGwsClipboardOwned& clipboardState(GwsClipboardSelection selection)
{
    return clipboardStates()[(uint32)selection];
}

// Throws GWS_ERROR_UNSUPPORTED for a value that is not a selection
static void requireSelection(GwsClipboardSelection selection)
{
    if (((uint32)selection) > (uint32)GWS_SELECTION_PRIMARY)
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

// Throws GWS_ERROR_NOT_INITIALIZED unless the library is initialized
static void requireLibrary()
{
    if (!cGwsLibrary::isInitialized())
        XSTL_THROW(cGwsException, GWS_ERROR_NOT_INITIALIZED);
}

/////////////////////////////////////////////////////////////////////////////
// Text conversion (UTF8_STRING <-> STRING)

// UTF-8 to Latin-1: characters above U+00FF and malformed bytes become '?'
static void utf8ToLatin1(const cArray<uint8>& in, cArray<uint8>& out)
{
    out.changeSize(0);
    uint32 count = in.getSize();
    uint32 i = 0;
    while (i < count)
    {
        uint8 lead = in[i];
        if (lead < 0x80)
        {
            out.append(lead);
            i++;
            continue;
        }

        uint32 length = 0;
        uint32 cp = 0;
        if ((lead & 0xE0) == 0xC0)
        {
            length = 2;
            cp = lead & 0x1F;
        }
        else if ((lead & 0xF0) == 0xE0)
        {
            length = 3;
            cp = lead & 0x0F;
        }
        else if ((lead & 0xF8) == 0xF0)
        {
            length = 4;
            cp = lead & 0x07;
        }
        else
        {
            out.append((uint8)'?');
            i++;
            continue;
        }

        bool valid = (i + length <= count);
        for (uint32 k = 1; valid && (k < length); k++)
        {
            uint8 next = in[i + k];
            if ((next & 0xC0) != 0x80)
                valid = false;
            else
                cp = (cp << 6) | (next & 0x3F);
        }
        if (!valid)
        {
            out.append((uint8)'?');
            i++;
            continue;
        }
        out.append((cp < 0x100) ? (uint8)cp : (uint8)'?');
        i += length;
    }
}

// Latin-1 to UTF-8 (every byte is one character)
static void latin1ToUtf8(const cArray<uint8>& in, cArray<uint8>& out)
{
    out.changeSize(0);
    for (uint32 i = 0; i < in.getSize(); i++)
    {
        uint8 b = in[i];
        if (b < 0x80)
        {
            out.append(b);
        }
        else
        {
            out.append((uint8)(0xC0 | (b >> 6)));
            out.append((uint8)(0x80 | (b & 0x3F)));
        }
    }
}

// The index of an item with this target name, -1 if none
static int32 findItem(const cArray<cGwsClipboardItem>& items, const cString& target)
{
    for (uint32 i = 0; i < items.getSize(); i++)
    {
        if (items[i].mime == target)
            return (int32)i;
    }
    return -1;
}

// Append a target name unless it is already listed
static void addTarget(cArray<cString>& targets, const cString& name)
{
    for (uint32 i = 0; i < targets.getSize(); i++)
    {
        if (targets[i] == name)
            return;
    }
    targets.append(name);
}

/////////////////////////////////////////////////////////////////////////////
// Owner side (portable helpers)

bool cGwsLibraryOs::clipboardOwnedBytes(GwsClipboardSelection selection, const cString& target,
                                        cArray<uint8>& bytes)
{
    const cGwsClipboardOwned& owned = clipboardState(selection);
    if (!owned.owned)
        return false;

    int32 index = findItem(owned.items, target);
    if (index >= 0)
    {
        bytes = owned.items[(uint32)index].bytes;
        return true;
    }

    // UTF8_STRING and TEXT are served from STRING (Latin-1 converted to UTF-8)
    if ((target == cString(GWS_CLIPBOARD_UTF8)) || (target == cString(GWS_CLIPBOARD_TEXT)))
    {
        index = findItem(owned.items, cString(GWS_CLIPBOARD_STRING));
        if (index >= 0)
        {
            latin1ToUtf8(owned.items[(uint32)index].bytes, bytes);
            return true;
        }
        if (target == cString(GWS_CLIPBOARD_TEXT))
        {
            index = findItem(owned.items, cString(GWS_CLIPBOARD_UTF8));
            if (index >= 0)
            {
                bytes = owned.items[(uint32)index].bytes;
                return true;
            }
        }
        return false;
    }

    // STRING is served from UTF8_STRING (Latin-1 with '?' for the other characters)
    if (target == cString(GWS_CLIPBOARD_STRING))
    {
        index = findItem(owned.items, cString(GWS_CLIPBOARD_UTF8));
        if (index >= 0)
        {
            utf8ToLatin1(owned.items[(uint32)index].bytes, bytes);
            return true;
        }
    }
    return false;
}

void cGwsLibraryOs::clipboardOwnedTargets(GwsClipboardSelection selection, cArray<cString>& targets)
{
    targets.changeSize(0);
    const cGwsClipboardOwned& owned = clipboardState(selection);
    if (!owned.owned)
        return;

    addTarget(targets, cString(GWS_CLIPBOARD_TARGETS));
    bool text = false;
    for (uint32 i = 0; i < owned.items.getSize(); i++)
    {
        addTarget(targets, owned.items[i].mime);
        if ((owned.items[i].mime == cString(GWS_CLIPBOARD_UTF8)) ||
            (owned.items[i].mime == cString(GWS_CLIPBOARD_STRING)))
        {
            text = true;
        }
    }
    if (text)
    {
        addTarget(targets, cString(GWS_CLIPBOARD_UTF8));
        addTarget(targets, cString(GWS_CLIPBOARD_STRING));
        addTarget(targets, cString(GWS_CLIPBOARD_TEXT));
    }
}

void cGwsLibraryOs::clipboardLost(GwsClipboardSelection selection)
{
    cGwsClipboardOwned& owned = clipboardState(selection);
    if (!owned.owned)
        return;
    owned.owned = false;
    owned.items.changeSize(0);

    if (!cGwsLibrary::isInitialized())
        return;
    cGwsEvent event;
    event.clear();
    event.type = GWS_EVENT_CLIPBOARD_LOST;
    event.timeMs = cGwsLibrary::nowMs();
    event.selection = (uint32)selection;
    cGwsLibraryOs::queueNative(event);
}

/////////////////////////////////////////////////////////////////////////////
// Reset (both sides: the replies are forgotten by clipboardRequestReset)

void cGwsLibraryOs::clipboardReset()
{
    if (g_clipStates != NULL)
    {
        g_clipStates[0].owned = false;
        g_clipStates[0].items.changeSize(0);
        g_clipStates[1].owned = false;
        g_clipStates[1].items.changeSize(0);
    }
    clipboardRequestReset();
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: clipboard API

void cGwsLibrary::setClipboardData(GwsClipboardSelection selection, const cArray<cGwsClipboardItem>& items)
{
    requireLibrary();
    requireSelection(selection);
    cGwsClipboardOwned& owned = clipboardState(selection);
    owned.items = items;
    owned.owned = true;
    cGwsLibraryOs::clipboardOwn(selection);
}

void cGwsLibrary::releaseClipboard(GwsClipboardSelection selection)
{
    requireLibrary();
    requireSelection(selection);
    cGwsClipboardOwned& owned = clipboardState(selection);
    if (!owned.owned)
        return;
    owned.owned = false;
    owned.items.changeSize(0);
    cGwsLibraryOs::clipboardRelease(selection);
}

bool cGwsLibrary::ownsClipboard(GwsClipboardSelection selection)
{
    requireLibrary();
    requireSelection(selection);
    return clipboardState(selection).owned;
}
