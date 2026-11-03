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

#ifndef __TBA_STL_GWS_MOTIF_LISTBOX_H
#define __TBA_STL_GWS_MOTIF_LISTBOX_H

/*
 * listbox.h
 *
 * The Motif listbox looking style. The style of the link-list is very simple
 * it contain an elements and a scrolling bars if needed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/list.h"
#include "GWS/gwsdef.h"
#include "GWS/wnd.h"
#include "GWS/listbox.h"
#include "GWS/skin.h"
#include "GWS/ControlsImpl/m_listbox.h"

/*
 * class cMotifStyleListbox
 *
 * The motif style implementation for the listbox
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMotifStyleListbox : public cMListbox
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The default init values for the motif-style list box.
     */
    enum  {
        DefaultLeftIntend = 3,
    };

    /*
     * Default empty constructor.
     */
    cMotifStyleListbox(guint leftIntend = DefaultLeftIntend);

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
     * buttonName - The name that will be shown over the button. Some skins
     *              can take advantage the name as unique identifier to the
     *              button attributes (Like putting images)...
     * region   - The region where the button will be created at.
     * flags    - This is listbox flags, for now the value is equal to zero.
     * viewportFlags - The flags for the viewport window
     * command  - The message to be passed to the 'parent' window inside the
     *            'onCommand()' function when the listbox entry was selected
     * extra    - Data that will be sent back to the parent.
     */
    virtual void create(const cDisplay&     display,
                        const cWnd*         parent,
                        cSmartPtr<cSkin>    skin,
                        const cString&      listboxName,
                        const cRect&        region,
                        cWnd::WindowFlags   flags,
                        cView::ViewportFlags viewportFlags,
                        commandType         command = INVALID_COMMAND,
                        cSmartPtr<cPackage> extra   = cSmartPtr<cPackage>(NULL));

    /*
     * Change the font for the listbox
     */
    void setFont(const cFont& font);

    /*
     * Called when the window is first instance. Calculate the height of the
     * font and store it in m_ht.
     */
    virtual void onCreate();

    /*
     * Handles the drawing for the listbox. Draw all items according to the skin
     * attributes, but in the format of the motif-listbox.
     *
     * dc - The device context for the drawing
     */
    virtual void onPaint(cDC& dc);

    /*
     * Called when the user clicked over some-item (point) at the listbox.
     * Select the item which is clicked according to the multi-selection and the
     * control key.
     *
     * flags - The modes of the keyboard keys as define at the cWnd::MouseButtons
     * point - The point for the item which is clicked
     */
    virtual void onLButtonDown(uint32 flags, const cPoint& point);

    /*
     * Called when the user double clicked over some-item (point) at the listbox
     * Notify the parent over double-clicked (Open items)
     *
     * flags - The modes of the keyboard keys as define at the cWnd::MouseButtons
     * point - The point for the item which is clicked
     */
    virtual void onLButtonDoubleDown(uint32 flags, const cPoint& point);

    /*
     * Handles the up/down buttons for changing the selection and the
     * enter key for double click.
     *
     * TODO:
     *  For any other typing the function should move the selection into the
     *  element which is entered.
     */
    virtual void onChar(uint32 flags, gchar character);

    /*
     * Bold the selection
     */
    virtual void onFocusIn();

    /*
     * Unbold the selection
     */
    virtual void onFocusOut();

    /*
     * Handles the scrolling, returns the scrolling progress according to the
     * selected fonts.
     */
    virtual guint getScrollWidth() const;
    virtual guint getScrollPageWidth() const;
    virtual guint getScrollHeight() const;
    virtual guint getScrollPageHeight() const;

    /*
     * Overwrite the behavior of the append and remove nodes in order to
     * change the size of the viewport.
     * See cMListbox for more information
     */
    virtual ListEntryHandle appendEntry(const cPackage& element);
    virtual void deleteEntry(ListEntryHandle id);

protected:
    /*
     * The function should be implement by the control style class. The
     * function is called in order to define that a new menu item is in
     * focus and it should be visible to the user (by changing scrolling,
     * or whatever).
     *
     * id - The id inside the link-list of the selected item.
     *
     * NOTE: The function is called only and only when the m_listLock is
     *       acquired!
     */
    virtual void showItem(ListEntryHandle id);

private:
    /*
     * Translate position within the listbox into entry at the link-list.
     *
     * position - The mouse position
     *
     * Returns iterator within the link-list
     * This call is not thread-safe.
     */
    cList<cStringEntry>::iterator getHandleByPosition(const cPoint& position);

    /*
     * Return the width of the viewport
     */
    guint getViewportWidth();

    /*
     * Return the height of the viewport
     */
    guint getViewportHeight();

    // The font and the font height
    cFont m_font;
    guint m_ht;

    // Is the window in focus
    bool m_isFocus;

    // The left intend. Number of pixels for alignment
    guint m_leftIntend;
};

#endif // __TBA_STL_GWS_MOTIF_LISTBOX_H
