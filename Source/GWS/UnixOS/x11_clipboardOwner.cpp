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
 * x11_clipboardOwner.cpp
 *
 * The X11 owner side of the clipboard: SetSelectionOwner on the hidden window, the answers to
 * the SelectionRequests of other clients (INCR for large data, the chunks written on each deletion of the
 * property), the SelectionClear of a lost selection, the event hook of the dispatcher, and the release of
 * the selections at library close. The requestor side is in x11_clipboard.cpp.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/UnixOS/x11Internal.h"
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
#include "GWS/imageBackend.h"

#include <X11/Xatom.h>
#include <stdio.h>
#include <string.h>

// A transfer this process answers, until its last (zero length) chunk is written
// Data larger than this is sent with INCR (also the largest property a single reply holds)
#define X11_CLIP_INCR_THRESHOLD  (196608u)
// The size of one INCR chunk, well below the server's maximum request size
#define X11_CLIP_CHUNK           (65536u)

struct x11ClipOutgoing
{
    Window requestor;
    Atom property;
    Atom target;
    cArray<uint8> bytes;
    uint32 offset;
    // Give up when the requestor stops deleting the property by then
    uint64 deadline;
};

// An INCR requestor that does not delete the chunk within this time is dropped
#define X11_CLIP_OUT_TIMEOUT_MS  (10000u)

// The server time at which each selection was acquired (ICCCM: never CurrentTime)
static Time g_clipOwnTime[2] = { CurrentTime, CurrentTime };
static Atom g_clipTimeAtom = None;

static cArray<x11ClipOutgoing>*        g_clipOutgoing = NULL;

static cArray<x11ClipOutgoing>& x11ClipOutgoingList()
{
    if (g_clipOutgoing == NULL)
        g_clipOutgoing = new cArray<x11ClipOutgoing>();
    return *g_clipOutgoing;
}

/////////////////////////////////////////////////////////////////////////////
// Owner

static Bool x11ClipTimePredicate(Display*, XEvent* event, XPointer)
{
    return (event->type == PropertyNotify) && (event->xproperty.window == g_clipWindow) &&
           (event->xproperty.atom == g_clipTimeAtom);
}

// A real server time: the timestamp of the PropertyNotify of an empty property change (ICCCM 2.1).
// The events of the queue other than that one stay queued in order.
static Time x11ClipServerTime(Display* display)
{
    if (g_clipTimeAtom == None)
        g_clipTimeAtom = XInternAtom(display, "GWS_CLIPBOARD_TIME", False);
    XChangeProperty(display, g_clipWindow, g_clipTimeAtom, XA_STRING, 8, PropModeAppend, NULL, 0);
    XEvent event;
    XIfEvent(display, &event, x11ClipTimePredicate, NULL);
    return event.xproperty.time;
}

// Stop watching a requestor when no transfer to it remains
static void x11ClipUnwatch(Display* display, Window requestor)
{
    if (requestor == g_clipWindow)
        return;
    cArray<x11ClipOutgoing>& transfers = x11ClipOutgoingList();
    for (uint32 i = 0; i < transfers.getSize(); i++)
    {
        if (transfers[i].requestor == requestor)
            return;
    }
    XSelectInput(display, requestor, NoEventMask);
}

// Write the next INCR chunk of an outgoing transfer (after the requestor deleted the property)
static void x11ClipNextChunk(Display* display, uint32 index)
{
    cArray<x11ClipOutgoing>& transfers = x11ClipOutgoingList();
    x11ClipOutgoing& transfer = transfers[index];
    uint32 remaining = transfer.bytes.getSize() - transfer.offset;
    if (remaining == 0)
    {
        XChangeProperty(display, transfer.requestor, transfer.property, transfer.target,
                        8, PropModeReplace, NULL, 0);
        Window requestor = transfer.requestor;
        transfers[index] = transfers[transfers.getSize() - 1];
        transfers.changeSize(transfers.getSize() - 1);
        x11ClipUnwatch(display, requestor);
        return;
    }

    uint32 count = (remaining < X11_CLIP_CHUNK) ? remaining : X11_CLIP_CHUNK;
    XChangeProperty(display, transfer.requestor, transfer.property, transfer.target,
                    8, PropModeReplace, transfer.bytes.getBuffer() + transfer.offset, (int)count);
    transfer.offset += count;
    transfer.deadline = cGwsLibrary::nowMs() + X11_CLIP_OUT_TIMEOUT_MS;
}

// Forget the transfers whose requestor vanished (window == None: the timed out ones)
static void x11ClipDropTransfers(Window window, bool expired)
{
    cArray<x11ClipOutgoing>& transfers = x11ClipOutgoingList();
    uint64 now = cGwsLibrary::nowMs();
    uint32 i = 0;
    while (i < transfers.getSize())
    {
        bool drop = expired ? (transfers[i].deadline <= now) : (transfers[i].requestor == window);
        if (!drop)
        {
            i++;
            continue;
        }
        Window requestor = transfers[i].requestor;
        transfers[i] = transfers[transfers.getSize() - 1];
        transfers.changeSize(transfers.getSize() - 1);
        if (expired)
            x11ClipUnwatch(x11GetDisplay().m_display, requestor);
    }
}

