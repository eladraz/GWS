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
 * m_editbox.cpp
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/os/lock.h"
#include "xStl/except/trace.h"
#include "GWS/ControlsImpl/m_editbox.h"

// The name of the editbox control name
static const char GWS_MEDITBOX_CONTROLNAME[] = "Editbox";

cMEdit::cMEdit(uint pageLines /* = DefaultPageLine */) :
    m_caret(NULL),
    m_isSelection(false),
    m_selectionStartLine(0),
    m_selectionStartChar(0),
    m_selectionEndLine(0),
    m_selectionEndChar(0),
    m_isReadonly(false),
    m_isMultiline(false),
    m_isFocus(false),
    m_linePosition(0),
    m_caretPositionX(0),
    m_caretPositionY(0),
    m_maxX(0), // TODO: Horizontal scrolling feature
    //m_maxXline(0),    TODO: Horizontal scrolling feature
    m_pageLines(pageLines),
    m_isLButtonDown(false)
{
    /* Creates an empty edit-box */
    m_inputText.append(cString());
}

void cMEdit::create(const cDisplay&  display,
                    const cWnd*      parent,
                    cSmartPtr<cSkin> skin,
                    const cRect&     region,
                    cWnd::WindowFlags    flags,
                    cView::ViewportFlags viewportFlags,
                    cEdit::EditboxFlags  editboxFlags)
{
    if (editboxFlags & cEdit::EditBoxMultiline)
        m_isMultiline = true;
    else
        m_isMultiline = false;

    if (editboxFlags & cEdit::EditBoxReadOnly)
        m_isReadonly = true;
    else
        m_isReadonly = false;

    // Create the window
    cView::create(display,
                  parent,
                  GWS_MEDITBOX_CONTROLNAME,
                  region,
                  skin->m_colorEditBackground,
                  flags,
                  skin,
                  viewportFlags);

    /* Draw it all */
    invalidate();
}

void cMEdit::onCreate()
{
    /* Call the old create */
    cEdit::onCreate();

    /* Creates the caret */
    createCaret();
    ASSERT(m_caret != NULL);

    // Setup the caret position
    m_caret->setupCaret(this);

    // Places the caret in the coordinate of the text pointed in
    // (m_caretPositionX, m_caretPositionY)
    m_caret->putCaret(getCaret(m_caretPositionX, m_caretPositionY));

    // Change the keyboard focus
    setFocus();
}

cSmartPtr<cString> cMEdit::getText() const
{
    // Lock the messages to the window
    cSmartPtr<cString> ret(new cString());
    cLock lock(m_inputTextLock);
    if (!m_isMultiline)
    {
        *ret = m_inputText[0];
    } else
    {
        for (cArray<cString>::iterator i = m_inputText.begin(); i != m_inputText.end();)
        {
            (*ret)+= *i;
            i++;
            if (i != m_inputText.end())
                (*ret)+= '\n';
        }
    }

    return ret;
}

void cMEdit::setText(const cString& text)
{
    setText(text.getBuffer(), text.length());
}

void cMEdit::setText(const character* text, uint length)
{
    // Remove the selection.
    disableSelection();

    // Copy the text, so the caller's buffer is never modified and never read
    // past its terminating zero.
    cString source(text);
    const character* data = source.getBuffer();
    uint sourceLength = source.length();
    if (length < sourceLength)
        sourceLength = length;

    cLock lock(m_inputTextLock);
    {
        // Free the array BEFORE changing the page size: xStl's
        // cArray::changeSize() only reallocates when the rounded size moves
        // by a whole page, so changing the page size of an allocated array
        // lets it grow past its buffer (heap overflow).
        m_inputText.changeSize(0, false);
        m_inputText.setPageSize(100);

        // TODO: Feature to be implemented.
        //m_maxX = m_maxXline = 0;

        // Split the text into lines. A line is terminated by "\n", "\r" or
        // "\r\n". In single-line mode the text ends at the first line break.
        uint lineNumber = 0;
        uint lineStart = 0;
        uint i = 0;
        for (;;)
        {
            bool isBreak = (i < sourceLength) &&
                           ((data[i] == '\n') || (data[i] == '\r'));
            if (isBreak || (i >= sourceLength))
            {
                cString nline(source.part(lineStart, i));

                /* TODO: Feature to be implemented.
                guint width = getLineWidth(nline);
                if (m_maxX < width)
                {
                    m_maxX     = width;
                    m_maxXline = lineNumber;
                }
                * Instead:
                */
                newRaw(nline);
                /**/

                m_inputText.changeSize(lineNumber + 1);
                m_inputText[lineNumber++] = nline;

                if (!isBreak || !m_isMultiline)
                    break;

                // "\r\n" is a single line break
                if ((data[i] == '\r') && (i + 1 < sourceLength) &&
                    (data[i + 1] == '\n'))
                {
                    i++;
                }
                i++;
                lineStart = i;
            } else
            {
                i++;
            }
        }

        // Chop un-needed text
        newLines(m_inputText.getSize());

        // TODO: Feature to be implemented
        // newRaw(m_inputText[m_maxXline]);
    }

    if (isTransparent())
    {
       m_parent->invalidate();
    }

    // Fix up the caret
    if (m_caretPositionY >= m_inputText.getSize())
        m_caretPositionY = m_inputText.getSize() - 1;
    if (m_caretPositionX >= m_inputText[m_caretPositionY].length())
        m_caretPositionX = m_inputText[m_caretPositionY].length();
    // Reset the line position
    m_linePosition = m_caretPositionX;

    changeCaret();

    invalidate();
    internalPostOnChangeEvent();
}

