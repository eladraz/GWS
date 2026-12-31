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
 * x11_clipboard.cpp
 *
 * The X11 requestor side of the clipboard: ConvertSelection into a property of the hidden
 * window, the reading of the answer (INCR chunks included), the timeout of an unanswered request,
 * and the clipboardRequest seam. The owner side and the event hooks are in x11_clipboardOwner.cpp.
 * The portable state is in Source/GWS/clipboard.cpp and clipboardRequest.cpp.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "GWS/event.h"
#include "GWS/clipboard.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"

#include <X11/Xatom.h>
#include <stdio.h>

// A requestor gives up on an unanswered request after this many milliseconds
#define X11_CLIP_TIMEOUT_MS      (10000u)
// Units of 4 bytes read per XGetWindowProperty call (256 KB)
#define X11_CLIP_READ_UNITS      (65536L)
// Bound every incoming property/INCR transfer, including non-text targets
#define X11_CLIP_MAX_BYTES       (16u * 1024u * 1024u)

// The atoms of the protocol, interned on the first use of a connection

// A request this process made, until its reply is complete
struct x11ClipRequest
{
    uint32 id;
    GwsClipboardSelection selection;
    cString target;
    Atom selAtom;
    Atom targetAtom;
    // The property of the hidden window the owner writes the answer to
    Atom property;
    // The actual type/format of a direct result or of INCR chunks
    Atom dataType;
    int dataFormat;
    // SelectionNotify received (the answer is being read)
    bool notified;
    // The answer is an INCR transfer (chunks arrive as PropertyNewValue)
    bool incr;
    uint64 deadline;
    cArray<uint8> data;
};

// The hidden window and the claimed selections (shared with x11_clipboardOwner.cpp)
Window g_clipWindow = None;
bool   g_clipClaimed[2] = { false, false };

static cArray<x11ClipRequest>*         g_clipRequests = NULL;
static uint64                           g_clipNextPropertyId = 1;
static bool                            g_clipAtomsReady = false;
static x11ClipAtoms                    g_clipAtoms;

static cArray<x11ClipRequest>& x11ClipRequests()
{
    if (g_clipRequests == NULL)
        g_clipRequests = new cArray<x11ClipRequest>();
    return *g_clipRequests;
}

x11ClipAtoms& x11ClipAtomsOf(Display* display)
{
    if (!g_clipAtomsReady)
    {
        g_clipAtoms.clipboard = XInternAtom(display, "CLIPBOARD", False);
        g_clipAtoms.targets = XInternAtom(display, "TARGETS", False);
        g_clipAtoms.incr = XInternAtom(display, "INCR", False);
        g_clipAtoms.timestamp = XInternAtom(display, "TIMESTAMP", False);
        g_clipAtoms.multiple = XInternAtom(display, "MULTIPLE", False);
        g_clipAtomsReady = true;
    }
    return g_clipAtoms;
}

// The atom of a selection
Atom x11ClipSelectionAtom(Display* display, GwsClipboardSelection selection)
{
    if (selection == GWS_SELECTION_PRIMARY)
        return XA_PRIMARY;
    return x11ClipAtomsOf(display).clipboard;
}

// The selection of an atom; false if it is neither CLIPBOARD nor PRIMARY
bool x11ClipSelectionOf(Display* display, Atom atom, GwsClipboardSelection& selection)
{
    if (atom == XA_PRIMARY)
    {
        selection = GWS_SELECTION_PRIMARY;
        return true;
    }
    if (atom == x11ClipAtomsOf(display).clipboard)
    {
        selection = GWS_SELECTION_CLIPBOARD;
        return true;
    }
    return false;
}

// The atom of a target name (interned on this connection)
Atom x11ClipAtomOf(Display* display, const cString& name)
{
    cSArray<char> ascii = name.getASCIIstring();
    return XInternAtom(display, ascii.getBuffer(), False);
}

// The target name of an atom
cString x11ClipNameOf(Display* display, Atom atom)
{
    char* name = XGetAtomName(display, atom);
    cString result(name != NULL ? name : "");
    if (name != NULL)
        XFree(name);
    return result;
}

