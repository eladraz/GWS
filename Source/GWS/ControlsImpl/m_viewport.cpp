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

#include "GWS/gwsPrecompiled.h"
/*
 * m_viewport.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/package.h"
#include "GWS/wnd.h"
#include "GWS/view.h"
#include "GWS/viewport.h"
#include "GWS/scrollbar.h"
#include "GWS/ControlsImpl/m_viewport.h"

void cNormalViewport::createViewport(cView& viewport)
{
    // Create the wrapper window if needed (Not transparent, resize, etc...)
    cNormalViewContext* newContext = new cNormalViewContext();
    cSmartPtr<cPackage> context((cPackage*)newContext);
    viewport.setContext(context);

    cNormalViewDecorationWindow* decorationWindow = new
            cNormalViewDecorationWindow(&viewport);
    newContext->setDecorationWindow(decorationWindow); // Safe from memory leaks

    decorationWindow->create(viewport.getCreateDisplay(),
                             viewport.getCreateParent(),
                             viewport.getCreateWindowName(),
                             viewport.getCreateWindowRectangle(),
                             viewport.getCreateBackgroundColor(),
                             viewport.getCreateWindowFlags());

    // Create the main window
    cWnd::WindowFlags newFlags = viewport.getCreateWindowFlags();
    newFlags = newFlags | cWnd::GWS_WNDFLAGS_CHILD;
    newFlags = newFlags & (~(cWnd::GWS_WNDFLAGS_APPLICATION));
    newFlags = newFlags & (~(cWnd::GWS_WNDFLAGS_WINDOW_BORDER));
    cRect newRect = getMainWindowRect(viewport,
                                      viewport.getCreateWindowRectangle());
    newRect.normalizeRect();
    ((cWnd&)viewport).create(viewport.getCreateDisplay(),
                             decorationWindow,
                             viewport.getCreateWindowName(),
                             newRect,
                             viewport.getCreateBackgroundColor(),
                             newFlags);

    // Create and update the scrolling
    changeScrollSize(viewport);
}

void cNormalViewport::changeScrollSize(cView& viewport)
{
    // Test the validation of the viewport
    ASSERT(viewport.getContext()->getType() == PACKAGE_VIEWPORT_NORMALPACK);

    // Update the visible size of the viewport...
    cRect newRect = getMainWindowRect(viewport,
                                      viewport.getCreateWindowRectangle());
    newRect.normalizeRect();

    cNormalViewContext* context = (cNormalViewContext*)
                                        (viewport.getContext().getPointer());
    // Keep the wrapper at the externally requested bounds and lay out its
    // viewport child at a local origin inside the wrapper.
    context->getDecorationWindow()->setWindowRect(
        viewport.getCreateWindowRectangle());
    viewport.cWnd::setWindowRect(newRect);

    // Create/remove the scroll bars
    regenerateScrolling(viewport);

    // Update the range of the scrolling.
    guint horizontalMaximum = 0;
    if (context->getHScroll() != NULL)
    {
        if (viewport.getViewportWidth() > newRect.getWidth())
            horizontalMaximum = viewport.getViewportWidth() - newRect.getWidth();
        context->getHScroll()->setScrollMax(horizontalMaximum);
    }

    guint verticalMaximum = 0;
    if (context->getVScroll() != NULL)
    {
        if (viewport.getViewportHeight() > newRect.getHeight())
            verticalMaximum = viewport.getViewportHeight() - newRect.getHeight();
        context->getVScroll()->setScrollMax(verticalMaximum);
    }

    // Clamp the live scroll offset when a resize shrinks a range or removes a bar.
    gint x = context->getHScroll() != NULL ? viewport.getScrollX() : 0;
    gint y = context->getVScroll() != NULL ? viewport.getScrollY() : 0;
    if (x > (gint)horizontalMaximum) x = (gint)horizontalMaximum;
    if (y > (gint)verticalMaximum) y = (gint)verticalMaximum;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    viewport.scrollTo(x, y);
}

void cNormalViewport::showViewport(cView& viewport, const cPoint& pt)
{
    // Call to the rectangle function
    showViewport(viewport, cRect(pt, pt));
}

void cNormalViewport::showViewport(cView& viewport, const cRect& rect)
{
    // Test the validation of the viewport
    ASSERT(viewport.getContext()->getType() == PACKAGE_VIEWPORT_NORMALPACK);

    // Get the current scrolling location (cWnd::scrollTo members)
    gint xScroll = viewport.getScrollX();
    gint yScroll = viewport.getScrollY();

    // Test to see whether the scrolling
    bool shouldUpdate = false;

    // Get the visible position of the main-window.
    const cRect& clientRect = viewport.getClientRect();
    guint clientWidth  = clientRect.getWidth();
    guint clientHeight = clientRect.getHeight();

    // Test whether the point is within the visible range
    if (rect.getUpperLeftX() < xScroll)
    {
        // The rectangle is invisible and it's at the left side
        xScroll = rect.getUpperLeftX();
        shouldUpdate = true;
    } else
    if (((rect.getBottomRightX() - xScroll) > (gint)(clientWidth)) ||
        ((rect.getUpperLeftX() - xScroll) > (gint)(clientWidth)))
    {
        // The caret is invisible and it's at the right side
        xScroll = rect.getBottomRightX() - clientWidth;
        shouldUpdate = true;
    }

    /* Calculate the scrolling for the Y-axis*/
    if ((rect.getUpperLeftY()) < yScroll)
    {
        // The rectangle is invisible and it's at the left side
        yScroll = rect.getUpperLeftY();
        shouldUpdate = true;
    } else
    if (((rect.getBottomRightY() - yScroll) > (gint)(clientHeight)) ||
        ((rect.getUpperLeftY() - yScroll) > (gint)(clientHeight)))
    {
        // The caret is invisible and it's at the right side
        yScroll = rect.getBottomRightY() - clientHeight;
        shouldUpdate = true;
    }

    if (shouldUpdate)
    {
        // This will cause the scroll-bars to be sets to their right
        // position. (The function is virtual)
        viewport.scrollTo(xScroll, yScroll);
    }
}

