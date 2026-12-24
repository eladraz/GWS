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
 * test_clipboardX11Owner.cpp
 *
 * The X11 clipboard, the other direction: a raw Xlib connection (the "other application") owns
 * CLIPBOARD and a thread of this process serves its requests; the library's blocking helper
 * (waitClipboardReply) receives the data: a 2 MB image/bmp over INCR and a text. Needs an X server
 * (DISPLAY): run under with_xvfb
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <string.h>

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/stream/ioStream.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/os/thread.h"
#include "xStl/os/os.h"
#include "GWS/event.h"
#include "GWS/clipboard.h"
#include "GWS/library.h"
#include "tests.h"

namespace
{

// The size of the bitmap (INCR: far above the 192 KB threshold)
const uint32 BITMAP_SIZE = 2 * 1024 * 1024;

bool sameBytes(const cArray<uint8>& a, const cArray<uint8>& b)
{
    if (a.getSize() != b.getSize())
        return false;
    for (uint32 i = 0; i < a.getSize(); i++)
    {
        if (a[i] != b[i])
            return false;
    }
    return true;
}

// The bitmap test pattern
void fillBitmap(cArray<uint8>& bitmap)
{
    bitmap.changeSize(BITMAP_SIZE);
    for (uint32 i = 0; i < bitmap.getSize(); i++)
        bitmap[i] = (uint8)((i * 13) ^ (i >> 9));
}

// The raw client as owner: answers the requests of the library from a thread
struct rawOwner
{
    rawOwner() : ready(false), stop(false), text(false) {}

    volatile bool ready;
    volatile bool stop;
    // false: the payload is the bitmap, true: text (the target is UTF8_STRING)
    bool text;
    cArray<uint8> payload;
    Atom targetAtom;
};

struct rawTransfer
{
    Window requestor;
    Atom property;
    Atom target;
    cArray<uint8> bytes;
    uint32 offset;
};

// Answer a SelectionRequest of the library (the raw owner side, no GWS code)
void rawAnswer(Display* g_raw, rawOwner& owner, cArray<rawTransfer>& transfers, const XSelectionRequestEvent& request)
{
    XSelectionEvent reply;
    memset(&reply, 0, sizeof(reply));
    reply.type = SelectionNotify;
    reply.display = request.display;
    reply.requestor = request.requestor;
    reply.selection = request.selection;
    reply.target = request.target;
    reply.time = request.time;
    reply.property = None;
    Atom property = (request.property != None) ? request.property : request.target;
    Atom targets = XInternAtom(g_raw, "TARGETS", False);
    Atom incr = XInternAtom(g_raw, "INCR", False);
    if (request.target == targets)
    {
        long atoms[1];
        atoms[0] = (long)owner.targetAtom;
        XChangeProperty(g_raw, request.requestor, property, XA_ATOM, 32, PropModeReplace,
                        (unsigned char*)atoms, 1);
        reply.property = property;
    }
    else if (request.target == owner.targetAtom)
    {
        if (owner.payload.getSize() <= 196608)
        {
            XChangeProperty(g_raw, request.requestor, property, request.target, 8, PropModeReplace,
                            owner.payload.getBuffer(), (int)owner.payload.getSize());
        }
        else
        {
            XSelectInput(g_raw, request.requestor, PropertyChangeMask);
            long size = (long)owner.payload.getSize();
            XChangeProperty(g_raw, request.requestor, property, incr, 32, PropModeReplace,
                            (unsigned char*)&size, 1);
            rawTransfer transfer;
            transfer.requestor = request.requestor;
            transfer.property = property;
            transfer.target = request.target;
            transfer.bytes = owner.payload;
            transfer.offset = 0;
            transfers.append(transfer);
        }
        reply.property = property;
    }
    XSendEvent(g_raw, request.requestor, False, NoEventMask, (XEvent*)&reply);
    XFlush(g_raw);
}

// Serve every pending event of the raw owner (never blocks)
void rawServe(Display* g_raw, rawOwner& owner, cArray<rawTransfer>& transfers)
{
    while (XPending(g_raw))
    {
        XEvent event;
        XNextEvent(g_raw, &event);
        if (event.type == SelectionRequest)
        {
            rawAnswer(g_raw, owner, transfers, event.xselectionrequest);
        }
        else if ((event.type == PropertyNotify) && (event.xproperty.state == PropertyDelete))
        {
            for (uint32 i = 0; i < transfers.getSize(); i++)
            {
                rawTransfer& t = transfers[i];
                if ((t.requestor != event.xproperty.window) || (t.property != event.xproperty.atom))
                    continue;
                uint32 remaining = t.bytes.getSize() - t.offset;
                if (remaining == 0)
                {
                    XChangeProperty(g_raw, t.requestor, t.property, t.target, 8, PropModeReplace, NULL, 0);
                    transfers[i] = transfers[transfers.getSize() - 1];
                    transfers.changeSize(transfers.getSize() - 1);
                    break;
                }
                uint32 count = (remaining < 65536) ? remaining : 65536;
                XChangeProperty(g_raw, t.requestor, t.property, t.target, 8, PropModeReplace,
                                t.bytes.getBuffer() + t.offset, (int)count);
                t.offset += count;
                break;
            }
        }
    }
}

// The thread of the raw owner: serves until 'stop'
void* rawOwnerThread(void* args)
{
    rawOwner* owner = (rawOwner*)args;
    Display* display = XOpenDisplay(NULL);
    if (display == NULL)
        return NULL;
    Window window = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 1, 1, 0, 0, 0);
    XSelectInput(display, window, PropertyChangeMask);
    owner->targetAtom = XInternAtom(display, owner->text ? "UTF8_STRING" : "image/bmp", False);
    XSetSelectionOwner(display, XInternAtom(display, "CLIPBOARD", False), window, CurrentTime);
    XFlush(display);
    owner->ready = true;

