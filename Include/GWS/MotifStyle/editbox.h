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

#ifndef __TBA_STL_GWS_MOTIF_EDIT_H
#define __TBA_STL_GWS_MOTIF_EDIT_H

/*
 * editbox.h
 *
 * The Motif edit box looking style.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/wnd.h"
#include "GWS/editbox.h"
#include "GWS/font.h"
#include "GWS/rect.h"
#include "GWS/point.h"
#include "GWS/ControlsImpl/m_editbox.h"
#include "GWS/MotifStyle/caret.h"

/*
 * class cMotifEdit
 *
 * The complete cEdit declarations.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMotifEdit : public cMEdit
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The default init values for the motif-style edit box.
     */
    enum  {
        // The default number of spaces for a tab character
        DEFAULT_EDIT_TBASPACE = 4,
        // The number of pixels insert as the beginning of the editbox.
        DEFAULT_EDIT_LEFT_INTEND = 3,
    };

    /*
     * Constructor.
     *
     * leftIntend - The number of pixels between the start of the edit box to
     *              the text
     * tabSpace   - The number of space character for the output tab character
     * pageLines  - How many lines grows a page-down/page-up contains
     */
    cMotifEdit(uint leftIntend = DEFAULT_EDIT_LEFT_INTEND,
               uint tabSpace   = DEFAULT_EDIT_TBASPACE,
               uint pageLines  = cMEdit::DefaultPageLine);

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
     * viewportFlags - The view-port styles
     * editboxFlags  - The editbox flags
     */
    virtual void create(const cDisplay&      display,
                        const cWnd*          parent,
                        cSmartPtr<cSkin>     skin,
                        const cRect&         region,
                        cWnd::WindowFlags    flags,
                        cView::ViewportFlags viewportFlags,
                        cEdit::EditboxFlags  editboxFlags);

    /*
     * Changes the font in the edit-box. The function also changes the caret
     * size to be match to the new font.
     *
     * font - The new font to be use.
     */
    virtual void setFont(const cFont& font);

    // Events

    /*
     * Fix up font settings.
     */
    virtual void onCreate();

    /*
     * Draws the edit box. The function also draws the caret.
     */
    virtual void onPaint(cDC& dc);

    /*
     * Returns the update region need to be drawn in case the text in the
     * position (x,y) was modified. This rectangle should include all text
     * until the end of the line, if some character entered in the middle.
     */
    virtual const cRect getUpdate(uint textCaretPositionX,
                                  uint textCaretPositionY);

    /*
     * Creates a caret and place it in 'm_caret'. The destructor must free the
     * variable
     */
    virtual void createCaret();

    /*
     * Returns the coordinate for the caret placement according to the text
     * location.
     *
     * textCaretPositionX - The position of the caret from the beginning of the
     *                      line. 0 means the before the text.
     * textCaretPositionY - The line number where the caret is pointed at.
     */
    virtual const cPoint getCaret(uint textCaretPositionX,
                                  uint textCaretPositionY);


    /*
     * This function called when the caret needs to move to location 'pt'. This
     * could happen if the mouse clicked inside the edit-box.
     *
     * pt        - The point to be translated.
     * outCaretX - Needs to be fill with the new caret X position.
     * outCaretY - Needs to be fill with the new caret Y position.
     */
    virtual void getCaretLocation(const cPoint& pt,
                                  uint& outCaretX,
                                  uint& outCaretY);

    // Scrolling

    /*
     * Called when the number of lines has changed.
     * Fix up the scrolling height for the scrolling
     */
    virtual void newLines(uint numberOfLines);

    /*
     * Called to notify a new maximum line that contains most of the character.
     * TODO: Change the MAX-X to the number of pixels and not characters!
     */
    virtual void newRaw(const cString& raw);

    /*
     * The scrolling settings.
     */
    virtual guint getScrollWidth() const;
    virtual guint getScrollPageWidth() const;
    virtual guint getScrollHeight() const;
    virtual guint getScrollPageHeight() const;

protected:
    /*
     * Fix up the string 'org' and replace all tabs ('\t') with 'tab' string
     *
     * org - The original string to replace
     * tab - The tab string to be used
     */
    const cString fixUpTab(const cString& org, const cString& tab);

    /*
     * Uses the last m_viewportHeight and m_viewportWidth in order to update
     * the view-port range.
     */
    void updateViewport();

    /*
     * Draw a text into the screen. The text is drawn according to the
     * attributes of the editbox
     *
     * dc   - The device context to be used for the text
     * x,y  - The position of the text
     * text - The character to send to the output device
     * textLength - The number of characters inside the buffer 'text'
     * isSelected - true will mark the text as the selection.
     */
    void drawText(cDC& dc,
                  guint x, guint y,
                  const character* text, uint textLength,
                  bool isSelected);

    // The font to be use in the edit-box.
    cFont m_font;

    // The height of each line. (Decent*2 + Ascent)
    guint m_ht;

    // The estimate width of a single character
    guint m_scrollWidth;

    // The number of pixels for the left intend
    uint m_leftIntend;

    /// Vertical margin for multiline text, in device pixels. Motif has no margin.
    uint m_multilineMargin = 0;

    /// @return The inset shared by painting, hit testing and caret positioning.
    gint topInset() const { return m_isMultiline ? (gint)m_multilineMargin : 0; }

    // A string that describes a single tab character
    cString m_tab;

    // The view-port height
    guint m_numberOfLines;

    // The view-port width
    cString m_maximizedLine;
    guint m_viewportWidth;

private:
    // Deny copy-constructor and operator =
    cMotifEdit(const cMotifEdit& other);
    cMotifEdit& operator = (const cMotifEdit& other);
};

#endif // __TBA_STL_GWS_MOTIF_EDIT_H
