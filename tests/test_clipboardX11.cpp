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
 * test_clipboardX11.cpp
 *
 * The X11 clipboard between two connections of one process: the library is one client and
 * a raw Xlib connection (the "other application") is the second. The library owns and the raw client
 * requests (text conversions, TARGETS, a 2 MB image/bmp over INCR); the loss of the selection, a missing
 * owner and an unanswered request are checked too. The other direction (the raw client owns, the
 * library's blocking helper receives 2 MB over INCR) is in test_clipboardX11Owner.cpp. Needs an X server
 * (DISPLAY): run under with_xvfb
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <string.h>
#include <unistd.h>

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/stream/ioStream.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/os/os.h"
#include "xStl/except/exception.h"
#include "GWS/event.h"
#include "GWS/clipboard.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/exception.h"
#include "tests.h"

namespace
{

// Size of the bitmap sent both ways (INCR: far above the 192 KB threshold)
const uint32 BITMAP_SIZE = 2 * 1024 * 1024;

// The bytes of a C string literal, no terminator
cArray<uint8> bytesOf(const char* text, uint32 length)
{
    cArray<uint8> out;
    for (uint32 i = 0; i < length; i++)
        out.append((uint8)text[i]);
    return out;
}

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

// The second connection (the other application) and its window
Display* g_raw = NULL;
Window g_rawWindow = None;

// Read a whole property of the raw connection (pieces of 256 KB); format 32 as 4 bytes per item
bool rawRead(Window window, Atom property, Atom& type, cArray<uint8>& out)
{
    out.changeSize(0);
    type = None;
    long offset = 0;
    for (;;)
    {
        Atom actualType = None;
        int format = 0;
        unsigned long items = 0;
        unsigned long after = 0;
        unsigned char* data = NULL;
        if (XGetWindowProperty(g_raw, window, property, offset, 65536, False, AnyPropertyType,
                               &actualType, &format, &items, &after, &data) != Success)
            return false;
        if (actualType == None)
        {
            if (data != NULL)
                XFree(data);
            return false;
        }
        type = actualType;
        if (format == 32)
        {
            for (unsigned long i = 0; i < items; i++)
            {
                uint32 value = (uint32)((unsigned long*)data)[i];
                for (uint32 k = 0; k < 4; k++)
                    out.append((uint8)((value >> (8 * k)) & 0xFF));
            }
            offset += (long)items;
        }
        else
        {
            unsigned long bytes = items * (unsigned long)(format / 8);
            for (unsigned long i = 0; i < bytes; i++)
                out.append(data[i]);
            offset += (long)(bytes / 4);
        }
        if (data != NULL)
            XFree(data);
        if ((after == 0) || (items == 0))
            return true;
    }
}

// The library pumps and the raw connection reads, until the raw request is answered
bool rawRequest(GwsClipboardSelection selection, const char* target, cArray<uint8>& data,
                bool& incr, bool& ok, cArray<cString>* names = NULL)
{
    Atom selAtom = (selection == GWS_SELECTION_PRIMARY) ? XA_PRIMARY : XInternAtom(g_raw, "CLIPBOARD", False);
    Atom targetAtom = XInternAtom(g_raw, target, False);
    Atom incrAtom = XInternAtom(g_raw, "INCR", False);
    Atom property = XInternAtom(g_raw, "RAW_REPLY", False);
    XSelectInput(g_raw, g_rawWindow, PropertyChangeMask);
    XConvertSelection(g_raw, selAtom, targetAtom, property, g_rawWindow, CurrentTime);
    XFlush(g_raw);

    incr = false;
    ok = false;
    bool done = false;
    uint64 deadline = cGwsLibrary::nowMs() + 5000;
    while (!done)
    {
        cGwsLibrary::pumpEvents(false);
        while (!done && XPending(g_raw))
        {
            XEvent event;
            XNextEvent(g_raw, &event);
            if ((event.type == SelectionNotify) && (event.xselection.requestor == g_rawWindow))
            {
                if (event.xselection.property == None)
                {
                    done = true;
                    break;
                }
                Atom type = None;
                rawRead(g_rawWindow, property, type, data);
                XDeleteProperty(g_raw, g_rawWindow, property);
                if (type == incrAtom)
                {
                    incr = true;
                    data.changeSize(0);
                }
                else
                {
                    ok = true;
                    done = true;
                    if (names != NULL)
                    {
                        names->changeSize(0);
                        for (uint32 i = 0; i + 3 < data.getSize(); i += 4)
                        {
                            Atom atom = (Atom)((uint32)data[i] | ((uint32)data[i + 1] << 8) |
                                               ((uint32)data[i + 2] << 16) | ((uint32)data[i + 3] << 24));
                            char* name = XGetAtomName(g_raw, atom);
                            names->append(cString(name != NULL ? name : ""));
                            if (name != NULL)
                                XFree(name);
                        }
                    }
                }
            }
            else if ((event.type == PropertyNotify) && incr && (event.xproperty.window == g_rawWindow) &&
                     (event.xproperty.atom == property) && (event.xproperty.state == PropertyNewValue))
            {
                Atom type = None;
                cArray<uint8> chunk;
                rawRead(g_rawWindow, property, type, chunk);
                XDeleteProperty(g_raw, g_rawWindow, property);
                if (chunk.getSize() == 0)
                {
                    ok = true;
                    done = true;
                }
                else
                {
                    data.append(chunk);
                }
            }
        }
        if (!done && (cGwsLibrary::nowMs() > deadline))
            return false;
        if (!done)
            cOS::sleepMillisecond(1);
    }
    return true;
}

class cTestClipboardX11 : public cTestObject
{
public:
    // The library owns CLIPBOARD; the raw client requests text and TARGETS
    void test_libraryOwnsText()
    {
        cGwsLibrary::init("");
        const char utf8[] = "h\xC3\xA9llo \xE2\x82\xAC";
        cArray<cGwsClipboardItem> items;
        items.append(cGwsClipboardItem(cString(GWS_CLIPBOARD_UTF8), bytesOf(utf8, sizeof(utf8) - 1)));
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, items);

        cArray<uint8> data;
        bool incr = false;
        bool ok = false;
        TESTS_ASSERT(rawRequest(GWS_SELECTION_CLIPBOARD, "UTF8_STRING", data, incr, ok));
        TESTS_ASSERT(ok);
        TESTS_ASSERT(!incr);
        TESTS_ASSERT(sameBytes(data, bytesOf(utf8, sizeof(utf8) - 1)));

        // STRING: Latin-1, e-acute as one byte, the euro sign as '?'
        const char latin1[] = "h\xE9llo ?";
        TESTS_ASSERT(rawRequest(GWS_SELECTION_CLIPBOARD, "STRING", data, incr, ok));
        TESTS_ASSERT(ok);
        TESTS_ASSERT(sameBytes(data, bytesOf(latin1, sizeof(latin1) - 1)));

        cArray<cString> names;
        TESTS_ASSERT(rawRequest(GWS_SELECTION_CLIPBOARD, "TARGETS", data, incr, ok, &names));
        TESTS_ASSERT(ok);
        bool sawUtf8 = false, sawString = false, sawText = false, sawTargets = false;
        for (uint32 i = 0; i < names.getSize(); i++)
        {
            sawUtf8 |= (names[i] == cString("UTF8_STRING"));
            sawString |= (names[i] == cString("STRING"));
            sawText |= (names[i] == cString("TEXT"));
            sawTargets |= (names[i] == cString("TARGETS"));
        }
        TESTS_ASSERT(sawUtf8 && sawString && sawText && sawTargets);

        cGwsLibrary::releaseClipboard(GWS_SELECTION_CLIPBOARD);
        cGwsLibrary::shutdown();
    }

    // ICCCM: TIMESTAMP answers the (real) acquisition time; MULTIPLE and unknown targets are refused
    void test_timestampAndRefusals()
    {
        cGwsLibrary::init("");
        cArray<cGwsClipboardItem> items;
        items.append(cGwsClipboardItem(cString(GWS_CLIPBOARD_UTF8), bytesOf("abc", 3)));
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, items);

        Atom clipboard = XInternAtom(g_raw, "CLIPBOARD", False);
        Window owner = XGetSelectionOwner(g_raw, clipboard);
        TESTS_ASSERT(owner != None);

        cArray<uint8> data;
        bool incr = false;
        bool ok = false;
        TESTS_ASSERT(rawRequest(GWS_SELECTION_CLIPBOARD, "TIMESTAMP", data, incr, ok));
        TESTS_ASSERT(ok);
        TESTS_ASSERT(data.getSize() == 4);
        uint32 stamp = (uint32)data[0] | ((uint32)data[1] << 8) | ((uint32)data[2] << 16) | ((uint32)data[3] << 24);
        TESTS_ASSERT(stamp != 0);

        TESTS_ASSERT(rawRequest(GWS_SELECTION_CLIPBOARD, "MULTIPLE", data, incr, ok));
        TESTS_ASSERT(!ok);
        TESTS_ASSERT(rawRequest(GWS_SELECTION_CLIPBOARD, "application/x-nonsense", data, incr, ok));
        TESTS_ASSERT(!ok);

        cGwsLibrary::releaseClipboard(GWS_SELECTION_CLIPBOARD);
        cGwsLibrary::shutdown();
    }

    // The library owns CLIPBOARD with a 2 MB bitmap; the raw client receives it over INCR
    void test_libraryOwnsBitmap()
    {
        cGwsLibrary::init("");
        cArray<uint8> bitmap;
        fillBitmap(bitmap);
        cArray<cGwsClipboardItem> items;
        items.append(cGwsClipboardItem(cString(GWS_CLIPBOARD_BMP), bitmap));
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, items);

        cArray<uint8> data;
        bool incr = false;
        bool ok = false;
        TESTS_ASSERT(rawRequest(GWS_SELECTION_CLIPBOARD, "image/bmp", data, incr, ok));
        TESTS_ASSERT(ok);
        TESTS_ASSERT(incr);
        TESTS_ASSERT(sameBytes(data, bitmap));

        cGwsLibrary::releaseClipboard(GWS_SELECTION_CLIPBOARD);
        cGwsLibrary::shutdown();
    }

    // The raw client takes CLIPBOARD: the library gets CLIPBOARD_LOST and no longer owns it
    void test_lost()
    {
        cGwsLibrary::init("");
        cArray<cGwsClipboardItem> items;
        items.append(cGwsClipboardItem(cString(GWS_CLIPBOARD_STRING), bytesOf("x", 1)));
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, items);
        TESTS_ASSERT(cGwsLibrary::ownsClipboard(GWS_SELECTION_CLIPBOARD));

        XSetSelectionOwner(g_raw, XInternAtom(g_raw, "CLIPBOARD", False), g_rawWindow, CurrentTime);
        XFlush(g_raw);

        bool lost = false;
        cGwsEvent event;
        uint64 start = cGwsLibrary::nowMs();
        while (!lost && (cGwsLibrary::nowMs() - start < 3000))
        {
            cGwsLibrary::pumpEvents(false);
            while (cGwsLibrary::getEvent(event))
            {
                if (event.type == GWS_EVENT_CLIPBOARD_LOST)
                {
                    TESTS_ASSERT_EQUAL(event.selection, (uint32)GWS_SELECTION_CLIPBOARD);
                    lost = true;
                }
            }
            cOS::sleepMillisecond(1);
        }
        TESTS_ASSERT(lost);
        TESTS_ASSERT(!cGwsLibrary::ownsClipboard(GWS_SELECTION_CLIPBOARD));

        XSetSelectionOwner(g_raw, XInternAtom(g_raw, "CLIPBOARD", False), None, CurrentTime);
        XFlush(g_raw);
        cGwsLibrary::shutdown();
    }

    // Nobody owns PRIMARY: the blocking helper returns at once with a failed reply
    void test_noOwner()
    {
        cGwsLibrary::init("");
        cGwsClipboardReply reply;
        TESTS_ASSERT(cGwsLibrary::getClipboardData(GWS_SELECTION_PRIMARY, cString("STRING"), reply, 2000));
        TESTS_ASSERT(!reply.ok);
        cGwsLibrary::shutdown();
    }

    // The raw client owns PRIMARY and never answers: the helper times out
    void test_timeout()
    {
        cGwsLibrary::init("");
        XSetSelectionOwner(g_raw, XA_PRIMARY, g_rawWindow, CurrentTime);
        XFlush(g_raw);
        cGwsClipboardReply reply;
        TESTS_ASSERT(!cGwsLibrary::getClipboardData(GWS_SELECTION_PRIMARY, cString("STRING"), reply, 300));
        XSetSelectionOwner(g_raw, XA_PRIMARY, None, CurrentTime);
        XFlush(g_raw);
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        g_raw = XOpenDisplay(NULL);
        if (g_raw == NULL)
        {
            cout << "SKIP: test_clipboardX11: no X display" << endl;
            return;
        }
        g_rawWindow = XCreateSimpleWindow(g_raw, DefaultRootWindow(g_raw), 0, 0, 1, 1, 0, 0, 0);

        test_libraryOwnsText();
        test_timestampAndRefusals();
        test_libraryOwnsBitmap();
        test_lost();
        test_noOwner();
        test_timeout();

        XDestroyWindow(g_raw, g_rawWindow);
        XCloseDisplay(g_raw);
        g_raw = NULL;
        g_rawWindow = None;
    }

    virtual cString getName() { return __FILE__; }
};

cTestClipboardX11 g_globalTestClipboardX11;

}   // namespace
