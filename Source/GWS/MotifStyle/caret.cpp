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
 * caret.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "GWS/MotifStyle/caret.h"
#include "GWS/MotifStyle/skin.h"

cMotifCaret::cMotifCaret(const cColor& caretColor,
                         guint height /* = CaretDefaultHeight*/,
                         guint width  /* = CaretDefaultWidth */,
                         guint msBlinkTime /*= CaretNoBlinking*/) :
    m_caretColor(caretColor),
    m_caretX(0),
    m_caretY(0),
    m_caretHeight(height),
    m_caretWidth(width),
    m_fontHeight((height*CaretDefaultFontHeight)/CaretRelativeCalc),
    m_fontWidth((width*CaretDefaultFontHeight)/CaretRelativeCalc),
    m_fontHeightPosition(0),
    m_milisecondBlink(msBlinkTime),
    m_isShow(false),
    m_isHighlight(false),
    m_parent(NULL),
    m_isNoBlink(true)
{
}

cMotifCaret::~cMotifCaret()
{
}

void cMotifCaret::setupCaret(const cWnd* parent)
{
    m_parent = parent;
}

void cMotifCaret::putCaret(const cPoint& pt)
{
    /* Delete the caret */
    m_isNoBlink = false;
    this->refreshCaret();

    /* Draw the caret in the new position, visible */
    m_caretX = pt.getX();
    m_caretY = pt.getY();
    m_isNoBlink = true;
    this->refreshCaret();
}


void cMotifCaret::showCaret()
{
    if (!m_isShow)
    {
        m_isShow = true;
        refreshCaret();
    }
}

void cMotifCaret::highlightCaret(bool isHightlight)
{
    m_isHighlight = isHightlight;
}

void cMotifCaret::hideCaret()
{
    if (m_isShow)
    {
        m_isShow = false;
        refreshCaret();
    }
}

void cMotifCaret::drawCaret(cDC &dc)
{
    if ((m_isShow) && (m_isNoBlink))
    {
        if (m_isHighlight)
        {
            dc.setForegroundColor(cColor(~m_caretColor.getRedChannel(),
                                         ~m_caretColor.getGreenChannel(),
                                         ~m_caretColor.getBlueChannel()));
        } else
        {
            dc.setForegroundColor(m_caretColor);
        }
        dc.fillRect(getCaretRectangle());
    }
}

guint cMotifCaret::getCaretWidth()
{
    return m_fontWidth;
}

guint cMotifCaret::getCaretHeight()
{
    return m_fontHeight;
}

void cMotifCaret::setCaretSize(const cFont& font)
{
    /* Delete the caret */
    bool old = m_isNoBlink;
    m_isNoBlink = false;
    this->refreshCaret();

    // Changes the font size
    cDC dc = const_cast<cWnd*>(m_parent)->getDC();

    guint height =  dc.getTextAscent(font) + dc.getTextDescent(font);
    guint width  = dc.getTextWidth(MotifTextHorizontalLength, font);

    m_fontHeight = ((m_caretHeight*height)/CaretRelativeCalc);
    m_fontWidth = ((m_caretWidth*width)/CaretRelativeCalc);

    m_fontHeightPosition = height - m_fontHeight;

    m_isNoBlink = old;
    this->refreshCaret();
}

guint cMotifCaret::getBlinkTime()
{
    return m_milisecondBlink;
}

void cMotifCaret::blink()
{
    m_isNoBlink = !m_isNoBlink;
    if (m_isShow)
    {
        this->refreshCaret();
    }
}

void cMotifCaret::refreshCaret()
{
    if (m_parent != NULL)
    {

        if (m_parent->isTransparent())
        {
            const cRect& rect = m_parent->getRect();

            const cWnd* pParent = m_parent->getParent();
            if (pParent != NULL)
            {
                // Send draw to the caret position relative to the parent.
                pParent->invalidate(getCaretRectangle() +
                                    (rect.getUpperLeft() -
                                     cPoint(m_parent->getScrollX(),
                                            m_parent->getScrollY())));
                /*
                 * The old code: TODO: Test transparency.
                 *
                 * pParent->invalidate(rect.getUpperLeft().getX() + m_caretX - m_parent->getScrollX(),
                 *                     rect.getUpperLeft().getY() + m_caretY - m_parent->getScrollY(),
                 *                     rect.getUpperLeft().getX() + m_caretX + m_fontWidth - m_parent->getScrollX(),
                 *                     rect.getUpperLeft().getY() + m_caretY + m_fontHeight - m_parent->getScrollY());
                 */
            } else {
                TRACE(GWS_TRACE_LEVEL, "Motif-Caret: Warning: Non child window is transparent!");
            }
        }
        m_parent->invalidate(getCaretRectangle());
    }
}

const cRect cMotifCaret::getCaretRectangle()
{
    guint startPosition = m_caretY + m_fontHeightPosition;
    return cRect(m_caretX,
                 startPosition,
                 m_caretX + m_fontWidth,
                 startPosition + m_fontHeight);
}
