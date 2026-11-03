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

#ifndef __TBA_STL_GWS_MEDIT_H
#define __TBA_STL_GWS_MEDIT_H

/*
 * m_editbox.h
 *
 * Declare second level abstract class for the cEdit controls.
 * Handles all communicate with the cWnd control, input messages for the edit
 * control, all special keys (delete, backspace, left, right).
 * The only thing left to implement is the drawing function
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/os/mutex.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/editbox.h"
#include "GWS/caret.h"
#include "GWS/keycode.h"
#include "GWS/skin.h"
#include "GWS/scrollbar.h"

/*
 * class cMEdit
 *
 * Declare on GDI function's needed to be enforce implement the communication
 * with the cWnd device.
 *
 * NOTE: This class is thread-safe
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMEdit : public cEdit
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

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
                        cEdit::EditboxFlags  editboxFlags);

    /* Functions to be done */
    /*
     * Returns a copy of the text entered inside the textbox.
     * The function should lock the text to prevent race conditions
     */
    virtual cSmartPtr<cString> getText() const;

    /*
     * Change the text inside the textbox. This function causes the control to
     * draw itself.
     * The text is split to lines when the '\n' character is shown.
     * All non character are ignored.
     */
    virtual void setText(const cString& text);

    /*
     * Change the text inside the textbox. This function causes the control to
     * draw itself.
     */
    virtual void setText(const character* text, uint length);

    /*
     * See cEdit::appendText
     */
    virtual void appendText(const cString& text);

    /*
     * See cEdit::setCaret
     */
    virtual void setCaret(uint caretX, uint caretY);

    /*
     * Return the selection as a string. The string can be expand over more then
     * one line (\n separate between the lines).
     * If the selection is empty cString() will be returned.
     */
    virtual cSmartPtr<cString> getSelection();

    /*
     * Delete the selection from the text.
     */
    virtual void deleteSelection();

    /*
     * Create the caret.
     */
    virtual void onCreate();

    /*
     * Handle the input for a key.
     * Add the key into the data-struct and sends PAINT to the region need
     * to be draw.
     */
    virtual void onChar(uint32 flags, gchar key);

    /*
     * Grab the focus of the keyboard and mark start of selection
     */
    virtual void onLButtonDown(uint32 flags, const cPoint& point);

    /*
     * Mark the end of the selection
     */
    virtual void onLButtonUp(uint32 flags, const cPoint& point);

    /*
     * When the left-button is pressed the selection is changing
     */
    virtual void onMouseMove(uint32 flags, const cPoint& point);

    /*
     * The keyboard focus is over our little edit-box. Display the caret.
     */
    virtual void onFocusIn();

    /*
     * The keyboard focus disappear from our little edit-box. Hide caret.
     */
    virtual void onFocusOut();

    /*
     * The caret blinking timer (see cCaret::getBlinkTime).
     */
    virtual void onTimer(guint id);


    /* Events must be handled */

    /*
     * In order to create your own editbox style you should overload this
     * function and create your own drawing implementation.
     *
     * Use the 'm_inputText' to draw the text. Use clipping for multi-line
     * strings (Avoids unrequired call to textout())
     *
     * virtual void onPaint(cDC & dc);
     */

    /*
     * Returns the update region need to be drawn in case the text in the
     * position (x,y) was modified. This rectangle should include all text
     * until the end of the line, if some character entered in the middle.
     */
    virtual const cRect getUpdate(uint textCaretPositionX,
                                  uint textCaretPositionY) = 0;
    /*
     * Creates a caret and place it in 'm_caret'.
     * This function will be called when the edit box is created (During
     * onCreate() callback)
     */
    virtual void createCaret() = 0;

    /*
     * Returns the coordinate for the caret placement according to the text
     * location.
     *
     * textCaretPositionX - The position of the caret from the beginning of the
     *                      line. 0 means the before the text.
     * textCaretPositionY - The line number where the caret is pointed at.
     */
    virtual const cPoint getCaret(uint textCaretPositionX,
                                  uint textCaretPositionY) = 0;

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
                                  uint& outCaretY) = 0;

    /* Viewport scrolling */

    /*
     * Called when the number of lines has changed. The function should change
     * the viewport rectangle and select a new position for the scroll-bars
     *
     * numberOfLines - The vertical scroll length.
     */
    virtual void newLines(uint numberOfLines) = 0;

    /*
     * Return the number of pixels for a single line.
     * This number should be use in calculating the horizontal scroll-bar.
     * Since Windows does not implement this feature I will wait for a while.
     * TODO:
     */
    //virtual guint getLineWidth(const cString& raw) = 0;

    /*
     * Called to notify a new line.
     * This function should handles the horizontal scrolling to allow the
     * maximum text to be inside the scroll region.
     */
    virtual void newRaw(const cString& raw) = 0;

