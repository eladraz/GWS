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

#ifndef __TBA_STL_GWS_EDIT_H
#define __TBA_STL_GWS_EDIT_H

/*
 * editbox.h
 *
 * Declare first level abstract class for the cEdit controls.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "xStl/utils/callbacker.h"
#include "GWS/wnd.h"
#include "GWS/view.h"
#include "GWS/dc.h"
#include "GWS/font.h"
#include "GWS/display.h"
#include "GWS/skin.h"

/*
 * class cEdit
 *
 * Declare functions needed to be enforce by all edit controls
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cEdit : public cView {
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The flags for the editbox
     */
    enum {
        // The editbox contains number of lines
        EditBoxMultiline   = (1),
        // The editbox text is secret
        // EditBoxPassword   = (2),
        // The editbox is read-only
        EditBoxReadOnly   = (4)
    };
    typedef uint32 EditboxFlags;

    /*
     * Default constructor
     */
    cEdit(cSmartPtr<cViewport> viewport = cSmartPtr<cViewport>(NULL));

    /*
     * Creates an editbox control inside the parent.
     *
     * display - The display to be use.
     * parent  - The parent window where the edit will be created. Although
     *           some graphic system will allow to create a scroll by itself
     *           (without a parent), we strongly recommend to pass a non-NULL
     *           value.
     * skin    - The skin of the editbox. Used to determine variable for the
     *           editbox. Notice that the skin type must be working with the
     *           editbox type.
     * region  - The region where the scroll will be created at.
     * flags   - The window style flags
     * viewportFlags - The viewport styles
     * editboxFlags  - The editbox flags
     */
    virtual void create(const cDisplay&      display,
                        const cWnd*          parent,
                        cSmartPtr<cSkin>     skin,
                        const cRect&         region,
                        cWnd::WindowFlags    flags,
                        cView::ViewportFlags viewportFlags,
                        cEdit::EditboxFlags  editboxFlags) = 0;

    // Functions to be done

    /*
     * Returns a copy of the text entered inside the textbox.
     * The function should lock the text to prevent race conditions
     */
    virtual cSmartPtr<cString> getText() const = 0;

    /*
     * Change the text inside the textbox. This function causes the control to
     * draw itself.
     *
     * text - The new text to be visible.
     *
     * The setText should be called only after the call to 'create()' exception
     * should be thrown otherwise.
     */
    virtual void setText(const cString& text) = 0;

    /*
     * Change the text inside the textbox. This function causes the control to
     * draw itself.
     *
     * text   - The new text to be visible.
     * length - The number of character in the text
     *
     * The setText should be called only after the call to 'create()' exception
     * should be thrown otherwise.
     */
    virtual void setText(const character* text, uint length) = 0;

    /*
     * Append text to the end of the control.
     */
    virtual void appendText(const cString& text) = 0;

    /*
     * Changes the location of the caret. The caret will be moved to the nearest
     * possible location neer (x,y) character from the text.
     * NOTE: (0,0) is the upper-left corner.
     */
    virtual void setCaret(uint caretX, uint caretY) = 0;

    /*
     * Changes the font in the edit-box. The function also changes the caret
     * size to be match to the new font.
     *
     * font - The new font to be use.
     */
    virtual void setFont(const cFont& font) = 0;

    // Selection functions

    /*
     * Return the selection as a string. The string can be expand over more then
     * one line (\n separate between the lines).
     * If the selection is empty cString() will be returned
     */
    virtual cSmartPtr<cString> getSelection() = 0;

    /*
     * Delete the selection from the text.
     */
    virtual void deleteSelection() = 0;


    // Events for the editbox

    /*
     * Register a new callback for change-event. See "cCallbackPtr" for
     * explanation on callback implementation
     */
    void setChangeEventNotification(const cCallbackPtr& changeEvent);

protected:
    /*
     * Called by the implementer to indicate a new CHANGE event is posted.
     */
    void internalPostOnChangeEvent();

private:
    // Deny operator = and copy-constructor
    cEdit(const cEdit& other);
    cEdit& operator = (const cEdit& other);

    // The change event callback
    cCallbackPtr m_changeEvent;
};

#endif // __TBA_STL_GWS_EDIT_H