void cNormalViewport::scrollChange(cView& viewport,
                                   gint x, gint y)
{
    // Test the validation of the viewport
    ASSERT(viewport.getContext()->getType() == PACKAGE_VIEWPORT_NORMALPACK);
    // Get the context
    cNormalViewContext* context = (cNormalViewContext*)
                                        (viewport.getContext().getPointer());

    // Change the scrolling position
    if (context->getVScroll() != NULL)
    {
        context->getVScroll()->setScrollPos(y, false);
    }

    if (context->getHScroll() != NULL)
    {
        context->getHScroll()->setScrollPos(x, false);
    }
}

cRect cNormalViewport::getMainWindowRect(const cView& viewport,
                                         const cRect& rect)
{
    const gint width = (gint)rect.getWidth();
    const gint height = (gint)rect.getHeight();

    bool shouldCreateVerticalScroll;
    bool shouldCreateHorizontalScroll;

    isScrolling((guint)width,
                (guint)height,
                viewport,
                &shouldCreateHorizontalScroll,
                &shouldCreateVerticalScroll);

    gint availableWidth = width;
    gint availableHeight = height;
    if (shouldCreateVerticalScroll)
        availableWidth -= viewport.getViewportSkin()->m_vscrollDefaultWidth;
    if (shouldCreateHorizontalScroll)
        availableHeight -= viewport.getViewportSkin()->m_hscrollDefaultHeight;
    if (availableWidth < 0) availableWidth = 0;
    if (availableHeight < 0) availableHeight = 0;
    return cRect(0, 0, availableWidth, availableHeight);
}

void cNormalViewport::isPrivateScrolling(guint cx, guint cy,
                                         const cView& viewport,
                                         bool* shouldGenerateHorizontal,
                                         bool* shouldGenerateVertical)
{
    ASSERT(shouldGenerateHorizontal != NULL);
    ASSERT(shouldGenerateVertical != NULL);

    // Assumes no scrolling!
    *shouldGenerateVertical = false;
    *shouldGenerateHorizontal = false;

    // Horizontal scroller
    if (viewport.getViewportFlags() & cView::HorizontalScroller)
    {
        if (viewport.getViewportFlags() & cView::AutomaticHorizontalScroller)
        {
            // Automatic decision according to the size of the window and the
            // size of the viewport.
            if (viewport.getViewportWidth() > cx)
            {
                *shouldGenerateHorizontal = true;
            }
        } else
        {
            *shouldGenerateHorizontal = true;
        }
    }

    // Vertical scroller
    if (viewport.getViewportFlags() & cView::VerticalScroller)
    {
        if (viewport.getViewportFlags() & cView::AutomaticVerticalScroller)
        {
            // Automatic decision according to the size of the window and the
            // size of the viewport.
            if (viewport.getViewportHeight() > cy)
            {
                *shouldGenerateVertical = true;
            }
        } else
        {
            *shouldGenerateVertical = true;
        }
    }
}