void cMEdit::appendText(const cString& text)
{
    uint ypos;
    {
        cLock lock(m_inputTextLock);
        ypos = m_inputText.getSize() - 1;
        uint oldPos = 0;
        uint pos;

        while ((pos = text.find("\n", oldPos)) != text.length())
        {
            // Adding string...
            cString newStr(text.part(oldPos, pos));
            m_inputText[ypos]+= newStr;
            newRaw(m_inputText[ypos]);
            // Adding '\n'
            m_inputText.append(cString());
            ypos++;
            // Continue adding lines
            oldPos = pos + 1;
        }

        // Append the last line.
        m_inputText[ypos]+= text.right(text.length() - oldPos);
    }

    newRaw(m_inputText[ypos]);
    // Reset the display
    newLines(m_inputText.getSize());

    // Append the text to the current line
    invalidate();
    internalPostOnChangeEvent();
}

void cMEdit::setCaret(uint caretX, uint caretY)
{
    // Fix up the caret
    if (caretY >= m_inputText.getSize())
        m_caretPositionY = m_inputText.getSize() - 1;
    else
        m_caretPositionY = caretY;

    if (caretX >= m_inputText[m_caretPositionY].length())
        m_caretPositionX = m_inputText[m_caretPositionY].length();
    else
        m_caretPositionX = caretX;

    changeCaret();
}

cSmartPtr<cString> cMEdit::getSelection()
{
    // Lock the messages to the window
    cLock lock(m_inputTextLock);

    cSmartPtr<cString> ret(new cString());

    // Is there selection?
    if (!m_isSelection)
        return ret;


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

    // Copy the selection
    for (uint i = selectionStartLine; i < (selectionEndLine + 1); i++)
    {
        if ((selectionStartLine == i) &&
            (selectionEndLine == i))
        {
            (*ret)+= m_inputText[i].part(selectionStartChar, selectionEndChar);
        } else if (selectionStartLine == i)
        {
            (*ret)+= m_inputText[i].part(selectionStartChar, m_inputText[i].length());
        } else if (selectionEndLine == i)
        {
            (*ret)+= m_inputText[i].left(selectionEndChar);
        } else
        {
            (*ret)+= m_inputText[i];
        }

        if (i != selectionEndLine)
            (*ret)+= '\n';
    }

    return ret;
}

void cMEdit::deleteSelection()
{
    // Is there selection?
    if (!m_isSelection)
        return;

    // Delete the characters marked in the selection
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

    if (selectionEndLine > selectionStartLine)
    {
        // Delete the beginning section...
        m_inputText[selectionStartLine] =
            m_inputText[selectionStartLine].left(selectionStartChar) +
            m_inputText[selectionEndLine].right(
                m_inputText[selectionEndLine].length() -
                selectionEndChar);

        // Delete the middle portions
        moveLinesUp(selectionStartLine + 1, selectionEndLine - selectionStartLine);
    } else
    {
        m_inputText[selectionStartLine] =
            m_inputText[selectionStartLine].left(selectionStartChar) +
            m_inputText[selectionStartLine].right(
                m_inputText[selectionStartLine].length() -
                selectionEndChar);
    }


    // Delete the selection
    disableSelection();

    // Move the caret into the beginning of the selection
    m_caretPositionY = selectionStartLine;
    m_linePosition = m_caretPositionX = selectionStartChar;

    // Redraw the entire window
    invalidate();

    // Change the position of the caret
    changeCaret();
}

