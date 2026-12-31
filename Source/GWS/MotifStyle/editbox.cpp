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
 * editbox.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/data/char.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/commands.h"
#include "GWS/MotifStyle/editbox.h"
#include "GWS/MotifStyle/caret.h"
#include "GWS/MotifStyle/skin.h"

cMotifEdit::cMotifEdit(uint leftIntend, /* = DEFAULT_EDIT_LEFT_INTEND */
                       uint tabSpace,   /* = DEFAULT_EDIT_TBASPACE    */
                       uint pageLines) : /* = cMEdit::DefaultPageLine */
    cMEdit(pageLines),
    m_font(0, false, false, cString()),
    m_ht(0),
    m_scrollWidth(0),
    m_leftIntend(leftIntend),
    m_tab(cString::dup(cString(' '), tabSpace)),
    m_numberOfLines(0),
    m_viewportWidth(0)
{
}

void cMotifEdit::create(const cDisplay&      display,
                        const cWnd*          parent,
                        cSmartPtr<cSkin>     skin,
                        const cRect&         region,
                        cWnd::WindowFlags    flags,
                        cView::ViewportFlags viewportFlags,
                        cEdit::EditboxFlags  editboxFlags)
{
    // Init the font
    m_font = skin->m_fontEditText;

    // Init the height
    m_ht = m_font.tmHeight;

    cMEdit::create(display, parent, skin, region, flags, viewportFlags, editboxFlags);
}

void cMotifEdit::setFont(const cFont& font)
{
    // Fix up caret sizes
    m_caret->setCaretSize(font);

    // Change sizes
    // Retrieve the height of the line
    cDC dc(getDC());
    m_ht = dc.getTextAscent(font) +
           dc.getTextDescent(font) * 2;

    // Calculate the width of the scrolling longest character ('m') using the
    // font that is being set, not the skin's default font.
    m_scrollWidth = dc.getTextWidth(MotifTextHorizontalLength, font);
    newRaw(m_maximizedLine);

    // Update the viewport
    updateViewport();

    if (m_font != font)
    {
        // Change font
        m_font = font;
        invalidate();
    }
}

void cMotifEdit::onCreate()
{
    // Call lower on-create
    cMEdit::onCreate();

    // Change the font
    setFont(m_font);
}

