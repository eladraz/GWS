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

#ifndef __TBA_STL_GWS_MOTIF_CARET_H
#define __TBA_STL_GWS_MOTIF_CARET_H

/*
 * caret.h
 *
 * Display, handle the Motif-Style caret, a black box over the screen with the
 * width and height of text.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/os/os.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/wnd.h"
#include "GWS/caret.h"

/*
 * class cMotifCaret
 *
 * The black-ugly caret. But I like it!
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMotifCaret : public cCaret
{
public:
    /*
     * The default caret setting
     */
    enum {
        // The default relative height of the caret
        CaretDefaultHeight = 100,
        // The default relative width of the caret
        CaretDefaultWidth = 20,
        // The default caret blinking (no-blinking)
        CaretNoBlinking = 0,

        // The dimension of the caret relative calculation
        CaretRelativeCalc = 100,
        // The default font height in pixels in case the programmer forgot to
        // call the 'setCaretSize()' function
        CaretDefaultFontHeight = 10
    };

    /*
     * Constructor. Setup the caret shape.
     *
     * height - The relative height of the caret. The height starts from the end
     *          and height 'height/CaretRelativeCalc'
     * width - The relative width of the caret. The width of the caret starts after
     *         the text and width 'width/CaretRelativeCalc' from the caret size.
     *         The width is calculated by the longest character available ('m')
     * msBlinkTime - The blinking ms count. 0 means no blinking.
     */
    cMotifCaret(const cColor& caretColor,
                guint height = CaretDefaultHeight,
                guint width = CaretDefaultWidth,
                guint msBlinkTime = CaretNoBlinking);

    /*
     * Free all caret resource.
     */
    virtual ~cMotifCaret();

    /*
     * Change the caret window. This function causes the caret to signal the
     * parent window over notification (Like changes). Usually this function
     * should be called after the constructor.
     */
    virtual void setupCaret(const cWnd* parent);

    /*
     * Change the location of the caret into new position.
     */
    virtual void putCaret(const cPoint& pt);

    /*
     * Change the state of the caret to visible.
     */
    virtual void showCaret();

    /*
     * Change the mode of the caret so it will match highlighting text
     *
     * isHighlight - change to true if the caret is over highlight text.
     *               The color of the caret should be change according to
     *               its location
     */
    virtual void highlightCaret(bool isHighlight);

    /*
     * Change the state of the caret to hide.
     */
    virtual void hideCaret();

    /*
     * Draw the caret. Should be called in the request onPaint window function
     */
    virtual void drawCaret(cDC &dc);

    /*
     * Returns the caret average width
     */
    virtual guint getCaretWidth();

    /*
     * Returns the caret average height
     */
    virtual guint getCaretHeight();

    /*
     * Changes the caret size to be match with new font size
     *
     * font - The new font to be use.
     */
    virtual void setCaretSize(const cFont& font);

    /*
     * See cCaret::getBlinkTime and cCaret::blink. The editbox drives the
     * blinking with a timer.
     */
    virtual guint getBlinkTime();
    virtual void blink();

    /*
     * Send PAINT to the parent window in order to refresh the caret rectangle
     */
    void refreshCaret();

private:
    /*
     * Returns the caret rectangle relative to (0,0)
     */
    const cRect getCaretRectangle();

    /* Private members */

    // The color of the caret
    cColor m_caretColor;

    // The caret X position
    gint m_caretX;

    // The caret Y position
    gint m_caretY;

    // The relative height of the caret
    guint m_caretHeight;

    // The relative width of the caret
    guint m_caretWidth;

    // The height of the caret
    guint m_fontHeight;

    // The width of the caret
    guint m_fontWidth;

    // The relative position of the caret inside the text height
    guint m_fontHeightPosition;

    // The timeout for the blinking.
    guint m_milisecondBlink;

    // True if the caret is visible
    bool m_isShow;

    // Is the caret highlighted
    bool m_isHighlight;

    // The parent window pointer. This pointer is setup by the setupCaret.
    // The window pointer will receive notification to draw itself when the
    // caret changes it's state
    const cWnd* m_parent;

    // The state of the blinking, false means that the caret is temporary
    // invisible.
    bool m_isNoBlink;
};

#endif // __TBA_STL_GWS_MOTIF_CARET_H
