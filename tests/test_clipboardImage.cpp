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
 * test_clipboardImage.cpp
 *
 * The clipboard API on the headless image backend: the same round trips as the X11
 * backend, with no window system. Run with DISPLAY unset (the image backend needs none):
 * XSTL_TEST_FILTER=test_clipboardImage.cpp
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "GWS/event.h"
#include "GWS/clipboard.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/exception.h"
#include "GWS/imageBackend.h"
#include "tests.h"

namespace
{

// Expect the library error 'code' from 'command'
#define TESTS_GWS_THROWS(code, command)                    \
    {                                                      \
        bool thrown_ = false;                              \
        try { command; }                                   \
        catch (cGwsException& e_) {                        \
            thrown_ = (e_.getID() == (uint32)(code));      \
        }                                                  \
        TESTS_ASSERT(thrown_);                             \
    }

// The bytes of a C string literal (escapes allowed, no terminator)
cArray<uint8> bytesOf(const char* text, uint32 length)
{
    cArray<uint8> out;
    for (uint32 i = 0; i < length; i++)
        out.append((uint8)text[i]);
    return out;
}

// true if the two arrays hold the same bytes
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

// One item of a selection
cArray<cGwsClipboardItem> oneItem(const char* target, const cArray<uint8>& bytes)
{
    cArray<cGwsClipboardItem> items;
    items.append(cGwsClipboardItem(cString(target), bytes));
    return items;
}

// The reply of a request, failing the test on a timeout
void replyOf(uint32 requestId, cGwsClipboardReply& reply)
{
    TESTS_ASSERT(cGwsLibrary::waitClipboardReply(requestId, reply, 2000));
    TESTS_ASSERT_EQUAL(reply.requestId, requestId);
}

class cTestClipboardImage : public cTestObject
{
public:
    // The text round trip, UTF8_STRING and STRING with non-ASCII characters
    void test_text()
    {
        cGwsLibrary::init("image");
        // "h" e-acute "llo" euro-sign (UTF-8)
        const char utf8[] = "h\xC3\xA9llo \xE2\x82\xAC";
        cArray<uint8> text = bytesOf(utf8, sizeof(utf8) - 1);
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, oneItem(GWS_CLIPBOARD_UTF8, text));
        TESTS_ASSERT(cGwsLibrary::ownsClipboard(GWS_SELECTION_CLIPBOARD));
        TESTS_ASSERT(!cGwsLibrary::ownsClipboard(GWS_SELECTION_PRIMARY));