void cMEdit::changeCaret()
{
    const cPoint& pt = getCaret(m_caretPositionX, m_caretPositionY);

    /*
    bool isInSelection = false;
    if (m_isSelection)
    {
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

        if ((m_caretPositionY >= selectionStartLine) &&
            (m_caretPositionY <= selectionEndLine))
        {
            if (m_caretPositionY == selectionStartLine)
            {
                if (m_caretPositionX >= selectionStartChar)
                {
                    isInSelection = true;
                }
            } else if (m_caretPositionY == selectionEndLine)
            {
                if (m_caretPositionX <= selectionEndChar)
                {
                    isInSelection = true;
                }
            } else
            {
                isInSelection = true;
            }
        }
    }
    m_caret->highlightCaret(isInSelection);
    */

    m_caret->putCaret(pt);
    if (m_isFocus)
    {
        restartCaretBlink();
    }
    showViewport(cRect(pt, pt + cPoint(getScrollWidth(), getScrollHeight())));
}

void cMEdit::onChar(uint32 flags, gchar key)
{
    // Get the key code.
    character ch  = cKeyCode::translate(key);

    cRect update (-1,-1,-1,-1); // No update, left and right movements
    cRect update1(-1,-1,-1,-1); // No update, left and right movements
    cRect empty  (-1,-1,-1,-1);


    if ((key == GWS_VK_RETURN) && !m_isReadonly)
    {
        if (m_isMultiline)
        {
            deleteSelection();
            // Create new line
            // Act like a printable key
            update = getClientRect() + cPoint(getScrollX(), getScrollY());
            cString newline = m_inputText[m_caretPositionY].right(m_inputText[m_caretPositionY].length() - m_linePosition);
            m_inputText[m_caretPositionY] = m_inputText[m_caretPositionY].left(m_linePosition);

            /* Insert new line */
            uint old_size = m_inputText.getSize();
            m_inputText.changeSize(old_size + 1);
            for (uint i = old_size; i > m_caretPositionY ; i--)
            {
                m_inputText[i] = m_inputText[i-1];
            }
            m_inputText[m_caretPositionY + 1] = newline;

            m_caretPositionY++;
            m_linePosition = m_caretPositionX = 0; // INDENT HERE!!

            // Change the caret location.
            newLines(m_inputText.getSize());
            changeCaret();
            update1 = getUpdate(m_caretPositionX, m_caretPositionY);
        }
        internalPostOnChangeEvent();
    } else
    if ((key == GWS_VK_BACK) && !m_isReadonly)
    {
        if (m_isSelection)
        {
            deleteSelection();
        } else
        {
            /* Backspace was pressed */
            /* Delete the previous key */
            m_caretPositionX = m_linePosition;
            if (m_linePosition > 0)
            {
                m_inputText[m_caretPositionY] = m_inputText[m_caretPositionY].left(m_linePosition - 1) + m_inputText[m_caretPositionY].right(m_inputText[m_caretPositionY].length() - m_linePosition);
                --m_caretPositionX;
                update = getUpdate(m_caretPositionX, m_caretPositionY);
            } else
            {
                if (m_caretPositionY > 0)
                {
                    /* Delete a line */
                    uint oldIndex = m_inputText[m_caretPositionY - 1].length();
                    m_inputText[m_caretPositionY - 1]+= m_inputText[m_caretPositionY];

                    // Fix up scrolling.
                    newRaw(m_inputText[m_caretPositionY - 1]);

                    // Move all lines up.
                    update = moveLinesUp(m_caretPositionY);

                    m_caretPositionY--;
                    m_caretPositionX = oldIndex;

                }
            }

            m_linePosition = m_caretPositionX;
            changeCaret();
        }
        internalPostOnChangeEvent();
    } else
    if ((key == GWS_VK_DELETE) && !m_isReadonly)
    {
        if (m_isSelection)
        {
            deleteSelection();
        } else
        {
            // "Delete" key was pressed
            m_caretPositionX = m_linePosition;
            if (m_caretPositionX < m_inputText[m_caretPositionY].length())
            {
                m_inputText[m_caretPositionY] = m_inputText[m_caretPositionY].left(m_caretPositionX) + m_inputText[m_caretPositionY].right(m_inputText[m_caretPositionY].length() - m_caretPositionX - 1);
                update = getUpdate(m_caretPositionX, m_caretPositionY);
            } else
            {
                // The next line should be removed here
                if (m_caretPositionY < (m_inputText.getSize() - 1))
                {
                    m_inputText[m_caretPositionY]+= m_inputText[m_caretPositionY + 1];
                    newRaw(m_inputText[m_caretPositionY]);

                    // Move the lines up.
                    update = moveLinesUp(m_caretPositionY + 1);
                }
            }
        }
        internalPostOnChangeEvent();
    } else
    if (key == GWS_VK_LEFT)
    {
        startSelection(flags);

        /* User move to the left */
        m_caretPositionX = m_linePosition;
        if (m_caretPositionX > 0)
        {
            m_caretPositionX--;
        } else
        if (m_caretPositionY > 0)
        {
            m_caretPositionY--;
            m_caretPositionX = m_inputText[m_caretPositionY].length();
        }
        m_linePosition = m_caretPositionX;
        changeCaret();

        endSelection(flags);
    } else
    if (key == GWS_VK_RIGHT)
    {
        startSelection(flags);

        /* User move to the right */
        if (m_caretPositionX < m_inputText[m_caretPositionY].length())
        {
            m_caretPositionX++;
        } else
        {
            if (m_caretPositionY < (m_inputText.getSize() - 1))
            {
                m_caretPositionY++;
                m_caretPositionX = 0;
            }
        }
        m_linePosition = m_caretPositionX;
        changeCaret();

        endSelection(flags);
    } else
    if (key == GWS_VK_HOME)
    {
        startSelection(flags);

        m_linePosition = m_caretPositionX = 0;
        changeCaret();

        endSelection(flags);
    } else
    if (key == GWS_VK_END)
    {
        startSelection(flags);

        m_linePosition = m_caretPositionX = m_inputText[m_caretPositionY].length();
        changeCaret();

        endSelection(flags);
    } else
    if (key == GWS_VK_PAGEUP)
    {
        startSelection(flags);

        if (m_caretPositionY < m_pageLines)
        {
            m_caretPositionY = 0;
        } else
        {
            m_caretPositionY-= m_pageLines;
        }
        m_caretPositionX = m_linePosition = t_min(m_caretPositionX, m_inputText[m_caretPositionY].length());
        changeCaret();

        endSelection(flags);
    } else
    if (key == GWS_VK_PAGEDOWN)
    {
        startSelection(flags);

        m_caretPositionY+= m_pageLines;
        m_caretPositionY = t_min(m_inputText.getSize() - 1, m_caretPositionY);
        m_caretPositionX = m_linePosition = t_min(m_caretPositionX, m_inputText[m_caretPositionY].length());
        changeCaret();

        endSelection(flags);
    } else
    if ((key == GWS_VK_UP) && m_isMultiline)
    {
        startSelection(flags);

        if (m_caretPositionY > 0)
        {
            m_caretPositionY--;
            m_caretPositionX = m_linePosition = t_min(m_caretPositionX, m_inputText[m_caretPositionY].length());
            changeCaret();
        }

        endSelection(flags);
    } else
    if ((key == GWS_VK_DOWN) && m_isMultiline)
    {
        startSelection(flags);

        if (m_caretPositionY < (m_inputText.getSize() - 1))
        {
            m_caretPositionY++;
            m_caretPositionX = m_linePosition = t_min(m_caretPositionX, m_inputText[m_caretPositionY].length());
            changeCaret();
        }

        endSelection(flags);
    } else
    if ((cKeyCode::isCharacter(key) || (key == GWS_VK_TAB)) && !m_isReadonly)
    {
        /* Printable key */
        deleteSelection();

        // Add the key
        m_inputText[m_caretPositionY] = m_inputText[m_caretPositionY].left(m_linePosition) +
                                        ch +
                                        m_inputText[m_caretPositionY].right(m_inputText[m_caretPositionY].length() - m_linePosition);
        newRaw(m_inputText[m_caretPositionY]);
        update = getUpdate(m_linePosition, m_caretPositionY);
        m_caretPositionX = ++m_linePosition;
        changeCaret();
        internalPostOnChangeEvent();
    }

    // Refresh the changes, if needed
    if (update != empty)
    {
        if (isTransparent())
        {
           m_parent->invalidate(update + getRect().getUpperLeft() + cPoint(-getScrollX(), -getScrollY()));
        }
        invalidate(update);
    }
    if (update1 != empty)
    {
        if (isTransparent())
        {
           m_parent->invalidate(update1 + getRect().getUpperLeft() + cPoint(-getScrollX(), -getScrollY()));
        }
        invalidate(update1);
    }
}

