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

#ifndef __TBA_STL_GWS_VIEW_H
#define __TBA_STL_GWS_VIEW_H

/*
 * view.h
 *
 * The cView separate the cWnd class into two portion: The requested window
 * to be constructed and the decoration around it.
 * So far the view handles only the scrolling decoration. Expand/reduced the
 * scrolling according to the window-movement.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/skin.h"
#include "GWS/gwsdef.h"
#include "GWS/commands.h"
#include "GWS/wnd.h"
#include "GWS/color.h"
#include "GWS/viewport.h"
#include "GWS/scrollbar.h"
#include "GWS/package.h"

/*
 * The viewport class makes a window to become a "view". The view is usually a
 * smaller size window and it's has a decoration around him, such as: scrolling
 * bars, maybe some dockable window, etc.
 *
 * The view class handles the following virtual functions/events:
 *   create()
 *   onCreate()
 *   onSize()
 * For all of these functions this class implements the decoration and the main
 * window using the skin and the viewport window factory.
 *
 * In order to inherit the viewport class, the following functions must be
 * implemented:
 *
 * Scrolling functions:
 *   virtual guint getScrollWidth() const = 0;
 *   virtual guint getScrollPageWidth() const = 0;
 *   virtual guint getScrollHeight() const = 0;
 *   virtual guint getScrollPageHeight() const = 0;
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cView : public cWnd
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The flags which are used for the viewport
     */
    enum {
        // The viewport contains horizontal scroller
        HorizontalScroller          = 1,
        // The horizontal scroller will not be automatic shown, only if
        // the size of the window is less than the viewport size.
        // THIS FLAGS MUST BE ENABLED WITH THE HorizontalScroller FLAG!
        AutomaticHorizontalScroller = 2,
        // The viewport contains vertical scroller
        VerticalScroller            = 4,
        // The vertical scroller will not be automatic shown, only if
        // the size of the window is less than the viewport size.
        // THIS FLAGS MUST BE ENABLED WITH THE VerticalScroller FLAG!
        AutomaticVerticalScroller   = 8
    } flags;
    typedef uint32 ViewportFlags;

    /*
     * Setup the view class. The default behavior is the cNormalViewport which
     * creates normal window scrolling and dockables.
     *
     * viewport - Which device to be use for arranging the decorations.
     */
    cView(cSmartPtr<cViewport> viewport = cSmartPtr<cViewport>(NULL));

    /*
     * Overwrite the default behavior of the create function. The function
     * adds decoration to the window according to the attributes.
     * If the derived class uses the cWnd::create function (which takes only
     * one flags) then the decoration will not be enabled.
     *
     * See cWnd::create for the parameters list.
     *
     * skin          - The skin to be used for creating the scrolling/docking
     *                 window.
     * viewportFlags - The flags for the viewport window
     *
     * Throws exception (FAILED) if the window creation is failed.
     */
    void create(const cDisplay&  display,
                const cWnd*      parent,
                const cString&   windowName,
                const cRect&     region,
                const cColor&    background,
                WindowFlags      windowFlags,
                cSmartPtr<cSkin> skin,
                ViewportFlags    viewportFlags);

    /*
     * Resize/reposition the complete view: decoration, viewport, and scrolling.
     * Unlike cWnd::setWindowRect(), this updates the viewport's stored bounds
     * and asks the viewport arranger to lay out its child windows.
     */
    virtual void setWindowRect(const cRect& rect);

    /*
     * Change the logical size for the viewport. The scrolling will be changed
     * according to this value.
     *
     * cx - The width of the viewport
     * cy - The height of the viewport
     */
    void changeViewportSize(guint cx, guint cy);

    /*
     * Change the viewport scrolling so a portion from it will be visible.
     *
     * pt   - The point which will need to be in the visible range of the
     *        viewport.
     * rect - The rectangle which will need to be in the visible range of
     *        the viewport.
     */
    void showViewport(const cPoint& pt);
    void showViewport(const cRect& rect);

    /*
     * Overwrite the default behavior of cWnd::scrollTo and change the scroll
     * bar (or other view decoration) to indicate a new scroll location
     *
     * x - The new x axis scroll
     * y - The new y axis scroll
     */
    virtual void scrollTo(gint x, gint y);

    /*
     * Change the scrolling position without notifying the viewport and changing
     * the scrollers/decoration the purpose of this function is to allow viewport
     * to change the scrolling when the scrollers are pressed.
     * NOTE:
     *   This function should be protected and used by cViewport class only.
     *
     * x - The new x axis scroll
     * y - The new y axis scroll
     */
    void scrollWithoutBars(gint x, gint y);

    /*
     * Return the width of the entire logical viewport rectangle
     */
    guint getViewportWidth() const;

    /*
     * Return the height of the entire logical viewport rectangle
     */
    guint getViewportHeight() const;

    /*
     * Return the number of pixels for horizontal scrolling
     */
    virtual guint getScrollWidth() const = 0;

    /*
     * Return the number of pixels for page horizontal scrolling
     */
    virtual guint getScrollPageWidth() const = 0;

    /*
     * Return the number of pixels for vertical scrolling
     */
    virtual guint getScrollHeight() const = 0;

    /*
     * Return the number of pixels for page vertical scrolling
     */
    virtual guint getScrollPageHeight() const = 0;

//TODO:here.
//protected:
    /*
     * Return the skin object which is used for this viewport object
     */
    cSmartPtr<cSkin> getViewportSkin() const;

    /*
     * Return the viewport flags
     */
    ViewportFlags getViewportFlags() const;

    /*
     * Return the original parent window.
     */
    const cWnd* getCreateParent();

    /*
     * Return the original display object.
     */
    const cDisplay& getCreateDisplay();

    /*
     * Return the current outer rectangle used by the viewport decoration.
     */
    cRect getCreateWindowRectangle() const;

    /*
     * Return the create original window name
     */
    const cString& getCreateWindowName();

    /*
     * Return the create original background color
     */
    const cColor& getCreateBackgroundColor();

    /*
     * Return the create original window-flags
     */
    WindowFlags getCreateWindowFlags();

    /*
     * Change the context of the viewport object
     *
     * context - The new viewport context
     */
    void setContext(cSmartPtr<cPackage> context);

    /*
     * Return the context of the viewport
     */
    cSmartPtr<cPackage> getContext();

protected:
    // The create() original request
    const cWnd* m_parent;
    cDisplay    m_display;
    cString     m_windowName;
    cColor      m_background;
    WindowFlags m_windowFlags;

    // The skin of the viewport
    cSmartPtr<cSkin> m_skin;

private:
    // The viewport object
    cSmartPtr<cViewport> m_viewport;
    // The region for the window as given at the 'create' function
    cRect m_windowRectangle;
    // The width of the viewport
    guint m_viewportWidth;
    // The height of the viewport
    guint m_viewportHeight;
    // The flags for this viewport object
    ViewportFlags m_flags;

    // The viewport object context
    cSmartPtr<cPackage> m_context;
};

#endif // __TBA_STL_GWS_VIEW_H
