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
 * dc.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/except/exception.h"
#include "GWS/dc.h"
#include "GWS/dcOs.h"

// The initialization order follows the declaration order in dc.h.
cDC::cDC() :
    hDc(H_DC_NULL),
    hWnd(H_WND_NULL),
    m_origX(0),
    m_origY(0),
    m_shouldRelease(false)
{
}

cDC::cDC(const cDisplay& display, H_WND window, gint origX /* = 0*/, gint origY /* = 0*/) :
    hDc(H_DC_NULL),
    hWnd(window),
    hDisplay(display),
    m_origX(origX),
    m_origY(origY),
    m_shouldRelease(true)
{
    ASSERT(window != H_WND_NULL);

    // Create the device context. An exception is thrown in case getDC failed.
    hDc = cDcOs::getDC(display, window);
    if (hDc == H_DC_NULL)
    {
        XSTL_THROW(cException, EXCEPTION_FAILED);
    }
}

cDC::cDC(const cDisplay& display,
         H_WND window,
         H_DC dc,
         gint origX         /* = 0*/,
         gint origY         /* = 0*/,
         bool shouldRelease /* = false*/) :
    hDc(dc),
    hWnd(window),
    hDisplay(display),
    m_origX(origX),
    m_origY(origY),
    m_shouldRelease(shouldRelease)
{
    ASSERT(dc != H_DC_NULL);
    ASSERT(window != H_WND_NULL);
}

cDC::~cDC()
{
    if ((hDc != H_DC_NULL) && (m_shouldRelease))
    {
        cDcOs::release(hDisplay, hWnd, hDc);
    }
}

H_DC cDC::getHandle()
{
    return hDc;
}

H_WND cDC::getHwnd()
{
    return hWnd;
}

void cDC::textout(const cPoint& point, const cString& message)
{
    textout(point.getX(),
            point.getY(),
            message.getBuffer(),
            message.length());
}

void cDC::textout(gint x, gint y, const cString& message)
{
    textout(x,
            y,
            message.getBuffer(),
            message.length());
}

void cDC::textout(gint x, gint y, const character* message, uint len)
{
    cDcOs::textOut(hDisplay, hWnd, hDc,
                   x - m_origX,
                   y - m_origY,
                   message, len);
}

void cDC::transparentTextout(const cPoint& point, const cString& message)
{
    transparentTextout(point.getX(),
                       point.getY(),
                       message.getBuffer(),
                       message.length());
}

void cDC::transparentTextout(gint x, gint y, const cString& message)
{
    transparentTextout(x,
                       y,
                       message.getBuffer(),
                       message.length());
}

void cDC::transparentTextout(gint x, gint y, const character* message, uint len)
{
    cDcOs::transTextOut(hDisplay, hWnd, hDc,
                        x - m_origX,
                        y - m_origY,
                        message, len);
}

guint cDC::getTextWidth(const cString& text, const cFont& font)
{
    return cDcOs::getTextWidth(hDisplay, hWnd, hDc, text.getBuffer(), text.length(), font);
}

guint cDC::getTextHeight(const cString& text, const cFont& font)
{
    return cDcOs::getTextHeight(hDisplay, hWnd, hDc, text.getBuffer(), text.length(), font);
}

guint cDC::getTextAscent(const cFont& font)
{
    return cDcOs::getTextAscent(hDisplay, hWnd, hDc, font);
}

guint cDC::getTextDescent(const cFont& font)
{
    return cDcOs::getTextDescent(hDisplay, hWnd, hDc, font);
}

void cDC::setForegroundColor(const cColor & color)
{
    cDcOs::setForegroundColor(hDisplay, hWnd, hDc, color);
}

void cDC::setBackgroundColor(const cColor & color)
{
    cDcOs::setBackgroundColor(hDisplay, hWnd, hDc, color);
}

void cDC::setFont(const cFont& font)
{
    cDcOs::setFont(hDisplay, hWnd, hDc, font);
}

void cDC::drawShape(const cShapeDC& shape)
{
    cDcOs::drawShape(hDisplay, hWnd, hDc, shape, m_origX, m_origY);
}

void cDC::fillRect(const cRect& rect)
{
    fillRect(rect.getUpperLeft().getX(),
             rect.getUpperLeft().getY(),
             rect.getBottomRight().getX(),
             rect.getBottomRight().getY());
}

void cDC::fillRect(gint x1, gint y1, gint x2, gint y2)
{
    cDcOs::fillRect(hDisplay, hWnd, hDc,
                    x1 - m_origX,
                    y1 - m_origY,
                    x2 - m_origX,
                    y2 - m_origY);
}

void cDC::drawRect(const cRect& rect)
{
    drawRect(rect.getUpperLeft().getX(),
             rect.getUpperLeft().getY(),
             rect.getBottomRight().getX(),
             rect.getBottomRight().getY());
}

void cDC::drawRect(gint x1, gint y1, gint x2, gint y2)
{
    cDcOs::drawRect(hDisplay, hWnd, hDc,
                    x1 - m_origX,
                    y1 - m_origY,
                    x2 - m_origX,
                    y2 - m_origY);
}


void cDC::line(const cPoint& p1, const cPoint& p2)
{
    line(p1.getX(), p1.getY(), p2.getX(), p2.getY());
}

void cDC::line(gint x1, gint y1, gint x2, gint y2)
{
    cDcOs::line(hDisplay, hWnd, hDc, x1,y1, x2,y2);
}

void cDC::draw(gint x, gint y, cPixmap& id)
{
    // Test that the pixmap is really located in our server.
    ASSERT(id.m_isValid);
    ASSERT(id.m_display.getHandle() == hDisplay.getHandle());

    cDcOs::draw(hDisplay, hWnd, hDc,
                x - m_origX,
                y - m_origY,
                id);
}

void cDC::draw(const cRect& region, cPixmap& id)
{
    // Test that the pixmap is really located in our server.
    ASSERT(id.m_isValid);
    ASSERT(id.m_display.getHandle() == hDisplay.getHandle());

    // Scale and draw the pixmap
    cDcOs::draw(hDisplay, hWnd, hDc, region, id);
}

void cDC::setOrig(gint x, gint y)
{
    m_origX = x;
    m_origY = y;
}

gint cDC::getOrigX() const
{
    return m_origX;
}

gint cDC::getOrigY() const
{
    return m_origY;
}