// The hidden window that owns the selections and receives the answers (created on first use)
Window x11ClipEnsureWindow()
{
    if (g_clipWindow != None)
        return g_clipWindow;
    cX11Display& d = x11GetDisplay();
    g_clipWindow = XCreateSimpleWindow(d.m_display, d.m_root, 0, 0, 1, 1, 0, 0, 0);
    XSelectInput(d.m_display, g_clipWindow, PropertyChangeMask);
    return g_clipWindow;
}

/*
 * Read a whole property (in pieces) into 'out'. The type is set to the property's type. A format 32
 * property (atoms, the INCR size) is stored as 4 bytes per item, little endian. Returns false when
 * the property does not exist.
 */
static bool x11ClipReadProperty(Display* display, Window window, Atom property, Atom& type,
                                int& format, cArray<uint8>& out)
{
    out.changeSize(0);
    type = None;
    format = 0;
    long offset = 0;
    for (;;)
    {
        Atom actualType = None;
        int actualFormat = 0;
        unsigned long items = 0;
        unsigned long after = 0;
        unsigned char* data = NULL;
        int status = XGetWindowProperty(display, window, property, offset, X11_CLIP_READ_UNITS,
                                        False, AnyPropertyType, &actualType, &actualFormat,
                                        &items, &after, &data);
        if ((status != Success) || (actualType == None))
        {
            if (data != NULL)
                XFree(data);
            out.changeSize(0);
            return false;
        }
        if (type == None)
        {
            type = actualType;
            format = actualFormat;
        }
        else if ((type != actualType) || (format != actualFormat))
        {
            if (data != NULL)
                XFree(data);
            out.changeSize(0);
            return false;
        }

        if (actualFormat == 32)
        {
            if (items > (unsigned long)((X11_CLIP_MAX_BYTES - out.getSize()) / 4))
            {
                if (data != NULL)
                    XFree(data);
                out.changeSize(0);
                return false;
            }
            unsigned long* longs = (unsigned long*)data;
            for (unsigned long i = 0; i < items; i++)
            {
                uint32 value = (uint32)longs[i];
                for (uint32 k = 0; k < 4; k++)
                    out.append((uint8)((value >> (8 * k)) & 0xFF));
            }
            offset += (long)items;
        }
        else
        {
            if ((actualFormat != 8) && (actualFormat != 16))
            {
                if (data != NULL)
                    XFree(data);
                out.changeSize(0);
                return false;
            }
            unsigned long bytes = items * (unsigned long)(actualFormat / 8);
            if (bytes > (unsigned long)(X11_CLIP_MAX_BYTES - out.getSize()))
            {
                if (data != NULL)
                    XFree(data);
                out.changeSize(0);
                return false;
            }
            for (unsigned long i = 0; i < bytes; i++)
                out.append((uint8)data[i]);
            offset += (long)(bytes / 4);
        }
        if (data != NULL)
            XFree(data);

        if ((after == 0) || (items == 0))
            break;
    }
    return true;
}

static bool x11ClipIsTextTarget(const x11ClipRequest& request)
{
    return (request.target == cString(GWS_CLIPBOARD_UTF8)) ||
           (request.target == cString(GWS_CLIPBOARD_STRING)) ||
           (request.target == cString(GWS_CLIPBOARD_TEXT)) ||
           (request.target == cString("text/plain;charset=utf-8")) ||
           (request.target == cString("text/plain"));
}

static bool x11ClipIsValidTextProperty(Display* display, const x11ClipRequest& request,
                                       Atom type, int format)
{
    if (!x11ClipIsTextTarget(request))
        return true;
    if (format != 8)
        return false;

    if (request.target == cString(GWS_CLIPBOARD_TEXT))
    {
        return (type == x11ClipAtomOf(display, cString(GWS_CLIPBOARD_UTF8))) ||
               (type == x11ClipAtomOf(display, cString(GWS_CLIPBOARD_STRING))) ||
               (type == x11ClipAtomOf(display, cString("COMPOUND_TEXT")));
    }
    if (request.target == cString("text/plain;charset=utf-8"))
    {
        return (type == request.targetAtom) ||
               (type == x11ClipAtomOf(display, cString(GWS_CLIPBOARD_UTF8)));
    }
    return type == request.targetAtom;
}

