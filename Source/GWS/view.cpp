/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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
 * view.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"
#include "GWS/viewport.h"
#include "GWS/view.h"
#include "GWS/ControlsImpl/m_viewport.h"

// The initialization order follows the declaration order in view.h.
cView::cView(cSmartPtr<cViewport> viewport/* = NULL*/) :
    m_parent(NULL),
    m_windowFlags(0),
    m_skin(NULL),
    m_viewport(viewport),
    m_viewportWidth(0),
    m_viewportHeight(0),
    m_flags(0),
    m_context(NULL)
{
    // Create the default viewport object if needed
    if (m_viewport.isEmpty())
    {
        // Create the cNormalViewport class
        m_viewport = cSmartPtr<cViewport>(static_cast<cViewport*>(new cNormalViewport()));
    }
}

void cView::create(const cDisplay&  display,
                   const cWnd*      parent,
                   const cString&   windowName,
                   const cRect&     region,
                   const cColor&    background,
                   WindowFlags      windowFlags,
                   cSmartPtr<cSkin> skin,
                   ViewportFlags    viewportFlags)
{
    // Save the window rectangle
    m_windowRectangle = region;
    // Save the skin
    m_skin = skin;
    // Test the skin
    ASSERT(!m_skin.isEmpty());
    // Save the viewport flags
    m_flags = viewportFlags;

    // Save the parent, display
    m_display = display;
    m_parent = parent;
    m_windowName = windowName;
    m_background = background;
    m_windowFlags = windowFlags;

    // Create the scrollbars and other decoration, if required.
    // Create the main window (this) as well.
    m_viewport->createViewport(*this);
}

void cView::setWindowRect(const cRect& rect)
{
    CHECK(hHandle != H_WND_NULL);
    // Keep the wrapper's requested bounds current before the viewport derives
    // its inner editor and scrollbar rectangles from them.
    m_windowRectangle = rect;
    m_viewport->changeScrollSize(*this);
}

void cView::changeViewportSize(guint cx, guint cy)
{
    // Change the viewport perspective.
    m_viewportWidth = cx;
    m_viewportHeight = cy;
    // Change the height and the width of the scroller, reduce the scroller
    // if needed, change the location of the main-window scrolling position
    // if the window is truncated
    m_viewport->changeScrollSize(*this);
}

void cView::showViewport(const cPoint& pt)
{
    m_viewport->showViewport(*this, pt);
}

void cView::showViewport(const cRect& rect)
{
    m_viewport->showViewport(*this, rect);
}

void cView::scrollTo(gint x, gint y)
{
    // Call to cWnd scroll function
    scrollWithoutBars(x,y);
    // Notify the viewport
    m_viewport->scrollChange(*this, x, y);
}

void cView::scrollWithoutBars(gint x, gint y)
{
    // Call to cWnd function
    cWnd::scrollTo(x, y);
}

guint cView::getViewportWidth() const
{
    return m_viewportWidth;
}

guint cView::getViewportHeight() const
{
    return m_viewportHeight;
}

cRect cView::getCreateWindowRectangle() const
{
    return m_windowRectangle;
}

cSmartPtr<cSkin> cView::getViewportSkin() const
{
    return m_skin;
}

cView::ViewportFlags cView::getViewportFlags() const
{
    return m_flags;
}

const cWnd* cView::getCreateParent()
{
    return m_parent;
}

const cDisplay& cView::getCreateDisplay()
{
    return m_display;
}

const cString& cView::getCreateWindowName()
{
    return m_windowName;
}

const cColor& cView::getCreateBackgroundColor()
{
    return m_background;
}

cWnd::WindowFlags cView::getCreateWindowFlags()
{
    return m_windowFlags;
}

void cView::setContext(cSmartPtr<cPackage> context)
{
    m_context = context;
}

cSmartPtr<cPackage> cView::getContext()
{
    return m_context;
}