const cRect cMEdit::moveLinesUp(uint startIndex, uint count /* = 1*/)
{
    // Move the lines up.
    for (uint i = startIndex; i < (m_inputText.getSize() - count); i++)
    {
        m_inputText[i] = m_inputText[i + count];
    }

    m_inputText.changeSize(m_inputText.getSize() - count);
    newLines(m_inputText.getSize());

    // Ignore non-default update regions.
    if (count != 1)
        return cRect();

    return getClientRect() + cPoint(getScrollX(), getScrollY());
}

void cMEdit::onLButtonDown(uint32 flags, const cPoint& point)
{
    if (!m_isFocus)
    {
        setFocus();
    }

    // Move the caret into text position
    getCaretLocation(point, m_caretPositionX, m_caretPositionY);
    m_linePosition = m_caretPositionX;
    changeCaret();

    m_selectionStartLine = m_caretPositionY;
    m_selectionStartChar = m_caretPositionX;
    m_isLButtonDown = true;
    if (m_isSelection)
    {
        disableSelection();
        invalidate();
    }
}

void cMEdit::onLButtonUp(uint32 flags, const cPoint& point)
{
    m_isLButtonDown = false;
}

void cMEdit::onMouseMove(uint32 flags, const cPoint& point)
{
    if (m_isLButtonDown)
    {
        getCaretLocation(point, m_selectionEndChar, m_selectionEndLine);

        m_caretPositionX = m_linePosition = m_selectionEndChar;
        m_caretPositionY = m_selectionEndLine;
        changeCaret();

        // Change the position of the end selection
        endSelection(cWnd::ShiftDown);
    }
}