// Target names from the packed atoms of a TARGETS reply
static void x11ClipTargetNames(Display* display, const cArray<uint8>& packed, cArray<cString>& names)
{
    names.changeSize(0);
    for (uint32 i = 0; i + 3 < packed.getSize(); i += 4)
    {
        Atom atom = (Atom)((uint32)packed[i] | ((uint32)packed[i + 1] << 8) |
                           ((uint32)packed[i + 2] << 16) | ((uint32)packed[i + 3] << 24));
        names.append(x11ClipNameOf(display, atom));
    }
}

/////////////////////////////////////////////////////////////////////////////
// Requestor

// Report the answer of request 'index' and forget the request
static void x11ClipFinish(uint32 index, bool ok)
{
    cArray<x11ClipRequest>& requests = x11ClipRequests();
    x11ClipRequest request = requests[index];
    requests[index] = requests[requests.getSize() - 1];
    requests.changeSize(requests.getSize() - 1);

    cGwsClipboardReply reply;
    reply.requestId = request.id;
    reply.selection = (uint32)request.selection;
    reply.ok = ok;
    reply.mime = request.target;
    if (ok)
    {
        if (request.target == cString(GWS_CLIPBOARD_TARGETS))
            x11ClipTargetNames(x11GetDisplay().m_display, request.data, reply.targets);
        else
            reply.bytes = request.data;
    }
    cGwsLibraryOs::clipboardReply(reply);
}

// The answer of an owner: the SelectionNotify of one of our requests
void x11ClipOnSelectionNotify(const XSelectionEvent& event)
{
    cArray<x11ClipRequest>& requests = x11ClipRequests();
    int32 index = -1;
    for (uint32 i = 0; i < requests.getSize(); i++)
    {
        bool match = (event.property != None) ? (requests[i].property == event.property) :
            ((requests[i].selAtom == event.selection) && (requests[i].targetAtom == event.target));
        if (!requests[i].notified && match)
        {
            index = (int32)i;
            break;
        }
    }
    if (index < 0)
    {
        // A late SelectionNotify from a timed-out request must not leave its
        // property behind to be mistaken for data on a later request.
        if (event.property != None)
            XDeleteProperty(x11GetDisplay().m_display, event.requestor, event.property);
        return;
    }

    x11ClipRequest& request = requests[(uint32)index];
    request.notified = true;
    if (event.property == None)
    {
        x11ClipFinish((uint32)index, false);
        return;
    }

    Display* display = x11GetDisplay().m_display;
    Atom type = None;
    int format = 0;
    cArray<uint8> data;
    bool read = x11ClipReadProperty(display, event.requestor, event.property, type, format, data);
    XDeleteProperty(display, event.requestor, event.property);
    if (!read)
    {
        x11ClipFinish((uint32)index, false);
        return;
    }

    if (type == x11ClipAtomsOf(display).incr)
    {
        if ((format != 32) || (data.getSize() != 4))
        {
            x11ClipFinish((uint32)index, false);
            return;
        }
        // The size hint is not needed: the chunks end with a zero length one
        request.incr = true;
        request.data.changeSize(0);
        request.dataType = None;
        request.dataFormat = 0;
        request.deadline = cGwsLibrary::nowMs() + X11_CLIP_TIMEOUT_MS;
        return;
    }
    if (!x11ClipIsValidTextProperty(display, request, type, format))
    {
        x11ClipFinish((uint32)index, false);
        return;
    }
    request.dataType = type;
    request.dataFormat = format;
    request.data = data;
    x11ClipFinish((uint32)index, true);
}

