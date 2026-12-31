/*
 * Copyright (c) 2026, Elad Raz. All rights reserved.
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

#ifndef GWS_POPUPMENU_H
#define GWS_POPUPMENU_H

/**
 * @file popupMenu.h
 * @brief Reusable owner-drawn popup-menu and script-dialog presentation.
 * @author Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "GWS/dc.h"

/** @brief Draw and navigate a popup from an application-owned row array. */
class cPopupMenu
{
public:
    /** @brief Presentation attributes for one popup row. */
    struct cItem
    {
        cString label; ///< Primary command text.
        cString detail; ///< Optional shortcut or secondary text.
        bool enabled; ///< Disabled rows cannot be activated or selected.
        bool separatorBefore; ///< Draw a divider above this row when visible.
        bool submenu; ///< Show a disclosure arrow for a child menu supplied by the owner.

        /** @brief Initialize a display row.
         * @param text Primary text.
         * @param hint Optional secondary text.
         * @param canActivate Whether the row can be selected and activated.
         * @param divider Whether a divider precedes the row.
         * @param child Whether activating this row opens a submenu.
         */
        cItem(const cString& text = cString(), const cString& hint = cString(),
              bool canActivate = true, bool divider = false, bool child = false) :
            label(text), detail(hint), enabled(canActivate), separatorBefore(divider),
            submenu(child) {}
    };

    /** @return Row height in device pixels for the active ModernStyle density. */
    static gint rowHeight();

    /**
     * @brief Paint a bounded, scrollable menu using the active ModernStyle palette.
     * @param dc Borrowed paint context.
     * @param items Rows in display order.
     * @param first First visible row.
     * @param selected Highlighted row, or (uint)-1 for no selection.
     * @param visible Number of rows to paint.
     * @param left Popup left edge.
     * @param top Popup top edge.
     * @param width Popup width.
     */
    static void paint(cDC& dc, const cArray<cItem>& items, uint first, uint selected,
                      uint visible, gint left, gint top, gint width);

    /**
     * @brief Find the row under a point inside the popup.
     * @param items Current rows.
     * @param first First visible row.
     * @param visible Number of visible rows.
     * @param left Popup left edge.
     * @param top Popup top edge.
     * @param width Popup width.
     * @param pointX Point X in the same coordinate space.
     * @param pointY Point Y in the same coordinate space.
     * @param index Receives the row index when the point is over a row.
     * @return True when the point is inside an existing visible row.
     */
    static bool hitTest(const cArray<cItem>& items, uint first, uint visible,
                        gint left, gint top, gint width, gint pointX, gint pointY,
                        uint& index);

    /**
     * @brief Move to the next enabled row and keep it in the visible page.
     * @param items Current rows.
     * @param delta Negative for up, positive for down.
     * @param selected In/out selected index; (uint)-1 starts at an edge.
     * @param first In/out first visible row.
     * @param visible Visible row count.
     */
    static void move(const cArray<cItem>& items, int delta, uint& selected,
                     uint& first, uint visible);

    /**
     * @brief Scroll the viewport by one row without skipping disabled entries.
     * @param items Current rows.
     * @param delta Negative for up, positive for down.
     * @param first In/out first visible row.
     * @param visible Visible row count.
     */
    static void scroll(const cArray<cItem>& items, int delta, uint& first, uint visible);
};

/** @brief Render alert, confirm and prompt dialogs without owning browser state. */
class cDialog
{
public:
    /** @brief Button result for a pointer position. */
    enum Button { NO_BUTTON, CANCEL_BUTTON, ACCEPT_BUTTON };

    /**
     * @brief Paint a bounded script dialog while keeping its trusted origin distinct.
     * @param dc Borrowed paint context.
     * @param clientWidth Width of the page client area in device pixels.
     * @param origin Origin supplied by the browser, never page script text.
     * @param message Untrusted, plain-text page message.
     * @param prompt True for a prompt with an editable answer field.
     * @param hasCancel True when the dialog has a cancel control.
     * @param answer Current prompt input.
     * @param replaceAnswer Whether the next character replaces the initial value.
     * @param line Selected wrapped message line.
     * @param lineCount Receives the number of wrapped message lines.
     */
    static void paint(cDC& dc, gint clientWidth, const cString& origin,
                      const cString& message, bool prompt, const cString& answer,
                      bool hasCancel, bool replaceAnswer,
                      uint& line, uint& lineCount);

    /**
     * @brief Resolve clicks on the affirmative and cancel controls.
     * @param pointX Point X in client coordinates.
     * @param pointY Point Y in client coordinates.
     * @param clientWidth Dialog client width.
     * @param hasCancel True when this dialog presents a cancel button.
     * @return The activated button or NO_BUTTON.
     */
    static Button hitButton(gint pointX, gint pointY, gint clientWidth, bool hasCancel);

    /**
     * @brief Apply one printable key or backspace to a prompt value.
     * @param key GWS key or character.
     * @param answer In/out prompt text.
     * @param replaceAnswer In/out initial-value replacement flag.
     * @param maximum Maximum number of UTF-16 code units to retain.
     * @return True if the key changed the prompt value.
     */
    static bool editPrompt(gchar key, cString& answer, bool& replaceAnswer,
                           uint maximum);
};

#endif // GWS_POPUPMENU_H
