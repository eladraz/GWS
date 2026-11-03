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
 * listbox.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "xStl/os/lock.h"
#include "GWS/keycode.h"
#include "GWS/MotifStyle/listbox.h"


// The name of the editbox control name
static const char GWS_MOTIF_LISTBOX_CONTROLNAME[] = "Motif Listbox";


cMotifStyleListbox::cMotifStyleListbox(guint leftIntend) :
    cMListbox(true),    // TODO!
    m_font(0, false, false, cString()),
    m_ht(0),
    m_isFocus(false),
    m_leftIntend(leftIntend)
{
}

void cMotifStyleListbox::setFont(const cFont& font)
{
    cDC dc(getDC());
    m_ht = dc.getTextAscent(font) +
           dc.getTextDescent(font) * 2;

    if (m_font != font)
    {
        // Change font
        m_font = font;
        invalidate();
    }
}

void cMotifStyleListbox::create(const cDisplay& display,
                        const cWnd*         parent,
                        cSmartPtr<cSkin>    skin,
                        const cString&      listboxName,
                        const cRect&        region,
                        cWnd::WindowFlags   flags,
                        cView::ViewportFlags viewportFlags,
                        commandType         command,
                        cSmartPtr<cPackage> extra)
{
    // Create the window
    cView::create(display,
                 parent,
                 GWS_MOTIF_LISTBOX_CONTROLNAME,
                 region,
                 skin->m_colorListboxBackground,
                 cWnd::GWS_WNDFLAGS_WINDOW_BORDER |
                 cWnd::GWS_WNDFLAGS_CHILD |
                 cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                 cWnd::GWS_WNDFLAGS_BACK_PAINT,
                 skin,
                 viewportFlags);
}

void cMotifStyleListbox::onCreate()
{
    // Change the font
    setFont(m_skin->m_fontListbox);
}


void cMotifStyleListbox::onPaint(cDC& dc)
{
    // Call the old paint method
    cWnd::onPaint(dc);

    // Set up drawing
    dc.setFont(m_font);

    guint y = 0;

    // Protect the link-list
    cLock lock(m_listLock);

    // Start draw all elements
    for (cList<cStringEntry>::iterator itr = m_list.begin();
         itr != m_list.end(); ++itr, y+= m_ht)
    {
        guint rightPosition = dc.getTextWidth((*itr).m_entry.getName(), m_font) +
                              m_leftIntend + m_leftIntend;
        if ((*itr).m_isSelected)
        {
            dc.setForegroundColor(m_skin->m_colorListboxSelectedBackground);
            if (m_isFocus)
            {
                dc.setBackgroundColor(m_skin->m_colorListboxSelectedBackground);
                dc.fillRect(0, y, rightPosition, y + m_ht);
            } else
            {
                dc.setBackgroundColor(m_skin->m_colorListboxBackground);
                dc.drawRect(0, y, rightPosition, y + m_ht);
            }
            dc.setForegroundColor(m_skin->m_colorListboxSelectedText);
        } else
        {
            // Draw the text
            dc.setBackgroundColor(m_skin->m_colorListboxBackground);
            dc.setForegroundColor(m_skin->m_colorListboxText);
        }

        // Don't step over the colors
        dc.transparentTextout(m_leftIntend, y, (*itr).m_entry.getName());

        // Focus the last selected element
        if ((isEntryFocus(*itr)) && m_isFocus)
        {
            // Draw the focus rectangle
            if ((*itr).m_isSelected)
            {
                dc.setForegroundColor(m_skin->m_colorListboxSelectedFocus);
            } else
            {
                dc.setForegroundColor(m_skin->m_colorListboxFocus);
            }
            dc.drawRect(0, y, rightPosition, y + m_ht);
        }
    }
}

void cMotifStyleListbox::onLButtonDown(uint32 flags, const cPoint& point)
{
    // Protect the link-list
    cLock lock(m_listLock);

    // Put the selection
    cList<cStringEntry>::iterator itr = getHandleByPosition(point);

    // Click over the item (there is nothing to click in an empty list)
    if (itr != m_list.end())
    {
        itemClicked((*itr).m_id, (flags & cWnd::ControlDown) != 0);
    }

    // Steal keyboard focus
    setFocus();

    // Redraw the selection
    invalidate();
}