    cArray<rawTransfer> transfers;
    while (!owner->stop)
    {
        rawServe(display, *owner, transfers);
        cOS::sleepMillisecond(1);
    }
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    return NULL;
}


class cTestClipboardX11Owner : public cTestObject
{
public:
    // The raw client owns CLIPBOARD (a thread serves it); the library's blocking helper receives
    void test_rawOwnsBlocking(bool text, const cArray<uint8>& payload)
    {
        cGwsLibrary::init("");
        cGwsLibrary::releaseClipboard(GWS_SELECTION_CLIPBOARD);

        rawOwner owner;
        owner.text = text;
        owner.payload = payload;
        cThread thread;
        thread.execute(rawOwnerThread, &owner);
        uint64 start = cGwsLibrary::nowMs();
        while (!owner.ready && (cGwsLibrary::nowMs() - start < 3000))
            cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT(owner.ready);

        cGwsClipboardReply reply;
        bool arrived = cGwsLibrary::getClipboardData(GWS_SELECTION_CLIPBOARD,
                                                     cString(text ? "UTF8_STRING" : "image/bmp"),
                                                     reply, 5000);
        owner.stop = true;
        thread.wait();
        TESTS_ASSERT(arrived);
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(sameBytes(reply.bytes, payload));
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        // Without an X server there is nothing to test
        Display* probe = XOpenDisplay(NULL);
        if (probe == NULL)
        {
            cout << "SKIP: test_clipboardX11Owner: no X display" << endl;
            return;
        }
        XCloseDisplay(probe);

        cArray<uint8> text;
        const char message[] = "texte";
        for (uint32 i = 0; i < sizeof(message) - 1; i++)
            text.append((uint8)message[i]);
        test_rawOwnsBlocking(true, text);
        cArray<uint8> bitmap;
        fillBitmap(bitmap);
        test_rawOwnsBlocking(false, bitmap);
    }

    virtual cString getName() { return __FILE__; }
};

cTestClipboardX11Owner g_globalTestClipboardX11Owner;

}   // namespace