protected:
    // The default page line value
    enum { DefaultPageLine = 20 };
    // The id of the caret blinking timer
    enum { CaretBlinkTimerId = 1 };

    /*
     * Show the caret now and restart its blinking period (if it blinks), so
     * the caret stays visible while the user types or moves it.
     */
    void restartCaretBlink();


    /*
     * Constructor. Init members of the cMEdit class.
     *
     * pageLines - How many lines PAGE-UP and PAGE-DOWN stand on.
     *
     * NOTE: You can change dynamic the page count by changing the
     *       protected 'm_pageLines'. This is good when onSize() called.
     */
    cMEdit(uint pageLines = DefaultPageLine);

    /*
     * Called when the m_caretPosition? is change and the caret should change
     * it's position.
     * The function also called the 'fixScroll' to move the scrolling if needed
     */
    void changeCaret();

    /*
     * Moves all lines by one up. This called happen if one line erased.
     *
     * startIndex - The index of the erased line.
     * count      - The number of lines to move
     *
     * Returns the update for the region. (Only for count = 1)
     */
    const cRect moveLinesUp(uint startIndex, uint count = 1);

    /* Members */
    // Pointer to the caret
    cSmartPtr<cCaret> m_caret;

    // The text of the edit-box divided by line
    mutable cMutex m_inputTextLock;
    cArray<cString> m_inputText;

    // Is the selection is active
    bool m_isSelection;

    // The start of the selection
    uint m_selectionStartLine;
    uint m_selectionStartChar;

    // The end of the selection
    uint m_selectionEndLine;
    uint m_selectionEndChar;

    // Should the keyboard be used to change the text?
    bool m_isReadonly;

    // Should \n be acceptable?
    bool m_isMultiline;

    // Should draw caret? (There is a focus)
    bool m_isFocus;

    // The real position within the line. (And not the remember line)
    uint m_linePosition;

    // The position of the caret from the beginning of the line. 0 means the
    // caret place before the text.
    uint m_caretPositionX;

    // The line number where the caret is pointed at
    uint m_caretPositionY;

    /* Horizontal scrolling */
    // The length in pixels for the most longer line in the text
    guint m_maxX;

    // The position of the most longer line in the text. If this line is
    // changes the horizontal scroll should be reduce.
    // Since Windows does not implement this feature I will wait for a while.
    // TODO.
    //uint m_maxXline;

    // How many lines PAGE-UP and PAGE-DOWN stand on.
    uint m_pageLines;

private:
    /*
     * For movable keys, start the selection marker if the shift is pressed
     * and the selection is not present.
     * Uses the current position of the caret
     */
    void startSelection(uint32 flags);

    /*
     * For movable keys, mark the end of the selection.
     * Uses the current position of the caret
     */
    void endSelection(uint32 flags);

    /*
     * Erase the selection if exist.
     */
    void disableSelection();

    // Is the left-button pressed (For selection)
    bool m_isLButtonDown;
};

#endif // __TBA_STL_GWS_MEDIT_H
