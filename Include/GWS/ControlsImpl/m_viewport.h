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

#ifndef __TBA_STL_GWS_MVIEWPORT_H
#define __TBA_STL_GWS_MVIEWPORT_H

/*
 * m_viewport.h
 *
 * Defines the cNormalViewport object, which is the standard implementation
 * for the GWS system of the viewport arranger object.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/skin.h"
#include "GWS/gwsdef.h"
#include "GWS/wnd.h"
#include "GWS/viewport.h"
#include "GWS/view.h"

/*
 * Create the window as rectangles. The horizontal scroll-bar is at the bottom
 * of the window and the vertical is from the right (English system).
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cNormalViewport : public cViewport
{
public:
    /*
     * Create the decoration needed for the viewport using the flags of the
     * viewport object, the skin for the viewport, the location of the main
     * window, etc.
     * The function needs to setup the package context (setContext) with the
     * information for the decoration windowing.
     * Creates the main window. The function creates the window according to
     * the decoration settings. The function can (and should) reduce the size
     * of the main-window, change it's shape and more. The function create the
     * 'viewport' window by calling ((cWnd&)viewport).create() function.
     *
     * viewport         - The viewport object
     *
     * Throws exception in case of failure.
     */
    virtual void createViewport(cView& viewport);

    /*
     * Change the size of the viewport. Create/remove scroll bars, update
     * the size of the main-window, viewport-window etc.
     *
     * viewport - The viewport object
     *
     * Throws exception in case of failure.
     */
    virtual void changeScrollSize(cView& viewport);

    /*
     * Change the viewport scrolling so a portion from it will be visible.
     *
     * viewport - The viewport object
     * pt   - The point which will need to be in the visible range of the
     *        viewport.
     * rect - The rectangle which will need to be in the visible range of
     *        the viewport.
     */
    virtual void showViewport(cView& viewport,
                              const cPoint& pt);
    virtual void showViewport(cView& viewport,
                              const cRect& rect);

    /*
     * Notify the viewport that a new scroll location was chosen.
     *
     * x - The new x axis scroll
     * y - The new y axis scroll
     */
    virtual void scrollChange(cView& viewport,
                              gint x,
                              gint y);
private:
    /*
     * The package context for the viewport.
     *
     * Author: Elad Raz <e@eladraz.com>
     */
    class cNormalViewContext : public cPackage {
    public:
        /*
         * Default constructor
         */
        cNormalViewContext();

        /*
         * Destructor.
         */
        virtual ~cNormalViewContext();

        /*
         * Returns the downcast class. (PACKAGE_VIEWPORT_NORMALPACK)
         */
        virtual uint32 getType() const;

        /*
         * Delete the old scroll-bar object and assign new pointer to it
         */
        void setupVScroll(cScrollBar* vscroll);

        /*
         * Delete the old scroll-bar object and assign new pointer to it
         */
        void setupHScroll(cScrollBar* hscroll);

        /*
         * Delete the old decoration window and replace it with new one.
         */
        void setDecorationWindow(cWnd* decorationWindow);

        /*
         * Return the vertical scroll bar.
         * The function return NULL if the vertical scroll bar is not exist
         */
        cScrollBar* getVScroll();

        /*
         * Return the horizontal scroll bar.
         * The function return NULL if the vertical scroll bar is not exist
         */
        cScrollBar* getHScroll();

        /*
         * Return the decoration window
         * The function return NULL if the window is not exist
         */
        cWnd* getDecorationWindow();

    private:
        // The vertical scroll-bar. The object is destroy at destructor.
        cScrollBar* m_vscroll;
        // The horizontal scroll-bar. The object is destroy at destructor.
        cScrollBar* m_hscroll;

        // The decoration window
        cWnd* m_decorationWindow;
    };

    /*
     * This is the decoration window class. The class handles the following
     * things:
     *  - The resize buttons
     *  - The window movement
     *  - The scrollbar notification commands
     *
     * Author: Elad Raz <e@eladraz.com>
     */
    class cNormalViewDecorationWindow : public cWnd
    {
    public:
        /*
         * Default constructor.
         *
         * mainWindow - The window which will be change as a result from the
         *              decoration window changes.
         *
         * Exception will be throws if mainWindow is NULL
         */
        cNormalViewDecorationWindow(cView* mainWindow);

        /*
         * Handles the scrolling commands.
         */
        virtual void onCommand(commandType command, cSmartPtr<cPackage> extra);
    private:
        // The main-window
        cView* m_mainWindow;
    };

    /*
     * Calculate the size of main-window from the rectangle for the total
     * window, the flags, the skin and the viewport object (Needed in order
     * to calculate the number of attached dockable and positions.
     *
     * viewport - The viewport object
     * rect - The total rectangle size
     *
     * Return the rectangle for the main-window.
     */
    cRect getMainWindowRect(const cView& viewport,
                            const cRect& rect);

    /*
     * Return true if the scroll-bars should be generated.
     * NOTE:
     *   The function should be called twice (after scroll-bar correction) if
     *   one of the scroll bar should be generated!
     *
     * cx - The cView::getWindowRectangle() function result.
     * cy - The cView::getWindowRectangle() function result.
     * viewport - The viewport object
     * shouldGenerateHorizontal - Will be filled to true if the horizontal
     *                            scroll-bar is generated
     * shouldGenerateVertical   - Will be filled to true if the vertical
     *                            scroll-bar is generated
     *
     */
    void isPrivateScrolling(guint cx, guint cy,
                            const cView& viewport,
                            bool* shouldGenerateHorizontal,
                            bool* shouldGenerateVertical);

    /*
     * Return true if the scroll-bars should be generated.
     *
     * cx - The cView::getWindowRectangle() function result.
     * cy - The cView::getWindowRectangle() function result.
     * viewport - The viewport object
     * shouldGenerateHorizontal - Will be filled to true if the horizontal
     *                            scroll-bar is generated
     * shouldGenerateVertical   - Will be filled to true if the vertical
     *                            scroll-bar is generated
     *
     */
    void isScrolling(guint cx, guint cy,
                     const cView& viewport,
                     bool* shouldGenerateHorizontal,
                     bool* shouldGenerateVertical);

    /*
     * Regenerate the scrolling (remove or append), change the scrolling
     * sizes.
     *
     * viewport - The viewport object
     */
    void regenerateScrolling(cView& viewport);
};

#endif // __TBA_STL_GWS_MVIEWPORT_H