void cMEdit::onFocusIn()
{
    m_isFocus = true;
    m_caret->showCaret();
    restartCaretBlink();
}

void cMEdit::onFocusOut()
{
    killTimer(CaretBlinkTimerId);
    m_caret->hideCaret();
    m_isFocus = false;
}

void cMEdit::restartCaretBlink()
{
    guint blinkTime = m_caret->getBlinkTime();
    if (blinkTime > 0)
    {
        setTimer(CaretBlinkTimerId, blinkTime);
    }
}

void cMEdit::onTimer(guint id)
{
    if (id == CaretBlinkTimerId)
    {
        m_caret->blink();
        return;
    }
    cEdit::onTimer(id);
}

void cMEdit::startSelection(uint32 flags)
{
    if ((flags & cWnd::ShiftDown) && (!m_isSelection))
    {
        m_isSelection = true;
        m_selectionStartLine = m_caretPositionY;
        m_selectionStartChar = m_caretPositionX;
    }
}

void cMEdit::endSelection(uint32 flags)
{
    // Handle the selection
    if (flags & cWnd::ShiftDown)
    {
        // Mark the end of the selection
        m_selectionEndLine = m_caretPositionY;
        m_selectionEndChar = m_caretPositionX;

        if ((m_selectionEndLine != m_selectionStartLine) ||
            (m_selectionEndChar != m_selectionStartChar))
        {
            m_isSelection = true;
        }

        if (((m_selectionEndLine < m_selectionStartLine) ||
            ((m_selectionEndLine == m_selectionStartLine) &&
             (m_selectionEndChar < m_selectionStartChar))) &&
           (m_caretPositionX < m_inputText[m_caretPositionY].length()))
        {
            m_caret->highlightCaret(true);
        } else
        {
            m_caret->highlightCaret(false);
        }

        // TODO:
        invalidate();
    } else
    {
        disableSelection();
    }
}

void cMEdit::disableSelection()
{
    if (m_isSelection)
    {
        m_isSelection = false;
        m_caret->highlightCaret(false);
        invalidate();
    }
}
