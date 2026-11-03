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

#ifndef __TBA_STL_GWS_VIEWPORT_H
#define __TBA_STL_GWS_VIEWPORT_H

/*
 * viewport.h
 *
 * Defines the viewport interface. The viewport is a set of functions which
 * helps the cView class to design the style of the viewport.
 * The GWS-ControlsImpl has a default implementation of the class named
 * cNormalViewport.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/skin.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"
#include "GWS/rect.h"

// Forward declaration for the cView class.
class cView;

/*
 * The cViewport class define how to create the main-window, where to locate the
 * scroll-bars (left-right, bottom-top or whatever), How to dock dockable window
 * and all the things above.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cViewport {
public:
    /*
     * Virtual destructor. Allows multi-inheritance.
     */
    virtual ~cViewport() {};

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
    virtual void createViewport(cView& viewport) = 0;

    /*
     * Change the size of the viewport. Create/remove scroll bars, update
     * the size of the main-window, viewport-window etc.
     *
     * viewport - The viewport object
     *
     * Throws exception in case of failure.
     */
    virtual void changeScrollSize(cView& viewport) = 0;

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
                              const cPoint& pt) = 0;
    virtual void showViewport(cView& viewport,
                              const cRect& rect) = 0;

    /*
     * Notify the viewport that a new scroll location was chosen.
     *
     * x - The new x axis scroll
     * y - The new y axis scroll
     */
    virtual void scrollChange(cView& viewport,
                              gint x,
                              gint y) = 0;
};

#endif // __TBA_STL_GWS_VIEWPORT_H