// Drop the INCR transfers nobody continues (called by the pump)
void x11ClipOwnerTick()
{
    if ((g_clipOutgoing != NULL) && !g_clipOutgoing->isEmpty())
        x11ClipDropTransfers(None, true);
}

// The earliest deadline of an outgoing transfer
bool x11ClipOwnerNextDue(uint64& dueMs)
{
    if ((g_clipOutgoing == NULL) || g_clipOutgoing->isEmpty())
        return false;
    dueMs = (*g_clipOutgoing)[0].deadline;
    for (uint32 i = 1; i < g_clipOutgoing->getSize(); i++)
    {
        if ((*g_clipOutgoing)[i].deadline < dueMs)
            dueMs = (*g_clipOutgoing)[i].deadline;
    }
    return true;
}

// Answer a SelectionRequest of another client
static void x11ClipAnswer(const XSelectionRequestEvent& request)
{
    Display* display = x11GetDisplay().m_display;
    x11ClipAtoms& atoms = x11ClipAtomsOf(display);

    XSelectionEvent reply;
    memset(&reply, 0, sizeof(reply));
    reply.type = SelectionNotify;
    reply.display = request.display;
    reply.requestor = request.requestor;
    reply.selection = request.selection;
    reply.target = request.target;
    reply.time = request.time;
    reply.property = None;

    GwsClipboardSelection selection = GWS_SELECTION_CLIPBOARD;
    // An obsolete client gives no property: the target name serves as one
    Atom property = (request.property != None) ? request.property : request.target;
    if (x11ClipSelectionOf(display, request.selection, selection))
    {
        if (request.target == atoms.targets)
        {
            cArray<cString> names;
            cGwsLibraryOs::clipboardOwnedTargets(selection, names);
            if (names.getSize() > 0)
            {
                cArray<long> atomValues;
                atomValues.append((long)atoms.timestamp);
                for (uint32 i = 0; i < names.getSize(); i++)
                    atomValues.append((long)x11ClipAtomOf(display, names[i]));
                XChangeProperty(display, request.requestor, property, XA_ATOM, 32, PropModeReplace,
                                (unsigned char*)atomValues.getBuffer(), (int)atomValues.getSize());
                reply.property = property;
            }
        }
        else if (request.target == atoms.timestamp)
        {
            if (g_clipClaimed[(uint32)selection] && (g_clipOwnTime[(uint32)selection] != CurrentTime))
            {
                long stamp = (long)g_clipOwnTime[(uint32)selection];
                XChangeProperty(display, request.requestor, property, XA_INTEGER, 32, PropModeReplace,
                                (unsigned char*)&stamp, 1);
                reply.property = property;
            }
        }
        else if (request.target == atoms.multiple)
        {
            // Not supported: refused (property None), the requestor falls back to single conversions
        }
        else
        {
            cArray<uint8> bytes;
            cString name = x11ClipNameOf(display, request.target);
            if (cGwsLibraryOs::clipboardOwnedBytes(selection, name, bytes))
            {
                if (bytes.getSize() <= X11_CLIP_INCR_THRESHOLD)
                {
                    XChangeProperty(display, request.requestor, property, request.target, 8,
                                    PropModeReplace, bytes.getBuffer(), (int)bytes.getSize());
                }
                else
                {
                    // INCR: the size first, then one chunk per deletion of the property
                    if (request.requestor != g_clipWindow)
                        XSelectInput(display, request.requestor, PropertyChangeMask | StructureNotifyMask);
                    long size = (long)bytes.getSize();
                    XChangeProperty(display, request.requestor, property, atoms.incr, 32,
                                    PropModeReplace, (unsigned char*)&size, 1);
                    x11ClipOutgoing transfer;
                    transfer.requestor = request.requestor;
                    transfer.property = property;
                    transfer.target = request.target;
                    transfer.bytes = bytes;
                    transfer.offset = 0;
                    transfer.deadline = cGwsLibrary::nowMs() + X11_CLIP_OUT_TIMEOUT_MS;
                    x11ClipOutgoingList().append(transfer);
                }
                reply.property = property;
            }
        }
    }

    XSendEvent(display, request.requestor, False, NoEventMask, (XEvent*)&reply);
    XFlush(display);
}

// The requestor deleted the property of an outgoing INCR transfer: send the next chunk
static bool x11ClipOnDelete(const XPropertyEvent& event)
{
    cArray<x11ClipOutgoing>& transfers = x11ClipOutgoingList();
    for (uint32 i = 0; i < transfers.getSize(); i++)
    {
        if ((transfers[i].requestor == event.window) && (transfers[i].property == event.atom))
        {
            x11ClipNextChunk(x11GetDisplay().m_display, i);
            return true;
        }
    }
    return false;
}

/////////////////////////////////////////////////////////////////////////////
// Event hooks (called by the dispatcher of x11_app.cpp)

