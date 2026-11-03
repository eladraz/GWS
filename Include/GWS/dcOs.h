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

#ifndef __TBA_STL_GWS_DCOS_H
#define __TBA_STL_GWS_DCOS_H

/*
 * dcOs.h
 *
 * Declare a standard function for the windowing system. Any OS that wishes to
 * use the GWS library should implement this class.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

// Include files
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/display.h"
#include "GWS/font.h"
#include "GWS/pixmap.h"
#include "GWS/hwnd.h"
#include "GWS/color.h"
#include "GWS/rect.h"
#include "GWS/shapedc.h"
#include "GWS/hdc.h"
#include "GWS/dc.h"

/*
 * class cDcOs
 *
 * Interface for operation-system function which should be implement in order
 * to use the GWS system.
 *
 * TODO list:
 *    - Add clipping
 *    - Remove the window. Drawing can be to the printer as well.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cDcOs {
public:

    /*
     * Create a device context to a window-handle. The context is to the entire
     * window area, including non-client areas.
     *
     * display - The display to be used to locate the window
     * window  - The window to create the DC to.
     *
     * Return device-context handler.
     * Exception will be thrown if the device context cannot be created.
     */
    static H_DC getDC(const cDisplay& display,
                      H_WND window);

    /*
     * Free the device-context handler.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to be released.
     */
    static void release(const cDisplay& display,
                        H_WND window,
                        H_DC dc);

    /*
     * Draws a shape into the device-context. See cShapeDC for more information
     * about shapes
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to be draw the rectangle on.
     * shape   - The shape object to be displayed.
     * origX   - The offset in the X direction
     * origY   - The offset in the Y direction
     */
    static void drawShape(const cDisplay& display,
                          H_WND window,
                          H_DC  dc,
                          const cShapeDC& shape,
                          gint  origX,
                          gint  origY);

    /*
     * Fill up a rectangle with the correct DC foreground color.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to be draw the rectangle on.
     * x1,y1   - The upper left corner.
     * x2,y2   - The bottom right corner.
     */
    static void fillRect(const cDisplay& display,
                         H_WND window,
                         H_DC dc,
                         gint x1, gint y1,
                         gint x2, gint y2);

    /*
     * Draw a rectangle with the correct DC foreground color and line style
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to be draw the rectangle on.
     * x1,y1   - The upper left corner.
     * x2,y2   - The bottom right corner.
     */
    static void drawRect(const cDisplay& display,
                         H_WND window,
                         H_DC dc,
                         gint x1, gint y1,
                         gint x2, gint y2);

    /*
     * Draw a line from (x1,y1) to (x2,y2) in the device context
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to be draw the line to
     * x1,y1   - The first point
     * x2,y2   - The second point
     */
    static void line(const cDisplay& display,
                     H_WND window,
                     H_DC dc,
                     gint x1, gint y1,
                     gint x2, gint y2);

    /*
     * Draw out a text in the display context starting from point (x,y).
     * The color for the text is the current foreground color. The color
     * for the background is the current bk color. The correct font use
     * to determine the shape of each character.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to be draw the text to
     * x,y     - The start point for the text drawing.
     * message - The text to be drawn.
     * len     - 'strlen()' of message
     */
    static void textOut(const cDisplay& display,
                        H_WND window,
                        H_DC dc,
                        gint x, gint y,
                        const character* message,
                        uint len);

    /*
     * Draw out a text in the display context starting from point (x,y).
     * The color for the text is the current foreground color. There isn't
     * any background drawing. The text is transparent. The correct font
     * use to determine the shape of each character.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to be draw the text to
     * x,y     - The start point for the text drawing.
     * message - The text to be drawn.
     * len     - 'strlen()' of message
     */
    static void transTextOut(const cDisplay&  display,
                             H_WND            window,
                             H_DC             dc,
                             gint             x,
                             gint             y,
                             const character* message,
                             uint             len);

    /*
     * Change the foreground color for the device.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to change the color on.
     * color   - The new foreground color.
     */
    static void setForegroundColor(const cDisplay& display,
                                   H_WND           window,
                                   H_DC            dc,
                                   const cColor&   color);

    /*
     * Change the background color for the device.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to change the color on.
     * color   - The new background color.
     */
    static void setBackgroundColor(const cDisplay& display,
                                   H_WND           window,
                                   H_DC            dc,
                                   const cColor&   color);


    /*
     * Returns the width dimensions in pixels for a text with 'font' font.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to compute the dimension on.
     * text    - The text for the calculation
     * length  - The number of character in 'text'
     * font    - The font to be used for the calculation
     */
    static guint getTextWidth(const cDisplay&  display,
                              H_WND            window,
                              H_DC             dc,
                              const character* text,
                              uint             length,
                              const cFont&     font);

    /*
     * Returns the height dimensions in pixels for a text with 'font' font.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to compute the dimension on.
     * text    - The text for the calculation
     * length  - The number of character in 'text'
     * font    - The font to be used for the calculation
     */
    static guint getTextHeight(const cDisplay&  display,
                               H_WND            window,
                               H_DC             dc,
                               const character* text,
                               uint             length,
                               const cFont&     font);

    /*
     * Returns the text-ascent.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to compute the dimension on.
     * font    - The font to be used for the calculation
     */
    static guint getTextAscent(const cDisplay& display,
                               H_WND           window,
                               H_DC            dc,
                               const cFont&    font);

    /*
     * Returns the text-descent.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to compute the dimension on.
     * font    - The font to be used for the calculation
     */
    static guint getTextDescent(const cDisplay& display,
                                H_WND           window,
                                H_DC            dc,
                                const cFont&    font);

    /*
     * Draw a pixmap to the screen
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to draw the pixmap to. The pixmap must be
     *           in the 'display' context!
     * x,y     - The coordinate of the pixmap
     * id      - The pixmap to draw.
     */
    static void draw(const cDisplay& display,
                     H_WND window,
                     H_DC dc,
                     gint x,
                     gint y,
                     cPixmap& id);

    /*
     * Draw a pixmap to the screen and scale it.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to draw the pixmap to. The pixmap must be
     *           in the 'display' context!
     * region  - The coordinate of the pixmap
     * id      - The pixmap to draw.
     */
    static void draw(const cDisplay& display,
                     H_WND window,
                     H_DC dc,
                     const cRect& region,
                     cPixmap& id);
    /*
     * Change the current font for the device-context.
     *
     * display - The display to be used to locate the window
     * window  - The window to for the DC.
     * dc      - The device context to change the font on
     * font    - The new font.
     *
     * Throws exception is the font loading didn't work.
     */
    static void setFont(const cDisplay& display,
                        H_WND window,
                        H_DC dc,
                        const cFont& font);
};

#endif // __TBA_STL_GWS_DCOS_H