void cMotifEdit::onPaint(cDC &dc)
{
    // Call the old paint method
    cWnd::onPaint(dc);

    /* If we have multiple lines */
    /* Divide the text into several lines */
    uint startLine = 0;
    uint endLine   = 1;

    cLock lock(m_inputTextLock);

    // The line height is zero until the font is set up.
    if ((m_isMultiline) && (m_ht != 0))
    {
        const gint scroll = getScrollY() - topInset();
        if (scroll > 0) startLine = scroll / m_ht;
        endLine = startLine + (getClientRect().getHeight() / m_ht) + 2;
        if (startLine    > m_inputText.getSize()) startLine = m_inputText.getSize() - 1;
        if (endLine      > m_inputText.getSize()) endLine   = m_inputText.getSize();
    }

    // The start drawing position
    uint y = topInset() + startLine * m_ht;

    // Set up drawing
    dc.setFont(m_font);
    dc.setBackgroundColor(m_skin->m_colorEditBackground);
    dc.setForegroundColor(m_skin->m_colorEditText);

    uint selectionStartLine = m_selectionStartLine;
    uint selectionStartChar = m_selectionStartChar;
    uint selectionEndLine = m_selectionEndLine;
    uint selectionEndChar = m_selectionEndChar;

    if ((selectionEndLine < selectionStartLine) ||
        ((selectionEndLine == selectionStartLine) &&
         (selectionEndChar < selectionStartChar)))
    {
        // Switch places
        t_swap(selectionStartLine, selectionEndLine);
        t_swap(selectionStartChar, selectionEndChar);
    }

    for (uint i = startLine; i < endLine; i++)
    {
        if ((m_isSelection) &&
            (selectionStartLine <= i) &&
            (selectionEndLine >= i))
        {
            // Chop the line if needed
            cString text;
            guint x = m_leftIntend;
            if ((selectionStartLine == i) &&
                (selectionEndLine == i))
            {
                // The selection is from a middle of a single line
                cString before = fixUpTab(m_inputText[i].left(selectionStartChar),
                                          m_tab);
                text = fixUpTab(m_inputText[i].part(selectionStartChar,
                                                    selectionEndChar), m_tab);
                cString after = fixUpTab(m_inputText[i].part(selectionEndChar,
                                                    m_inputText[i].length()), m_tab);

                // Draw the unselected text
                drawText(dc, m_leftIntend, y,
                         before.getBuffer(), before.length(), false);

                x+= dc.getTextWidth(before, m_font);

                drawText(dc, dc.getTextWidth(text, m_font) + x, y,
                         after.getBuffer(), after.length(), false);
            } else if (selectionStartLine == i)
            {
                // The start of the line should be cleared
                cString before = fixUpTab(m_inputText[i].left(selectionStartChar),
                                          m_tab);
                text = fixUpTab(m_inputText[i].part(selectionStartChar,
                                                    m_inputText[i].length()), m_tab);
                // Draw the unselected text
                drawText(dc, m_leftIntend, y,
                         before.getBuffer(), before.length(), false);

                x+= dc.getTextWidth(before, m_font);

            } else if (selectionEndLine == i)
            {
                // The end of the line should be cleared
                text = fixUpTab(m_inputText[i].left(selectionEndChar), m_tab);
                cString after = fixUpTab(m_inputText[i].part(selectionEndChar,
                                                    m_inputText[i].length()), m_tab);

                // Draw the unselected text
                drawText(dc, dc.getTextWidth(text, m_font) + x, y,
                         after.getBuffer(), after.length(), false);
            } else
            {
                // The entire line is marked
                text = fixUpTab(m_inputText[i], m_tab);
            }

            // Draw the line in a normal way
            drawText(dc, x, y, text.getBuffer(), text.length(), true);
        } else
        {
            // Fix up tabs
            cString newLine(fixUpTab(m_inputText[i], m_tab));

            // Draw the line in a normal way
            drawText(dc, m_leftIntend, y, newLine.getBuffer(), newLine.length(), false);
        }

        /* Increase line */
        y+= m_ht;
    }

    m_caret->drawCaret(dc);
}

void cMotifEdit::drawText(cDC& dc,
                          guint x, guint y,
                          const character* text, uint textLength,
                          bool isSelected)
{
    // Choose the color for drawing
    if (isSelected)
    {
        dc.setForegroundColor(m_skin->m_colorEditSelectionForeground);
        dc.setBackgroundColor(m_skin->m_colorEditSelectionBackground);
    } else
    {
        dc.setForegroundColor(m_skin->m_colorEditText);
        dc.setBackgroundColor(m_skin->m_colorEditBackground);
    }

    if (((m_isTransparent) || (m_isParentPicture)) && (!isSelected))
    {
        dc.transparentTextout(x, y, text, textLength);
    } else
    {
        dc.textout(x, y, text, textLength);
        if (isSelected)
        {
            // Draw the paragraph alignment rectangle
            guint width = dc.getTextWidth(text, m_font);
            guint height = dc.getTextDescent(m_font);
            dc.setForegroundColor(m_skin->m_colorEditSelectionBackground);
            dc.fillRect(x, y + m_ht - height,
                        x + width, y + m_ht);
        }
    }
}


const cRect cMotifEdit::getUpdate(uint textCaretPositionX,
                                  uint textCaretPositionY)
{
    cLock lock(m_inputTextLock);

    uint    dy(t_min(m_inputText.getSize() - 1, textCaretPositionY));
    cDC     dc = getDC();
    cString line(m_inputText[dy]);
    uint    length(line.length());
    uint    dx(t_min(length, textCaretPositionX));

    // The first update position. Line number * Line height.
    gint y = topInset() + m_ht * dy;

    // Gets the position of the start of the line update...
    uint left = dx;
    if (dx > 0) left--;
    cString temp(fixUpTab(line.left(left), m_tab));
    gint x = dc.getTextWidth(temp, m_font) + m_leftIntend;

    // Gets the end of the update...
    temp = fixUpTab(line.right(length - dx + 1), m_tab);
    gint x1 = dc.getTextWidth(temp, m_font) + x +
              (m_ht << 1); // This is some safety.

    // Update the entire line height
    gint y1 = m_ht + y;

    return cRect(x,y,x1,y1);
}