        cGwsClipboardReply reply;
        uint32 id = cGwsLibrary::requestClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_UTF8));
        replyOf(id, reply);
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(sameBytes(reply.bytes, text));

        // STRING is Latin-1: e-acute is one byte, the euro sign is not Latin-1 and becomes '?'
        const uint8 latin1[] = { 'h', 0xE9, 'l', 'l', 'o', ' ', '?' };
        cArray<uint8> expected = bytesOf((const char*)latin1, sizeof(latin1));
        id = cGwsLibrary::requestClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_STRING));
        replyOf(id, reply);
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(sameBytes(reply.bytes, expected));
        TESTS_ASSERT(reply.mime == cString(GWS_CLIPBOARD_STRING));

        // TEXT is served as UTF-8 from the UTF8_STRING item
        id = cGwsLibrary::requestClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_TEXT));
        replyOf(id, reply);
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(sameBytes(reply.bytes, text));

        // The conversion the other way: Latin-1 items are served as UTF-8
        const uint8 back[] = { 'c', 'a', 'f', 0xE9 };
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD,
                                      oneItem(GWS_CLIPBOARD_STRING, bytesOf((const char*)back, 4)));
        const char cafe[] = "caf\xC3\xA9";
        id = cGwsLibrary::requestClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_UTF8));
        replyOf(id, reply);
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(sameBytes(reply.bytes, bytesOf(cafe, sizeof(cafe) - 1)));

        cGwsLibrary::releaseClipboard(GWS_SELECTION_CLIPBOARD);
        TESTS_ASSERT(!cGwsLibrary::ownsClipboard(GWS_SELECTION_CLIPBOARD));
        cGwsLibrary::shutdown();
    }

    // TARGETS lists the items and the conversions
    void test_targets()
    {
        cGwsLibrary::init("image");
        cGwsClipboardReply reply;
        uint32 id = cGwsLibrary::requestClipboardTargets(GWS_SELECTION_CLIPBOARD);
        replyOf(id, reply);
        TESTS_ASSERT(!reply.ok);   // nothing owned: no owner, no targets

        cArray<cGwsClipboardItem> items;
        items.append(cGwsClipboardItem(cString(GWS_CLIPBOARD_UTF8), bytesOf("x", 1)));
        items.append(cGwsClipboardItem(cString(GWS_CLIPBOARD_BMP), bytesOf("BM", 2)));
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, items);
        id = cGwsLibrary::requestClipboardTargets(GWS_SELECTION_CLIPBOARD);
        replyOf(id, reply);
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(reply.mime == cString(GWS_CLIPBOARD_TARGETS));
        bool sawTargets = false, sawUtf8 = false, sawString = false, sawText = false, sawBmp = false;
        for (uint32 i = 0; i < reply.targets.getSize(); i++)
        {
            cString name = reply.targets[i];
            sawTargets |= (name == cString(GWS_CLIPBOARD_TARGETS));
            sawUtf8 |= (name == cString(GWS_CLIPBOARD_UTF8));
            sawString |= (name == cString(GWS_CLIPBOARD_STRING));
            sawText |= (name == cString(GWS_CLIPBOARD_TEXT));
            sawBmp |= (name == cString(GWS_CLIPBOARD_BMP));
        }
        TESTS_ASSERT(sawTargets && sawUtf8 && sawString && sawText && sawBmp);
        cGwsLibrary::releaseClipboard(GWS_SELECTION_CLIPBOARD);
        cGwsLibrary::shutdown();
    }

    // A request is answered by the pump: the event carries the id, takeClipboardReply the data
    void test_asynchronous()
    {
        cGwsLibrary::init("image");
        cGwsLibrary::setClipboardData(GWS_SELECTION_PRIMARY, oneItem(GWS_CLIPBOARD_STRING, bytesOf("abc", 3)));
        uint32 id = cGwsLibrary::requestClipboardData(GWS_SELECTION_PRIMARY, cString(GWS_CLIPBOARD_STRING));
        cGwsClipboardReply reply;
        TESTS_ASSERT(!cGwsLibrary::takeClipboardReply(id, reply));   // not answered before a pump

        cGwsEvent event;
        TESTS_ASSERT(cGwsLibrary::waitEvent(event, 1000));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_CLIPBOARD_DATA);
        TESTS_ASSERT_EQUAL(event.requestId, id);
        TESTS_ASSERT_EQUAL(event.selection, (uint32)GWS_SELECTION_PRIMARY);
        TESTS_ASSERT(cGwsLibrary::takeClipboardReply(id, reply));
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(sameBytes(reply.bytes, bytesOf("abc", 3)));
        TESTS_ASSERT(!cGwsLibrary::takeClipboardReply(id, reply));   // taken once

        // The blocking helper drops its own event: nothing is left in the queue
        cGwsLibrary::getClipboardData(GWS_SELECTION_PRIMARY, cString(GWS_CLIPBOARD_STRING), reply, 1000);
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        cGwsLibrary::shutdown();
    }

    // A two megabyte image/bmp is transferred (the X11 backend uses INCR for it)
    void test_bitmap()
    {
        cGwsLibrary::init("image");
        cArray<uint8> bitmap;
        bitmap.changeSize(2 * 1024 * 1024);
        for (uint32 i = 0; i < bitmap.getSize(); i++)
            bitmap[i] = (uint8)((i * 7) ^ (i >> 8));

        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, oneItem(GWS_CLIPBOARD_BMP, bitmap));
        cGwsClipboardReply reply;
        TESTS_ASSERT(cGwsLibrary::getClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_BMP),
                                                   reply, 2000));
        TESTS_ASSERT(reply.ok);
        TESTS_ASSERT(sameBytes(reply.bytes, bitmap));
        cGwsLibrary::shutdown();
    }

    // Another client takes the selection: CLIPBOARD_LOST, the data is gone
    void test_lost()
    {
        cGwsLibrary::init("image");
        cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, oneItem(GWS_CLIPBOARD_STRING, bytesOf("x", 1)));
        cGwsLibrary::setClipboardData(GWS_SELECTION_PRIMARY, oneItem(GWS_CLIPBOARD_STRING, bytesOf("p", 1)));
        cGwsImageBackend::loseClipboard(GWS_SELECTION_CLIPBOARD);

        cGwsEvent event;
        TESTS_ASSERT(cGwsLibrary::waitEvent(event, 1000));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_CLIPBOARD_LOST);
        TESTS_ASSERT_EQUAL(event.selection, (uint32)GWS_SELECTION_CLIPBOARD);
        TESTS_ASSERT(!cGwsLibrary::ownsClipboard(GWS_SELECTION_CLIPBOARD));
        TESTS_ASSERT(cGwsLibrary::ownsClipboard(GWS_SELECTION_PRIMARY));

        // The lost selection answers as having no owner, PRIMARY still serves its data
        cGwsClipboardReply reply;
        TESTS_ASSERT(cGwsLibrary::getClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_STRING),
                                                   reply, 1000));
        TESTS_ASSERT(!reply.ok);
        TESTS_ASSERT(cGwsLibrary::getClipboardData(GWS_SELECTION_PRIMARY, cString(GWS_CLIPBOARD_STRING),
                                                   reply, 1000));
        TESTS_ASSERT(reply.ok);
        cGwsLibrary::shutdown();
    }

    // A wait for a request nobody answers returns false at the timeout (virtual clock)
    void test_timeout()
    {
        cGwsLibrary::init("image");
        cGwsClipboardReply reply;
        TESTS_ASSERT(!cGwsLibrary::waitClipboardReply(4242, reply, 50));
        cGwsLibrary::shutdown();
    }

    // Invalid selections and the library state
    void test_errors()
    {
        TESTS_GWS_THROWS(GWS_ERROR_NOT_INITIALIZED,
            cGwsLibrary::requestClipboardTargets(GWS_SELECTION_CLIPBOARD));
        cGwsLibrary::init("image");
        TESTS_GWS_THROWS(GWS_ERROR_UNSUPPORTED,
            cGwsLibrary::ownsClipboard((GwsClipboardSelection)7));
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        test_text();
        test_targets();
        test_asynchronous();
        test_bitmap();
        test_lost();
        test_timeout();
        test_errors();
    }

    virtual cString getName() { return __FILE__; }
};

cTestClipboardImage g_globalTestClipboardImage;

}   // namespace
