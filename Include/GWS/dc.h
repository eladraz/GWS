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

#ifndef __TBA_STL_GWS_DC_H
#define __TBA_STL_GWS_DC_H

/*
 * dc.h
 *
 * Declare on the Display-Content (DC). The DC is a reference for the drawing
 * functions to be send to the display which show the window and responsible
 * for the graphic drawing. This enable build in hardware optimization.
 *
 * Using the DC you can declare fonts, icon, bitmap, animation, colors...
 * Draw lines rectangle, complex shapes and more.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/hdc.h"
#include "GWS/shapedc.h"
#include "GWS/hwnd.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/color.h"
#include "GWS/font.h"
#include "GWS/point.h"
#include "GWS/rect.h"
#include "GWS/pixmap.h"

/*
 * class cDC
 *
 * Represent the device context of a window. The creation of this class is
 * made using the "cWnd" class.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cDC
{
public:
    // Normal constructors

    /*
     * Create a device context to a window-handle. The context is to the entire
     * window area, including non-client areas.
     *
     * display - The display to be used to locate the window
     * window  - The window to create the DC to.
     * orig    - The virtual scrolling coordinate.
     */
    cDC(const cDisplay& display,
        H_WND window,
        gint origX = 0,
        gint origY = 0);


    /*
     * Create a device context object that wrapped a constructed 'dc'. The method
     * can release the device-context if the 'shouldRelease' parameter is true.
     *
     * display - The display to be used to locate the window
     * window  - The window which pointed to the DC
     * dc      - A constructed DC variable.
     * orig    - The virtual scrolling coordinate.
     * shouldRelease - Set to true if the 'release-dc' function will be called
     *                 when the class terminate.
     */
    cDC(const cDisplay& display,
        H_WND window,
        H_DC dc,
        gint origX = 0,
        gint origY = 0,
        bool shouldRelease = false);

    /*
     * Destructor. Free the device-context handler if allocated.
     */
    ~cDC();

    /*
     * Return handle for the OS device-context.
     * This method exist for advance OS depending operation.
     */
    H_DC getHandle();

    /*
     * Return a handle to the window which the DC is connected to.
     * TODO: REMOVE THIS FUNCTION. DC ARE NOT CONNECTED TO ONLY WINDOWS!
     */
    H_WND getHwnd();


    // Color Device function

    /*
     * Change the foreground color for the device.
     *
     * color   - The new foreground color.
     */
    void setForegroundColor(const cColor & color);

    /*
     * Change the background color for the device.
     *
     * color   - The new background color.
     */
    void setBackgroundColor(const cColor & color);

    // Line settings

    /*
     * Change the width of the pen. All the functions which uses lines such as:
     *      line(), drawRect()
     * will be drawn with a pen with the width settings.
     *
     * width - The number of pixels to be used in the pen
     */
    void setLineWidth(guint width);

    /*
     * Return the width of the line.
     */
    guint getLineWidth();

    /*
     * Change the style of the pen.  All the functions which uses lines such as:
     *      line(), drawRect()
     * will be drawn with a pen of the new style.
     *
     * newStyle - The pen style. See cDC::lineStyle for more styles
     *
    enum {
        LineSolid = 0,
        LineDash  = 1,
        LineDot   = 2
    } lineStyle;
    void setLineStyle(lineStyle newStyle);
     */

    // Drawing functions

    /*
     * Draw opaque text in the display context starting from point (x,y)
     * The color for the text is the current foreground color. The color
     * for the background is the current bk color. The correct font use
     * to determine the shape of each character.
     *
     * point   - The start point for the text drawing.
     * x,y     - The start point for the text drawing.
     * message - The text to be drawn.
     * len     - 'strlen()' of message
     */
    void textout(const cPoint& point,
                 const cString& message);
    void textout(gint x, gint y,
                 const cString& message);
    void textout(gint x, gint y,
                 const character* message,
                 uint len);

    /*
     * Draw out a text in the display context starting from point (x,y).
     * The color for the text is the current foreground color. There isn't
     * any background drawing. The text is transparent. The correct font
     * use to determine the shape of each character.
     *
     * point   - The start point for the text drawing.
     * x,y     - The start point for the text drawing.
     * message - The text to be drawn.
     * len     - 'strlen()' of message
     */
    void transparentTextout(const cPoint& point,
                            const cString& message);
    void transparentTextout(gint x, gint y,
                            const cString& message);
    void transparentTextout(gint x, gint y,
                            const character* message,
                            uint len);

    // Shape drawing

    /*
     * Draw a shape. See cShapeDC for more information
     *
     * shape - The shape to be draw.
     */
    void drawShape(const cShapeDC& shape);

    /*
     * Fill up a rectangle with the correct DC foreground color.
     *
     * rect    - The rectangle to be used
     *
     * x1,y1   - The upper left corner.
     * x2,y2   - The bottom right corner.
     */
    void fillRect(const cRect& rect);
    void fillRect(gint x1, gint y1, gint x2, gint y2);

    /*
     * Draw a rectangle (not filled) with the current line-style settings and
     * the current DC foreground color.
     *
     * rect    - The rectangle to be used
     *
     * x1,y1   - The upper left corner.
     * x2,y2   - The bottom right corner.
     */
    void drawRect(const cRect& rect);
    void drawRect(gint x1, gint y1, gint x2, gint y2);

    /*
     * Draw a line from (x1,y1) to (x2,y2) in the device context the line will
     * be drawn with the current line-style settings and the current DC
     * foreground color.
     *
     * p1   - The first point
     * p2   - The second point
     *
     * x1,y1   - The first point
     * x2,y2   - The second point
     */
    void line(const cPoint& p1, const cPoint& p2);
    void line(gint x1, gint y1, gint x2, gint y2);

    // Text functions

    /*
     * Change the current font for the device-context.
     *
     * font - The new font.
     *
     * Throws exception is the font loading didn't work.
     */
    void setFont(const cFont& font);

    /*
     * Returns the width dimensions in pixels for a text with 'font' font.
     *
     * text - The text to be calculate
     * font - The font to be used.
     */
    guint getTextWidth(const cString& text, const cFont& font);

    /*
     * Returns the height dimensions in pixels for a text with 'font' font.
     *
     * text - The text to be calculate
     * font - The font to be used.
     */
    guint getTextHeight(const cString& text, const cFont& font);

    /*
     * Returns the text-ascent.
     *
     * font - The font to query
     */
    guint getTextAscent(const cFont& font);

    /*
     * Returns the text-descent.
     *
     * font - The font to query
     */
    guint getTextDescent(const cFont& font);

    // Pixmap mapping

    /*
     * Draw a pixmap to the device-context
     *
     * x,y - The position to place the pixmap to
     * id  - The pixmap to use.
     */
    void draw(gint x, gint y, cPixmap &id);

    /*
     * Draw a pixmap and scale it to a device-context
     *
     * region - The scale parameters
     * id     - The pixmap to use
     */
    void draw(const cRect& region, cPixmap &id);

    // Scrolling functions

    /*
     * Change the scrolling starting coordinate to (x,y).
     *
     * x,y - The new scrolling coordinate.
     */
    void setOrig(gint x, gint y);

    /*
     * Returns the X starting coordinate of the scrolling
     */
    gint getOrigX() const;

    /*
     * Returns the Y starting coordinate of the scrolling
     */
    gint getOrigY() const;

private:
    /*
     * Block constructor for this class.
     * You can achieve access to this class only by cWnd class. The operation system
     * can also create the DC class.
     */
    cDC();

    // Handle to the device-context
    H_DC hDc;

    // Handle to the window handle
    H_WND hWnd;

    // Handle to the display
    cDisplay hDisplay;

    // Scrolling
    friend class cDcOs;
    gint m_origX;
    gint m_origY;

    // Should release the DC
    bool m_shouldRelease;
};

#endif // __TBA_STL_GWS_DC_H