void cMotifEdit::createCaret()
{
    // This function will be called when the edit box is created!
    ASSERT(m_skin.getPointer() != NULL);

    // Create the caret by the skin format
    m_caret = cSmartPtr<cCaret>(m_skin->createNewCaret());
}

const cPoint cMotifEdit::getCaret(uint textCaretPositionX,
                                  uint textCaretPositionY)
{
    cLock lock(m_inputTextLock);

    uint dy(t_min(m_inputText.getSize() - 1, textCaretPositionY));
    uint dx(t_min(m_inputText[dy].length(), textCaretPositionX));
    cDC  dc = getDC();

    // Get the y position of the caret
    guint y = topInset() + m_ht * dy;

    // Get the x position of the caret
    const cString& print = fixUpTab(m_inputText[dy].left(dx), m_tab);
    guint x = dc.getTextWidth(print, m_font) + m_leftIntend;

    return cPoint(x,y);
}

void cMotifEdit::getCaretLocation(const cPoint& pt,
                                  uint& outCaretX,
                                  uint& outCaretY)
{
    cLock lock(m_inputTextLock);

    // Calculate the line position
    outCaretY = 0;
    if ((m_isMultiline) && (m_ht != 0))
    {
        if (pt.getY() > topInset()) outCaretY = (pt.getY() - topInset()) / m_ht;
    }

    if (outCaretY >= m_inputText.getSize())
        outCaretY = m_inputText.getSize() - 1;

    uint len = m_inputText[outCaretY].length();
    cDC  dc = getDC();

    // Start binary search.
    uint low = 1;
    uint high = len;
    uint i = 0;
    while (high >= low)
    {
        // Get the middle point
        i = (low + high) >> 1;

        // Get the output string
        const cString& printOutString = fixUpTab(m_inputText[outCaretY].left(i), m_tab);
        // Get the output string width
        guint width = dc.getTextWidth(printOutString, m_font) + m_leftIntend;

        // Compare the width of the text with the mouse position
        if ((gint)width > pt.getX())
        {
            // Bigger
            high = i - 1;
        } else if ((gint)width < pt.getX())
        {
            // Lower
            low = i + 1;
        } else
        {
            // Exact match.
            outCaretX = i;
            return;
        }
    }

    // Get the output string width
    const cString& printOutString = fixUpTab(m_inputText[outCaretY].left(i), m_tab);
    guint width = dc.getTextWidth(printOutString, m_font) + m_leftIntend;
    outCaretX = i;
    if ((gint)width > pt.getX())
    {
        outCaretX--;
    }
}

guint cMotifEdit::getScrollWidth() const
{
    return m_scrollWidth;
}

guint cMotifEdit::getScrollPageWidth() const
{
    // TODO!!
    return m_scrollWidth * 10;
}

guint cMotifEdit::getScrollHeight() const
{
    return m_ht;
}

guint cMotifEdit::getScrollPageHeight() const
{
    // TODO!!
    return m_ht * 25;
}

void cMotifEdit::newLines(uint numberOfLines)
{
    m_numberOfLines = numberOfLines;
    updateViewport();
}

void cMotifEdit::newRaw(const cString& raw)
{
    const cString& print = fixUpTab(raw, m_tab);
    cDC dc(getDC());
    guint width = dc.getTextWidth(print, m_font) + m_leftIntend;
    if (width > m_viewportWidth)
    {
        m_maximizedLine = raw;
        m_viewportWidth = width;

        updateViewport();
    }
}

const cString cMotifEdit::fixUpTab(const cString& org, const cString& tab)
{
    uint length = org.length();
    cString newLine;
    uint start = 0;

    // Replace every tab with the 'tab' string
    for (;;)
    {
        uint tabPos = org.find(XSTL_STRING("\t"), start);
        if (tabPos >= length)
            break;

        newLine+= org.part(start, tabPos);
        newLine+= tab;
        start = tabPos + 1;
    }

    // Copy the rest of the text (the text after the last tab)
    newLine+= org.right(length - start);
    return newLine;
}

void cMotifEdit::updateViewport()
{
    changeViewportSize(m_viewportWidth, m_numberOfLines * m_ht + 2 * topInset());
}