// One chunk of an INCR answer (PropertyNewValue on the hidden window)
bool x11ClipOnIncrChunk(const XPropertyEvent& event)
{
    cArray<x11ClipRequest>& requests = x11ClipRequests();
    for (uint32 i = 0; i < requests.getSize(); i++)
    {
        if (!requests[i].incr || (requests[i].property != event.atom))
            continue;

        Display* display = x11GetDisplay().m_display;
        Atom type = None;
        int format = 0;
        cArray<uint8> chunk;
        bool read = x11ClipReadProperty(display, g_clipWindow, event.atom, type, format, chunk);
        XDeleteProperty(display, g_clipWindow, event.atom);
        if (!read || !x11ClipIsValidTextProperty(display, requests[i], type, format))
        {
            x11ClipFinish(i, false);
            return true;
        }
        if (requests[i].dataType == None)
        {
            requests[i].dataType = type;
            requests[i].dataFormat = format;
        }
        else if ((requests[i].dataType != type) || (requests[i].dataFormat != format))
        {
            x11ClipFinish(i, false);
            return true;
        }
        if (chunk.getSize() == 0)
        {
            x11ClipFinish(i, true);
            return true;
        }
        if (requests[i].data.getSize() > (X11_CLIP_MAX_BYTES - chunk.getSize()))
        {
            x11ClipFinish(i, false);
            return true;
        }
        requests[i].data.append(chunk);
        requests[i].deadline = cGwsLibrary::nowMs() + X11_CLIP_TIMEOUT_MS;
        return true;
    }
    return false;
}


// Forget the requests and the interned atoms of this connection (library close)
void x11ClipForgetRequests()
{
    if (g_clipRequests != NULL)
        g_clipRequests->changeSize(0);
    g_clipAtomsReady = false;
}

// Fail the requests nobody answered (called by the pump)
void x11ClipboardTick()
{
    x11ClipOwnerTick();
    if ((g_clipRequests == NULL) || g_clipRequests->isEmpty())
        return;
    uint64 now = cGwsLibrary::nowMs();
    uint32 i = 0;
    while (i < g_clipRequests->getSize())
    {
        if (((*g_clipRequests)[i].deadline <= now))
            x11ClipFinish(i, false);   // the last one moved to i: do not advance
        else
            i++;
    }
}


void cGwsLibraryOs::clipboardRequest(uint32 requestId, GwsClipboardSelection selection, const cString& target)
{
    GWS_IMAGE_FORWARD(clipboardRequest(requestId, selection, target));
    cX11Display& d = x11GetDisplay();
    Window window = x11ClipEnsureWindow();
    x11ClipAtoms& atoms = x11ClipAtomsOf(d.m_display);

    // A separate, monotonic property atom per conversion prevents a late
    // SelectionNotify from satisfying a later request for the same target.
    char propertyName[64];
    unsigned long long propertyId = (unsigned long long)g_clipNextPropertyId++;
    if (g_clipNextPropertyId == 0)
        g_clipNextPropertyId = 1;
    snprintf(propertyName, sizeof(propertyName), "GWS_CLIPBOARD_REQUEST_%llu", propertyId);

    x11ClipRequest request;
    request.id = requestId;
    request.selection = selection;
    request.target = target;
    request.selAtom = x11ClipSelectionAtom(d.m_display, selection);
    request.targetAtom = (target == cString(GWS_CLIPBOARD_TARGETS)) ?
        atoms.targets : x11ClipAtomOf(d.m_display, target);
    request.property = XInternAtom(d.m_display, propertyName, False);
    request.dataType = None;
    request.dataFormat = 0;
    request.notified = false;
    request.incr = false;
    request.deadline = cGwsLibrary::nowMs() + X11_CLIP_TIMEOUT_MS;
    x11ClipRequests().append(request);

    XDeleteProperty(d.m_display, window, request.property);
    XConvertSelection(d.m_display, request.selAtom, request.targetAtom, request.property,
                      window, CurrentTime);
    XFlush(d.m_display);
}


// The earliest deadline of a request or of an outgoing transfer (the pump never sleeps past it)
bool x11ClipboardNextDue(uint64& dueMs)
{
    bool found = x11ClipOwnerNextDue(dueMs);
    if (g_clipRequests != NULL)
    {
        for (uint32 i = 0; i < g_clipRequests->getSize(); i++)
        {
            uint64 deadline = (*g_clipRequests)[i].deadline;
            if (!found || (deadline < dueMs))
                dueMs = deadline;
            found = true;
        }
    }
    return found;
}
