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
 * m_listbox.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/list.h"
#include "xStl/except/exception.h"
#include "xStl/os/lock.h"
#include "GWS/wnd.h"
#include "GWS/gwsdef.h"
#include "GWS/package.h"
#include "GWS/listbox.h"
#include "GWS/ControlsImpl/m_listbox.h"

//////////////////////////////////////////
// The cListBoxStringEntry class

cListBoxStringEntry::cListBoxStringEntry(const cString& name) :
    m_name(name)
{
}

void cListBoxStringEntry::setName(const cString& name)
{
    m_name = name;
}

const cString& cListBoxStringEntry::getName() const
{
    return m_name;
}

uint32 cListBoxStringEntry::getType() const
{
    return PACKAGE_LISTBOX_STRINGS;
}

//////////////////////////////////////////
// The cMListbox class

cCounter cMListbox::m_handleProvider(0);

cMListbox::cMListbox(bool isMultiSelection) :
    cListbox(cSmartPtr<cViewport>(NULL)),
    m_isMultiSelection(isMultiSelection),
    m_oldSelection(NULL)
{
}

cListbox::ListEntryHandle cMListbox::appendEntry(const cPackage& element)
{
    cListbox::ListEntryHandle newID = m_handleProvider.increase();
    const cListBoxStringEntry& listElement = (const cListBoxStringEntry&) element;

    // Create new entry
    cStringEntry newEntry(listElement.getName(), newID);

    // Append the entry
    cLock lock(m_listLock);
    m_list.append(newEntry);
    // Return the ID for this element
    return newID;
}

void cMListbox::deleteEntry(ListEntryHandle id)
{
    // Create equal entry
    cStringEntry oldEntry(cString(), id);

    // Lock the function
    cLock lock(m_listLock);

    // Remove the old-selection if needed. The pointer must be cleared in
    // multi-selection mode too, otherwise it dangles after the removal.
    if (m_oldSelection != NULL)
    {
        // Test if the removed node is the selected node...
        if (m_oldSelection->m_id == id)
        {
            // The selection was being removed.
            m_oldSelection = NULL;
        }
    }

    // Try to remove the entry from list.
    m_list.remove(oldEntry);
}

bool cMListbox::isEntryFocus(const cStringEntry& entry)
{
    return (m_oldSelection == &entry);
}

void cMListbox::itemClicked(ListEntryHandle id, bool multiKey)
{
    // Lock the function
    cLock lock(m_listLock);

    // Try to find the item. Exception will be thrown in case of failure
    cStringEntry& item = getListEntry(id);

    if ((m_isMultiSelection) && (!multiKey))
    {
        // Remove all previous selections
        cList<cStringEntry>::iterator itr = m_list.begin();
        for (; itr != m_list.end(); ++itr)
        {
            (*itr).m_isSelected = false;
        }
    }

    if (item.m_isSelected)
    {
        // The item is selected, remove the selection
        if ((m_isMultiSelection) && (multiKey))
        {
            item.m_isSelected = false;
        }
    } else
    {
        // Select the item
        item.m_isSelected = true;
        if (!m_isMultiSelection)
        {
            // Remove the old selection
            if (m_oldSelection != NULL)
            {
                m_oldSelection->m_isSelected = false;
            }
        }
    }

    // Remember the old selection
    m_oldSelection = &item;
}

void cMListbox::selectPrevious()
{
    // Lock the function
    cLock lock(m_listLock);

    // Remove all previous selections
    cList<cStringEntry>::iterator itr = m_list.begin();
    for (; itr != m_list.end(); ++itr)
    {
        (*itr).m_isSelected = false;
    }

    // Nothing to select in an empty list
    if (m_list.begin() == m_list.end())
    {
        return;
    }

    // Change the selection
    cList<cStringEntry>::iterator old = m_list.begin();
    if (m_oldSelection != NULL)
    {
        itr = m_list.begin();
        for (; itr != m_list.end(); ++itr)
        {
            if (&(*itr) == m_oldSelection)
            {
                // Select the old item...
                break;
            }
            old = itr;
        }
    }

    // Current selection or the first element
    m_oldSelection = &(*old);
    m_oldSelection->m_isSelected = true;

    // Show the item.
    showItem(m_oldSelection->m_id);
}

void cMListbox::selectNext()
{
    // Lock the function
    cLock lock(m_listLock);

    // Remove all previous selections
    cList<cStringEntry>::iterator itr = m_list.begin();
    for (; itr != m_list.end(); ++itr)
    {
        (*itr).m_isSelected = false;
    }

    // Change the selection
    if (m_oldSelection != NULL)
    {
        itr = m_list.begin();
        for (; itr != m_list.end(); ++itr)
        {
            if (&(*itr) == m_oldSelection)
            {
                // Select the next item...
                cList<cStringEntry>::iterator next = itr;
                ++next;

                // Safety the last element
                if (next == m_list.end())
                {
                    next = itr;
                }

                m_oldSelection = &(*next);
                m_oldSelection->m_isSelected = true;

                // Show the item.
                showItem(m_oldSelection->m_id);
                return;
            }
        }
    }

    // Nothing to select in an empty list
    if (m_list.begin() == m_list.end())
    {
        return;
    }

    // No selection or the first element
    cList<cStringEntry>::iterator old = m_list.begin();
    m_oldSelection = &(*old);
    m_oldSelection->m_isSelected = true;

    // Show the item.
    showItem(m_oldSelection->m_id);
}

cListbox::ListEntryHandle cMListbox::appendString(const cString& string)
{
    // Build the entry
    cListBoxStringEntry newEntry(string);
    // Append it
    return appendEntry(newEntry);
}

cMListbox::cStringEntry& cMListbox::getListEntry(ListEntryHandle id)
{
    // Try to find the id.
    cList<cStringEntry>::iterator itr = m_list.begin();
    for (; itr != m_list.end(); ++itr)
    {
        if ((*itr).m_id == id)
        {
            // Found
            return *itr;
        }
    }

    XSTL_THROW(cException, EXCEPTION_FAILED);

    // Make peace for the compiler
    static cStringEntry entry(cListBoxStringEntry(""), 0);
    return entry;
}

cMListbox::cStringEntry::cStringEntry(const cListBoxStringEntry& entry,
                                      ListEntryHandle id) :
    m_entry(entry),
    m_isSelected(false),
    m_id(id)
{
}

bool cMListbox::cStringEntry::operator== (const cStringEntry& other) const
{
    return (m_id == other.m_id);
}
