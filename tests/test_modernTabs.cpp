/*
 * Copyright (c) 2026, Elad Raz. All rights reserved.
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
 * test_modernTabs.cpp
 *
 * Public-model tests for tab selection, child-view association, reorder
 * requests, drag cancellation, keyboard navigation and narrow-row overflow.
 * These exercise the owner-facing contract without creating native windows.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/keycode.h"
#include "GWS/tabStrip.h"
#include "tests.h"

namespace
{

class cObservedTabs : public cTabView
{
public:
    cObservedTabs() : changes(0), previous(NULL), current(NULL) {}

    virtual void onActiveViewChanged(cWnd* oldView, cWnd* newView)
    {
        ++changes;
        previous = oldView;
        current = newView;
    }

    uint changes;
    cWnd* previous;
    cWnd* current;
};

}

class cTestModernTabs : public cTestObject
{
public:
    void test_viewSelectionAndMove()
    {
        cWnd firstView;
        cWnd secondView;
        cWnd thirdView;
        cObservedTabs tabs;
        TESTS_ASSERT_EQUAL(tabs.addTab(XSTL_STRING("First"), &firstView), (uint)0);
        TESTS_ASSERT_EQUAL(tabs.addTab(XSTL_STRING("Second"), &secondView), (uint)1);
        TESTS_ASSERT_EQUAL(tabs.addTab(XSTL_STRING("Third"), &thirdView), (uint)2);
        TESTS_ASSERT_EQUAL(tabs.getCount(), (uint)3);
        TESTS_ASSERT(tabs.getActiveView() == &firstView);
        TESTS_ASSERT_EQUAL(tabs.changes, (uint)1);
        TESTS_ASSERT(tabs.previous == NULL && tabs.current == &firstView);

        TESTS_ASSERT(tabs.selectTab(1));
        TESTS_ASSERT(tabs.getActiveView() == &secondView);
        TESTS_ASSERT_EQUAL(tabs.changes, (uint)2);
        TESTS_ASSERT(tabs.previous == &firstView && tabs.current == &secondView);
        TESTS_ASSERT(!tabs.selectTab(3));

        // Moving the selected item keeps its view selected and associated.
        TESTS_ASSERT(tabs.moveTab(1, 2));
        TESTS_ASSERT_EQUAL(tabs.getSelected(), (uint)2);
        TESTS_ASSERT(tabs.getActiveView() == &secondView);
        TESTS_ASSERT(tabs.getTab(2).title == XSTL_STRING("Second"));
        TESTS_ASSERT(tabs.moveTab(0, 2));
        TESTS_ASSERT_EQUAL(tabs.getSelected(), (uint)1);
        TESTS_ASSERT(tabs.getActiveView() == &secondView);
        TESTS_ASSERT(!tabs.moveTab(3, 0));

        TESTS_ASSERT(tabs.removeTab(1));
        TESTS_ASSERT(tabs.getActiveView() == &firstView);
        TESTS_ASSERT_EQUAL(tabs.getSelected(), (uint)1);
        TESTS_ASSERT(tabs.previous == &secondView && tabs.current == &firstView);
        TESTS_ASSERT(!tabs.removeTab(9));
    }

    void test_pointerRequestsAndCancellation()
    {
        cTabStrip strip(600, 6, 0, 0, false);
        cTabStrip::cRequest request;
        const int tabX = strip.x(1) + strip.slot / 2;
        strip.pointerDown(tabX, 20);
        strip.pointerUp(tabX, 20);
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT(request.type == cTabStrip::REQUEST_SELECT);
        TESTS_ASSERT_EQUAL(request.index, (uint)1);

        // The threshold-crossing drag proposes a move; the owner applies it.
        const int originX = strip.x(1) + strip.slot / 2;
        const int destinationX = strip.x(3) + strip.slot / 2;
        strip.pointerDown(originX, 20);
        strip.pointerMove(destinationX, 20);
        TESTS_ASSERT(strip.isCaptured() && strip.isDragging());
        TESTS_ASSERT_EQUAL(strip.getDraggedIndex(), (uint)1);
        strip.pointerUp(destinationX, 20);
        TESTS_ASSERT(!strip.isCaptured());
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT(request.type == cTabStrip::REQUEST_MOVE);
        TESTS_ASSERT_EQUAL(request.from, (uint)1);
        TESTS_ASSERT_EQUAL(request.to, (uint)3);

        strip.pointerDown(originX, 20);
        strip.pointerMove(destinationX, 20);
        strip.cancel();
        TESTS_ASSERT(!strip.isCaptured() && !strip.isDragging());
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT(request.type == cTabStrip::REQUEST_CANCELLED);
        TESTS_ASSERT_EQUAL(request.from, (uint)1);
        TESTS_ASSERT_EQUAL(request.to, (uint)3);
        TESTS_ASSERT(!strip.takeRequest(request));

        strip.setActionId(73);
        strip.setLayout(600, 6, 0, 0, true);
        strip.pointerDown(strip.dropdown + 12, 20);
        strip.pointerUp(strip.dropdown + 12, 20);
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT(request.type == cTabStrip::REQUEST_ACTION);
        TESTS_ASSERT_EQUAL(request.actionId, (uint)73);
    }

    void test_overflowAndKeyboard()
    {
        cTabStrip strip(360, 10, 0, 0, false);
        TESTS_ASSERT(strip.overflow);
        TESTS_ASSERT(strip.arrows > 0);
        TESTS_ASSERT(strip.visible < strip.count);
        TESTS_ASSERT(strip.hit(strip.end + 4, 20).action == cTabStrip::NEXT);
        TESTS_ASSERT(strip.hit(strip.end + 4, 44).action == cTabStrip::NONE);

        const uint requestedNext = strip.first + strip.visible;
        strip.pointerDown(strip.end + 4, 20);
        strip.pointerUp(strip.end + 4, 20);
        cTabStrip::cRequest request;
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT(request.type == cTabStrip::REQUEST_SELECT);
        TESTS_ASSERT_EQUAL(request.index, requestedNext);

        TESTS_ASSERT(strip.keyDown(GWS_VK_END));
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT(request.type == cTabStrip::REQUEST_SELECT);
        TESTS_ASSERT_EQUAL(request.index, (uint)9);
        TESTS_ASSERT(strip.keyDown(GWS_VK_TAB));
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT_EQUAL(request.index, (uint)1);
        TESTS_ASSERT(strip.keyDown(GWS_VK_BACK));
        TESTS_ASSERT(strip.takeRequest(request));
        TESTS_ASSERT(request.type == cTabStrip::REQUEST_CLOSE);
        TESTS_ASSERT_EQUAL(request.index, (uint)0);

        cTabStrip empty(0, 0, 0, 0, true);
        TESTS_ASSERT_EQUAL(empty.visible, (uint)0);
        TESTS_ASSERT(empty.hit(0, 20).action == cTabStrip::NONE);
        TESTS_ASSERT(empty.keyDown(GWS_VK_RIGHT));
        TESTS_ASSERT(!empty.takeRequest(request));
    }

    virtual void test()
    {
        test_viewSelectionAndMove();
        test_pointerRequestsAndCancellation();
        test_overflowAndKeyboard();
    }

    virtual cString getName() { return __FILE__; }
};

cTestModernTabs g_globalTestModernTabs;
