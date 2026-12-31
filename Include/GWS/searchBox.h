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

/**
 * @file searchBox.h
 * @brief Reusable single-line search/address input state, painting and events.
 * @author Elad Raz <e@eladraz.com>
 */

#ifndef GWS_SEARCH_BOX_H
#define GWS_SEARCH_BOX_H

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"

typedef int32 gint;

class cDC;
class cFont;
class cPixmap;
class cRect;
class cModernStyle;

/**
 * @brief Own the generic text-edit model and draw/interact with a search field.
 *
 * The public edit members intentionally retain the names and semantics used
 * by Chevron's per-tab editor. Derive a browser-specific editor from this
 * class to add navigation state without duplicating text, caret or selection.
 * Icons are borrowed pixmaps; their owner must keep them alive while set.
 * cDC arguments are borrowed and are never retained or released.
 */
class cSearchBox
{
public:
    /** @brief Meaning of a keyboard action consumed by handleKey(). */
    enum KeyResult
    {
        KeyIgnored,
        KeyChanged,
        KeySubmit,
        KeyCanceled,
        KeySuggestionAccepted
    };

    /** @brief Result of a pointer press in or adjacent to the field. */
    enum MouseResult
    {
        MouseIgnored,
        MouseText,
        MouseCleared,
        MouseSuggestion,
        MouseLeadingIcon,
        MouseTrailingIcon
    };

    cString text;           ///< Editable value, independent of an external result.
    uint cursor;            ///< Insertion point in character/code-unit offsets.
    bool selected;          ///< Replace the highlighted range on the next edit.
    uint anchor;            ///< Stationary end of the selected range.
    bool editing;           ///< Whether this editor currently owns keyboard focus.

    /** @brief Construct an empty field with the standard 16384-unit limit. */
    cSearchBox();

    /** @brief Locate the first unit of the current selection, or the caret.
     * @return Selection start or cursor when the selection is empty.
     */
    uint begin() const;

    /** @brief Locate the unit after the current selection, or the caret.
     * @return Selection end or cursor when the selection is empty.
     */
    uint end() const;

    /** @brief Select all current text. */
    void selectAll();

    /** @brief Replace selected text with value, retaining the historical size cap.
     * @param value Text to insert.
     * @return True when the replacement fit and was applied.
     */
    bool replace(const cString& value);

    /** @brief Set the visible hint used while the field is empty.
     * @param placeholder Hint text; an empty value disables it.
     */
    void setPlaceholder(const cString& placeholder);

    /** @brief Configure an optional leading image.
     * @param icon Borrowed pixmap, or NULL to remove it.
     */
    void setLeadingIcon(cPixmap* icon);

    /** @brief Configure an optional trailing image.
     * @param icon Borrowed pixmap, or NULL to remove it.
     */
    void setTrailingIcon(cPixmap* icon);

    /** @brief Enable or disable the built-in trailing clear affordance.
     * @param enabled True to show the clear button when text is nonempty.
     */
    void setClearEnabled(bool enabled);

    /** @brief Remove all suggestions and dismiss the popup. */
    void clearSuggestions();

    /** @brief Append one suggestion and show the suggestion popup.
     * @param suggestion Text to offer.
     */
    void addSuggestion(const cString& suggestion);

    /** @brief Select the active suggestion row.
     * @param index Zero-based index; out-of-range values are ignored.
     */
    void setSuggestionSelection(uint index);

    /** @brief Read a suggestion without transferring ownership.
     * @param index Valid zero-based suggestion index.
     * @return The requested suggestion.
     */
    const cString& suggestion(uint index) const;

    /** @brief Return the number of available suggestions. */
    uint suggestionCount() const;

    /** @brief Whether the suggestion popup is currently visible. */
    bool suggestionsVisible() const;

    /** @brief Find the nearest visible insertion point using the supplied font.
     * @param dc Borrowed drawing context used for text measurements.
     * @param font Font used by the composite field.
     * @param x Horizontal distance from the field's text origin.
     * @param limit Available text width in pixels.
     * @return The closest visible insertion point.
     */
    uint position(cDC& dc, const cFont& font, gint x, uint limit) const;

    /** @brief Paint text, placeholder, selection and caret inside a composite field.
     * @param dc Borrowed drawing context.
     * @param font Font used by the caller's field.
     * @param x Left edge of the text region.
     * @param centerY Vertical center of the text cell.
     * @param limit Maximum visible text width.
     * @param focus Whether the caret/selection should be shown.
     * @param placeholder Hint used when the edit text is empty.
     */
    void paintText(cDC& dc, const cFont& font, gint x, gint centerY, uint limit,
                   bool focus, const cString& placeholder) const;

    /** @brief Paint the field and any suggestion popup using the current ModernStyle.
     * @param dc Borrowed drawing context.
     * @param bounds Field rectangle in the DC's coordinate system.
     */
    void paint(cDC& dc, const cRect& bounds) const;

    /** @brief Apply a pointer press to the field, clear affordance or popup.
     * @param dc Borrowed context used to measure visible text.
     * @param bounds Field rectangle in the DC's coordinate system.
     * @param x Pointer x coordinate in the same coordinate system.
     * @param y Pointer y coordinate in the same coordinate system.
     * @return The action performed; icon actions are left to the caller.
     */
    MouseResult mouseDown(cDC& dc, const cRect& bounds, gint x, gint y);

    /** @brief Update hover selection in the suggestion popup.
     * @param bounds Field rectangle in the DC's coordinate system.
     * @param x Pointer x coordinate.
     * @param y Pointer y coordinate.
     * @return True if the highlighted row changed.
     */
    bool mouseMove(const cRect& bounds, gint x, gint y);

    /** @brief Handle one key, including caret movement and suggestion navigation.
     * @param key Printable character or GWS virtual key.
     * @param shift Extend the selection when moving the caret.
     * @param control Whether Control is held.
     * @return Semantic event for the caller (submit/cancel are not performed here).
     */
    KeyResult handleKey(uint16 key, bool shift = false, bool control = false);

private:
    cString m_placeholder;
    cPixmap* m_leadingIcon;
    cPixmap* m_trailingIcon;
    cArray<cString> m_suggestions;
    uint m_suggestionIndex;
    uint m_maxLength;
    uint16 m_pendingHighSurrogate;
    bool m_clearEnabled;
    bool m_suggestionsVisible;

    static bool pair(const cString& value, uint cut);
    static uint previous(const cString& value, uint position);
    static uint next(const cString& value, uint position);
    void clampState();
    void range(cDC& dc, const cFont& font, uint limit, bool useCaret,
               uint& start, uint& finish) const;
    gint textLeft(const cRect& bounds, const cModernStyle& style) const;
    gint textRight(const cRect& bounds, const cModernStyle& style) const;
    bool suggestionRow(const cRect& bounds, gint y, uint& row) const;
    void acceptSuggestion();
};

#endif // GWS_SEARCH_BOX_H