void cNormalViewport::isScrolling(guint cx, guint cy,
                                  const cView& viewport,
                                  bool* shouldGenerateHorizontal,
                                  bool* shouldGenerateVertical)
{
    ASSERT(shouldGenerateHorizontal != NULL);
    ASSERT(shouldGenerateVertical != NULL);

    // A minimized/collapsed view has no usable area for a scrollbar.
    if (cx == 0 || cy == 0)
    {
        *shouldGenerateHorizontal = false;
        *shouldGenerateVertical = false;
        return;
    }

    // Temporary variables
    bool hrz;
    bool vrz;

    isPrivateScrolling(cx, cy, viewport, &hrz, &vrz);

    // Should I return now?
    if ((hrz && vrz) || (!hrz && !vrz))
    {
        *shouldGenerateVertical = *shouldGenerateHorizontal = hrz;
        return;
    }

    // I need to generate only one scroll, is this affect the other one?
    if (hrz)
    {
        const guint height = viewport.getViewportSkin()->m_hscrollDefaultHeight;
        isPrivateScrolling(cx, cy > height ? cy - height : 0,
                           viewport, &hrz, &vrz);
        *shouldGenerateHorizontal = hrz;
        *shouldGenerateVertical = vrz;
    } else
    {
        const guint width = viewport.getViewportSkin()->m_vscrollDefaultWidth;
        isPrivateScrolling(cx > width ? cx - width : 0, cy,
                           viewport, &hrz, &vrz);
        *shouldGenerateHorizontal = hrz;
        *shouldGenerateVertical = vrz;
    }
}

void cNormalViewport::regenerateScrolling(cView& viewport)
{
    // Test the validation of the viewport
    ASSERT(viewport.getContext()->getType() == PACKAGE_VIEWPORT_NORMALPACK);

    // Scroll bars live under the decoration, so their bounds use its local origin.
    cRect region = viewport.getCreateWindowRectangle();
    region.normalizeRect();
    region = cRect(0, 0, (gint)region.getWidth(), (gint)region.getHeight());

    bool shouldCreateVerticalScroll;
    bool shouldCreateHorizontalScroll;
    isScrolling(region.getWidth(),
                region.getHeight(),
                viewport,
                &shouldCreateHorizontalScroll,
                &shouldCreateVerticalScroll);

    // Get the context
    cNormalViewContext* context = (cNormalViewContext*)
                                        (viewport.getContext().getPointer());

    // Create the scroll-bars
    if (shouldCreateVerticalScroll)
    {
        const gint width = (gint)region.getWidth();
        gint left = width - (gint)viewport.getViewportSkin()->m_vscrollDefaultWidth;
        gint bottom = (gint)region.getHeight();
        if (shouldCreateHorizontalScroll)
            bottom -= viewport.getViewportSkin()->m_hscrollDefaultHeight;
        if (left < 0) left = 0;
        if (bottom < 1) bottom = 1;
        const cRect scrollRegion(left, 0, width, bottom);
        if (context->getVScroll() != NULL)
            context->getVScroll()->setWindowRect(scrollRegion);
        else
        {
            cScrollBar* vscroll = viewport.getViewportSkin()->createNewScrollBar();
            context->setupVScroll(vscroll);

            vscroll->create(viewport.getCreateDisplay(),
                            context->getDecorationWindow(),
                            viewport.getViewportSkin(),
                            scrollRegion,
                            cScrollBar::ScrollbarVertical,
                            // The increasement for the scrolling
                            viewport.getScrollWidth(),
                            viewport.getScrollHeight(),
                            // The page increasement
                            viewport.getScrollPageWidth(),
                            viewport.getScrollPageHeight());
            vscroll->linkParent(context->getDecorationWindow());
        }
    }
    else context->setupVScroll(NULL);

    if (shouldCreateHorizontalScroll)
    {
        gint right = (gint)region.getWidth();
        gint top = (gint)region.getHeight() -
                   (gint)viewport.getViewportSkin()->m_hscrollDefaultHeight;
        if (shouldCreateVerticalScroll)
            right -= viewport.getViewportSkin()->m_vscrollDefaultWidth;
        if (right < 1) right = 1;
        if (top < 0) top = 0;
        const cRect scrollRegion(0, top, right, (gint)region.getHeight());
        if (context->getHScroll() != NULL)
            context->getHScroll()->setWindowRect(scrollRegion);
        else
        {
            cScrollBar* hscroll = viewport.getViewportSkin()->createNewScrollBar();
            context->setupHScroll(hscroll);

            hscroll->create(viewport.getCreateDisplay(),
                            context->getDecorationWindow(),
                            viewport.getViewportSkin(),
                            scrollRegion,
                            cScrollBar::ScrollbarHorizontal,
                            // The increasement for the scrolling
                            viewport.getScrollWidth(),
                            viewport.getScrollHeight(),
                            // The page increasement
                            viewport.getScrollPageWidth(),
                            viewport.getScrollPageHeight());
            hscroll->linkParent(context->getDecorationWindow());
        }
    }
    else context->setupHScroll(NULL);
}

