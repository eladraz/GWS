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

#ifndef __TBA_STL_GWS_CARET_H
#define __TBA_STL_GWS_CARET_H

/*
 * caret.h
 *
 * Declare level-1 abstract class for the 'caret' concept.
 * The caret is a device which draw a cursor over the screen, in the place of
 * the text. The caret is used by edit-box like windows.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"

/*
 * class cCaret
 *
 * TODO: Look at cMEdit code for usage.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cCaret
{
public:
    /*
     * Virtual destructor
     */
    virtual ~cCaret() {};

    /*
     * Change the caret window. This function causes the caret to signal the
     * parent window over notification (Like changes). Usually this function
     * should be called after the constructor.
     */
    virtual void setupCaret(const cWnd* parent) = 0;

    /*
     * Change the location of the caret into new position.
     */
    virtual void putCaret(const cPoint& pt) = 0;

    /*
     * Change the state of the caret to visible.
     */
    virtual void showCaret() = 0;

    /*
     * Change the mode of the caret so it will match highlighting text
     *
     * isHighlight - change to true if the caret is over highlight text.
     *               The color of the caret should be change according to
     *               it's location
     */
    virtual void highlightCaret(bool isHighlight) = 0;

    /*
     * Change the state of the caret to hide.
     */
    virtual void hideCaret() = 0;

    /*
     * Draw the caret. Should be called in the request onPaint window function
     */
    virtual void drawCaret(cDC &dc) = 0;

    /*
     * Returns the caret average width
     */
    virtual guint getCaretWidth() = 0;

    /*
     * Returns the caret average height
     */
    virtual guint getCaretHeight() = 0;

    /*
     * Changes the caret size to be match with new font size
     *
     * font - The new font to be use.
     */
    virtual void setCaretSize(const cFont& font) = 0;

    /*
     * Returns the blinking interval in milliseconds, 0 when the caret doesn't
     * blink. The window which owns the caret calls blink() at this interval
     * with a timer (cWnd::setTimer), on the GUI thread.
     */
    virtual guint getBlinkTime() { return 0; }

    /*
     * Toggle the caret between visible and temporarily invisible. Called by
     * the window which owns the caret every getBlinkTime() milliseconds.
     */
    virtual void blink() {}
};

#endif // __TBA_STL_GWS_CARET_H
