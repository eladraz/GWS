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

#ifndef __TBA_STL_GWS_MLISTBOX_H
#define __TBA_STL_GWS_MLISTBOX_H

/*
 * m_listbox.h
 *
 * A simple half implementation of the listbox interface with simple string
 * implementation. Each element of the list is a string.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/list.h"
#include "xStl/data/counter.h"
#include "xStl/os/mutex.h"
#include "GWS/gwsdef.h"
#include "GWS/listbox.h"
#include "GWS/wnd.h"
#include "GWS/skin.h"

/*
 * class cListBoxStringEntry
 *
 * Defines the entry for the link-list.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cListBoxStringEntry : public cPackage
{
public:
    /*
     * Default constructor.
     *
     * name - The name for the listbox entry
     */
    cListBoxStringEntry(const cString& name);

    /*
     * Copy constructor and operator= will generate normally.
     */

    /*
     * Change the displayed name for the entry
     *
     * name - The name for the listbox entry
     */
    void setName(const cString& name);

    /*
     * Return the name for the entry
     */
    const cString& getName() const;

    /*
     * Return the RTTI value for the cListBoxStringEntry class.
     */
    virtual uint32 getType() const;

private:
    // The string
    cString m_name;
};


/*
 * class cMListbox
 *
 * The half-implementation class. The functions appendEntry and deleteEntry are
 * implements using the cListBoxStringEntry type, which define for the entry one
 * attribute: The name for the displayed string.
 *
 * The inherit class should draw the link-list over the screen, the class should
 * implement the following functions:
 *  - OnPaint() for drawing the elements
 *  - Click functions over the items
 *
 * This class is thread-safe.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMListbox : public cListbox
{
public:
    /*
     * Constructor.
     *
     * isMultiSelection - If true, the list-box can contain more then one selection
     */
    cMListbox(bool isMultiSelection = false);

    /*
     * The function append an entry to the link-list. The 'element' should
     * be from type cListBoxStringEntry class.
     *
     * element - An cListBoxStringEntry entry. Contain the string which will
     *           displayed in the
     *
     * The function returns an handle which is used as identifier of the
     * element. Using this identifier the list element can be deleted or
     * changed.
     */
    virtual ListEntryHandle appendEntry(const cPackage& element);

    /*
     * Delete an entry from the list-box.
     */
    virtual void deleteEntry(ListEntryHandle id);

    /*
     * Create a simple string entry using the cListBoxStringEntry class
     *
     * string - The information encoded to text-string to append
     *
     * The function returns an handle which is used as identifier of the
     * element. Using this identifier the list element can be deleted or
     * changed.
     */
    virtual ListEntryHandle appendString(const cString& string);

protected:
    // The entry for the link-list of the listbox...
    class cStringEntry
    {
    public:
        /*
         * Default constructor
         *
         * entry - The name entry.
         * id - The id for the entry
         */
        cStringEntry(const cListBoxStringEntry& entry,
                     ListEntryHandle id);

        /*
         * Copy-constructor and operator = will be generate by the compiler
         */

        /*
         * operator ==, compare ONLY if the IDs are equals.
         */
        bool operator== (const cStringEntry& other) const;

        // The displayed name
        cListBoxStringEntry m_entry;
        // Is the item in select mode
        bool m_isSelected;
        // The handle ID.
        cListbox::ListEntryHandle m_id;
    };

    /*
     * Return whether the drawn element is the focus by the previous selection
     * item.
     *
     * This call is not protected by the mutex.
     */
    bool isEntryFocus(const cStringEntry& entry);

    /*
     * This function should be called by the control implementation class
     * in order to notify a click over the item list. This function make
     * sure that the selection will be change (remove/appended/changed)
     * according to the click item
     *
     * id - The selected item which pressed.
     * multiKey - Set to true if the multi-selection key is enable
     *
     * This function is not-thread safe and should be protected by the calling
     * function.
     * Exception will be thrown if the id is invalid
     */
    void itemClicked(ListEntryHandle id, bool multiKey);

    /*
     * Change the selection to the previous selected item
     */
    void selectPrevious();

    /*
     * Change the selection to the next selected item
     */
    void selectNext();

    /*
     * The function should be implement by the control style class. The
     * function is called in order to define that a new menu item is in
     * focus and it's should be visible to the user (by changing scrolling,
     * or whatever).
     *
     * id - The id inside the link-list of the selected item.
     *
     * NOTE: The function is called only and only when the m_listLock is
     *       acquired!
     */
    virtual void showItem(ListEntryHandle id) = 0;

    // The lockable for the link-list.
    cMutex m_listLock;

    // The list of all elements
    cList<cStringEntry> m_list;

private:
    /*
     * Scan the link-list and return the entry corresponded to the handle-id
     *
     * id - The link-list ID to match
     *
     * This function is not-thread safe and should be protected by the calling
     * function.
     * Exception will be thrown if the id is invalid
     */
    cStringEntry& getListEntry(ListEntryHandle id);

    // The selection method. True means multi elements selections
    bool m_isMultiSelection;

    // The old selection pointer. This variable is valid only is the
    // m_isMultiSelection is false
    cStringEntry* m_oldSelection;

    // Give a unique ID to controls in the system
    static cCounter m_handleProvider;
};

#endif // __TBA_STL_GWS_MLISTBOX_H