cNormalViewport::cNormalViewContext::cNormalViewContext() :
    m_vscroll(NULL),
    m_hscroll(NULL),
    m_decorationWindow(NULL)
{
}

cNormalViewport::cNormalViewContext::~cNormalViewContext()
{
    // Destroy the scroll-bar. (It's ok to delete NULL)
    delete m_vscroll;
    delete m_hscroll;
    // Destroy the decoration window
    delete m_decorationWindow;
}

uint32 cNormalViewport::cNormalViewContext::getType() const
{
    return PACKAGE_VIEWPORT_NORMALPACK;
}

void cNormalViewport::cNormalViewContext::setupVScroll(cScrollBar* vscroll)
{
    delete m_vscroll;
    m_vscroll = vscroll;
}

void cNormalViewport::cNormalViewContext::setupHScroll(cScrollBar* hscroll)
{
    delete m_hscroll;
    m_hscroll = hscroll;
}

void cNormalViewport::cNormalViewContext::setDecorationWindow(cWnd* decorationWindow)
{
    delete m_decorationWindow;
    m_decorationWindow = decorationWindow;
}

cScrollBar* cNormalViewport::cNormalViewContext::getVScroll()
{
    return m_vscroll;
}

cScrollBar* cNormalViewport::cNormalViewContext::getHScroll()
{
    return m_hscroll;
}

cWnd* cNormalViewport::cNormalViewContext::getDecorationWindow()
{
    return m_decorationWindow;
}

cNormalViewport::cNormalViewDecorationWindow::cNormalViewDecorationWindow(
                                                      cView* mainWindow) :
    m_mainWindow(mainWindow)
{
    ASSERT(m_mainWindow != NULL);
    // Test the validation of the viewport
    ASSERT(m_mainWindow->getContext()->getType() == PACKAGE_VIEWPORT_NORMALPACK);
}

void cNormalViewport::cNormalViewDecorationWindow::onCommand(
                                                  commandType command,
                                                  cSmartPtr<cPackage> extra)
{
    // Get the context
    ASSERT(m_mainWindow->getContext()->getType() == PACKAGE_VIEWPORT_NORMALPACK);
    cNormalViewContext* context = (cNormalViewContext*)
                                  (m_mainWindow->getContext().getPointer());

    guint x;
    guint y;
    switch (command)
    {
    case GWS_COMMANDS_SCROLLBAR_NOTIFY:
        /* New scrolling position, fix scrolling */
        if (context->getVScroll() != NULL)
        {
            // Align to getScrollHeight() size.
            y = ((context->getVScroll()->getScrollPos() +
                  m_mainWindow->getScrollHeight() - 1) /
                  m_mainWindow->getScrollHeight()) * m_mainWindow->getScrollHeight();
            if (y > context->getVScroll()->getScrollMax())
            {
                y = context->getVScroll()->getScrollMax();
            }
        } else
        {
            y = 0;
        }

        if (context->getHScroll() != NULL)
        {
            x = ((context->getHScroll()->getScrollPos() +
                  m_mainWindow->getScrollWidth() - 1) /
                  m_mainWindow->getScrollWidth()) * m_mainWindow->getScrollWidth();
            if (x > context->getHScroll()->getScrollMax())
            {
                x = context->getHScroll()->getScrollMax();
            }
        } else
        {
            x = 0;
        }

        // Called the based class scrolling, because the scroll bar already
        // update. This function will cause the window to draw itself.
        m_mainWindow->scrollWithoutBars(x,y);

        break;

    default:
        // Call the old handler
        cWnd::onCommand(command, extra);
    }
}
