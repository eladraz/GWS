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

#ifndef __TBA_CIRCLE_VIEW_WND_H
#define __TBA_CIRCLE_VIEW_WND_H

/*
 * CircleWnd.h
 *
 * Header for the viewport which draws two big triangles.
 * The class tests the viewport object
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/skin.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/view.h"

/*
 * Tests the viewport object. Creates a simple view window.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cCircleWnd : public cView
{
public:
    /*
     * Change the logical dimensions of the viewport
     */
    virtual void onCreate();

    /*
     * Draws two big triangles over the screen, one filled and one outlined.
     *
     * dc - The device content of the drawing window. This object constructed
     *      by the operating system and it should be used for right clipping.
     */
    virtual void onPaint(cDC &dc);

    // Setup the scrolling
    enum {
        ScrollWidth = 5,
        ScrollHeight = 5,
        ScrollPageWidth = 20,
        ScrollPageHeight = 20
    };

    /*
     * Return the number of pixels for horizontal scrolling
     */
    virtual guint getScrollWidth() const;

    /*
     * Return the number of pixels for page horizontal scrolling
     */
    virtual guint getScrollPageWidth() const;

    /*
     * Return the number of pixels for vertical scrolling
     */
    virtual guint getScrollHeight() const;

    /*
     * Return the number of pixels for page vertical scrolling
     */
    virtual guint getScrollPageHeight() const;
};

#endif //__TBA_CIRCLE_VIEW_WND_H