void cMotifStyleListbox::onLButtonDoubleDown(uint32 flags, const cPoint& point)
{
    // Protect the link-list
    cLock lock(m_listLock);

    // Put the selection
    cList<cStringEntry>::iterator itr = getHandleByPosition(point);

    // TODO, post the message
    /*
        entryClicked(itr);
            if (m_windowCommand != INVALID_COMMAND)
            {
                (const_cast<cWnd*>(m_parent))->onCommand(m_windowCommand, m_windowExtra);
            }
    */
}

void cMotifStyleListbox::onChar(uint32 flags, gchar character)
{
    switch (character)
    {
    case GWS_VK_UP:
        // Move the selection to the previous selection
        selectPrevious();
        invalidate();
        break;
    case GWS_VK_DOWN:
        // Move the selection to the next selection
        selectNext();
        invalidate();
        break;
    case GWS_VK_RETURN:
        // Double click over all selections
        // TODO!
        break;
    }
}

void cMotifStyleListbox::onFocusIn()
{
    m_isFocus = true;
    invalidate();
}

void cMotifStyleListbox::onFocusOut()
{
    m_isFocus = false;
    invalidate();
}

cList<cMotifStyleListbox::cStringEntry>::iterator
        cMotifStyleListbox::getHandleByPosition(const cPoint& position)
{
    gint y = 0;
    cList<cStringEntry>::iterator itr = m_list.begin();
    for (; itr != m_list.end(); ++itr, y+= m_ht)
    {
        if ((y <= position.getY()) && ((gint)(y + m_ht) >= position.getY()))
        {
            return itr;
        }
    }

    // Clicked after the last item, return the last item. An empty list has
    // no last item, so return the end of the list in that case.
    if (m_list.begin() == m_list.end())
        return m_list.end();

    itr--;
    return itr;
}

guint cMotifStyleListbox::getScrollWidth() const
{
    return m_ht >> 1;
}

guint cMotifStyleListbox::getScrollPageWidth() const
{
    return m_ht * 5;
}

guint cMotifStyleListbox::getScrollHeight() const
{
    return m_ht;
}

guint cMotifStyleListbox::getScrollPageHeight() const
{
    // TODO, Calculate the number of elements entered inside a single page
    return m_ht * 5;
}

cMotifStyleListbox::ListEntryHandle
    cMotifStyleListbox::appendEntry(const cPackage& element)
{
    // Call to the implementation functions
    cMotifStyleListbox::ListEntryHandle id =
        cMListbox::appendEntry(element);

    // Lock the link-list
    cLock lock(m_listLock);

    // Change the size of the viewport
    changeViewportSize(getViewportWidth(), getViewportHeight());

    return id;
}

void cMotifStyleListbox::deleteEntry(cMotifStyleListbox::ListEntryHandle id)
{
    // Call to the implementation functions
    cMListbox::deleteEntry(id);

    // Change the size of the viewport
    changeViewportSize(getViewportWidth(), getViewportHeight());
}

void cMotifStyleListbox::showItem(ListEntryHandle id)
{
    // Calculate the location of the item
    guint y = 0;

    // Start draw all elements, The list is already protected...
    for (cList<cStringEntry>::iterator itr = m_list.begin();
         itr != m_list.end(); ++itr, y+= m_ht)
    {
         if ((*itr).m_id == id)
         {
             // Show the item...
             showViewport(cRect(getScrollX(), y, getScrollX(), y + m_ht));
         }
    }
}

guint cMotifStyleListbox::getViewportHeight()
{
    // Lock the link-list
    cLock lock(m_listLock);

    // Change the size of the viewport
    return m_list.length() * m_ht;
}

guint cMotifStyleListbox::getViewportWidth()
{
    guint max = 0;

    // Protect the link-list
    cLock lock(m_listLock);

    // Get the window dc.
    cDC dc(getDC());

    // Gets the max line
    for (cList<cStringEntry>::iterator
            itr = m_list.begin();
            itr != m_list.end();
            ++itr)
    {
        guint width = dc.getTextWidth((*itr).m_entry.getName(), m_font) +
                      m_leftIntend * 2;
        if (width > max)
        {
            max = width;
        }
    }
    return max;
}
