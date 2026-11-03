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

#ifndef __TBA_STL_GWS_LISTBOX_H
#define __TBA_STL_GWS_LISTBOX_H

/*
 * listbox.h
 *
 * Declare the abstract class cListbox. This class is an interface used for
 * every listbox in the GWS system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/skin.h"
#include "GWS/gwsdef.h"
#include "GWS/commands.h"
#include "GWS/wnd.h"
#include "GWS/view.h"

/*
 * class cListbox
 *
 * Defines the interface for listbox. The listbox shows entries as a list. Each
 * element has a unique ID. The ID is used to identify the entry. The entry
 * context is dynamic and depend over the list-box implementation. It can be a
 * string which will be displayed over the entire list. It can be a name and an
 * icon. It can be several of entry (For multiple column listbox)...
 * The tree component can use the list-box in order to display the tree.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cListbox : public cView {
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    // The handle type
    typedef uint32 ListEntryHandle;

    /*
     * Default constructor
     */
    cListbox(cSmartPtr<cViewport> viewport = cSmartPtr<cViewport>(NULL));

    /*
     * Create a listbox on a parent window.
     *
     * display - The display to be use.
     * parent  - The parent window where the button will be created. Although
     *           some graphic system will allow to create a button by itself
     *           (without a parent), we strongly recommend to pass a non-NULL
     *           value.
     * skin    - The skin of the button. Used to determine variable for the
     *           button. Notice that the skin type must be working with the
     *           button type.
     * listboxName - The name of the listbox control.
     * region   - The region where the button will be created at.
     * flags    - This is listbox flags, for now the value is equal to zero.
     * viewportFlags - The flags for the viewport window
     * command  - The message to be passed to the 'parent' window inside the
     *            'onCommand()' function when the listbox entry was selected
     * extra    - Data that will be sends back to the parent.
     */
    virtual void create(const cDisplay&      display,
                        const cWnd*          parent,
                        cSmartPtr<cSkin>     skin,
                        const cString&       listboxName,
                        const cRect&         region,
                        cWnd::WindowFlags    flags,
                        cView::ViewportFlags viewportFlags,
                        commandType          command = INVALID_COMMAND,
                        cSmartPtr<cPackage>  extra   = cSmartPtr<cPackage>(NULL)) = 0;

    // Listbox methods

    /*
     * The function append an entry to the link-list.
     *
     * element - The component which store the information for the display
     *           list.
     *
     * The function returns an handle which is used as identifier of the
     * element. Using this identifier the list element can be deleted or
     * changed.
     */
    virtual ListEntryHandle appendEntry(const cPackage& element) = 0;

    /*
     * Delete an entry from the list-box.
     */
    virtual void deleteEntry(ListEntryHandle id) = 0;

    /*
     * This function is a factory for the cPackage class which is used at
     * the 'appendEntry' function. The function builds from a string a
     * cPackage listbox entry and append it to the listbox. The string may
     * contain a 'separation' or special character which notify the factory
     * how to create the entry.
     *
     * string - The information encoded to text-string to append
     *
     * The function returns an handle which is used as identifier of the
     * element. Using this identifier the list element can be deleted or
     * changed.
     */
    virtual ListEntryHandle appendString(const cString& string) = 0;

private:
    // Deny copy-constructor and operator =
    cListbox(const cListbox& other);
    cListbox& operator = (const cListbox& other);
};

#endif // __TBA_STL_GWS_LISTBOX_H