bool x11ClipboardEvent(const XEvent& event)
{
    switch (event.type)
    {
    case SelectionRequest:
        if ((g_clipWindow == None) || (event.xselectionrequest.owner != g_clipWindow))
            return false;
        x11ClipAnswer(event.xselectionrequest);
        return true;

    case DestroyNotify:
        {
            // A requestor of an INCR transfer vanished: forget the transfer
            if ((g_clipOutgoing == NULL) || g_clipOutgoing->isEmpty())
                return false;
            bool found = false;
            for (uint32 i = 0; i < g_clipOutgoing->getSize(); i++)
                found |= ((*g_clipOutgoing)[i].requestor == event.xdestroywindow.window);
            if (!found)
                return false;
            x11ClipDropTransfers(event.xdestroywindow.window, false);
        }
        return true;

    case SelectionNotify:
        if ((g_clipWindow == None) || (event.xselection.requestor != g_clipWindow))
            return false;
        x11ClipOnSelectionNotify(event.xselection);
        return true;

    case SelectionClear:
        {
            if ((g_clipWindow == None) || (event.xselectionclear.window != g_clipWindow))
                return false;
            GwsClipboardSelection selection = GWS_SELECTION_CLIPBOARD;
            if (!x11ClipSelectionOf(x11GetDisplay().m_display, event.xselectionclear.selection, selection))
                return true;
            Display* display = x11GetDisplay().m_display;
            Atom atom = x11ClipSelectionAtom(display, selection);
            if (XGetSelectionOwner(display, atom) != g_clipWindow)
            {
                g_clipClaimed[(uint32)selection] = false;
                cGwsLibraryOs::clipboardLost(selection);
            }
        }
        return true;

    case PropertyNotify:
        if (event.xproperty.state == PropertyNewValue)
        {
            if ((g_clipWindow != None) && (event.xproperty.window == g_clipWindow))
                return x11ClipOnIncrChunk(event.xproperty);
            return false;
        }
        if (event.xproperty.state == PropertyDelete)
            return x11ClipOnDelete(event.xproperty);
        return false;

    default:
        return false;
    }
}
// Give up the selections and forget the transfers (library close; the connection is still open)
void x11ClipboardClose()
{
    if (g_clipWindow != None)
    {
        Display* display = x11GetDisplay().m_display;
        GwsClipboardSelection selections[2] = { GWS_SELECTION_CLIPBOARD, GWS_SELECTION_PRIMARY };
        for (uint32 i = 0; i < 2; i++)
        {
            if (!g_clipClaimed[i])
                continue;
            Atom atom = x11ClipSelectionAtom(display, selections[i]);
            if (XGetSelectionOwner(display, atom) == g_clipWindow)
                XSetSelectionOwner(display, atom, None, CurrentTime);
        }
        XDestroyWindow(display, g_clipWindow);
        XFlush(display);
    }
    g_clipWindow = None;
    g_clipClaimed[0] = false;
    g_clipClaimed[1] = false;
    x11ClipForgetRequests();
    if (g_clipOutgoing != NULL)
        g_clipOutgoing->changeSize(0);
}


/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs: the clipboard seam

void cGwsLibraryOs::clipboardOwn(GwsClipboardSelection selection)
{
    GWS_IMAGE_FORWARD(clipboardOwn(selection));
    cX11Display& d = x11GetDisplay();
    Window window = x11ClipEnsureWindow();
    Atom atom = x11ClipSelectionAtom(d.m_display, selection);
    Time stamp = x11ClipServerTime(d.m_display);
    XSetSelectionOwner(d.m_display, atom, window, stamp);
    XFlush(d.m_display);
    // Ownership is verified: the request fails when another client took the selection meanwhile
    bool owner = (XGetSelectionOwner(d.m_display, atom) == window);
    g_clipOwnTime[(uint32)selection] = owner ? stamp : (Time)CurrentTime;
    g_clipClaimed[(uint32)selection] = owner;
    if (!owner)
        cGwsLibraryOs::clipboardLost(selection);
}

// Verify the native owner synchronously. SelectionClear is asynchronous, so the
// portable 'owned' flag can still be true after another client took the selection.
bool x11ClipboardVerifyOwner(GwsClipboardSelection selection)
{
    if (g_clipWindow == None)
        return false;
    cX11Display& d = x11GetDisplay();
    Atom atom = x11ClipSelectionAtom(d.m_display, selection);
    bool owner = (XGetSelectionOwner(d.m_display, atom) == g_clipWindow);
    if (!owner && g_clipClaimed[(uint32)selection])
    {
        g_clipClaimed[(uint32)selection] = false;
        cGwsLibraryOs::clipboardLost(selection);
    }
    return owner;
}

void cGwsLibraryOs::clipboardRelease(GwsClipboardSelection selection)
{
    GWS_IMAGE_FORWARD(clipboardRelease(selection));
    g_clipClaimed[(uint32)selection] = false;
    if (g_clipWindow == None)
        return;
    cX11Display& d = x11GetDisplay();
    Atom atom = x11ClipSelectionAtom(d.m_display, selection);
    if (XGetSelectionOwner(d.m_display, atom) == g_clipWindow)
        XSetSelectionOwner(d.m_display, atom, None, CurrentTime);
    XFlush(d.m_display);
}
