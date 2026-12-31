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
 * @file searchBox.cpp
 * @brief Implement generic search-field editing, painting and hit testing.
 * @author Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "GWS/searchBox.h"
#include "GWS/dc.h"
#include "GWS/font.h"
#include "GWS/keycode.h"
#include "GWS/pixmap.h"
#include "GWS/rect.h"
#include "GWS/ModernStyle/style.h"

cSearchBox::cSearchBox() : cursor(0), selected(false), anchor(0), editing(false),
    m_leadingIcon(NULL), m_trailingIcon(NULL), m_suggestionIndex(0), m_maxLength(16384),
    m_pendingHighSurrogate(0), m_clearEnabled(true), m_suggestionsVisible(false)
{
}

uint cSearchBox::begin() const
{
    const uint length = text.length();
    uint caret = cursor > length ? length : cursor;
    uint fixedAnchor = anchor > length ? length : anchor;
    if (pair(text, caret)) --caret;
    if (pair(text, fixedAnchor)) --fixedAnchor;
    return selected && fixedAnchor < caret ? fixedAnchor : caret;
}

uint cSearchBox::end() const
{
    const uint length = text.length();
    uint caret = cursor > length ? length : cursor;
    uint fixedAnchor = anchor > length ? length : anchor;
    if (pair(text, caret)) --caret;
    if (pair(text, fixedAnchor)) --fixedAnchor;
    return selected && fixedAnchor > caret ? fixedAnchor : caret;
}

void cSearchBox::selectAll()
{
    anchor = 0;
    cursor = text.length();
    selected = cursor != 0;
}

bool cSearchBox::replace(const cString& value)
{
    clampState();
    const uint selectionStart = begin();
    const uint selectionEnd = end();
    const uint retained = text.length() - (selectionEnd - selectionStart);
    if (retained > m_maxLength || value.length() > m_maxLength - retained) return false;
    text = text.left(selectionStart) + value + text.part(selectionEnd, text.length());
    cursor = anchor = selectionStart + value.length();
    selected = false;
    m_pendingHighSurrogate = 0;
    return true;
}

void cSearchBox::setPlaceholder(const cString& placeholder)
{
    m_placeholder = placeholder;
}

void cSearchBox::setLeadingIcon(cPixmap* icon)
{
    m_leadingIcon = icon;
}

void cSearchBox::setTrailingIcon(cPixmap* icon)
{
    m_trailingIcon = icon;
}

void cSearchBox::setClearEnabled(bool enabled)
{
    m_clearEnabled = enabled;
}

void cSearchBox::clearSuggestions()
{
    m_suggestions.changeSize(0);
    m_suggestionIndex = 0;
    m_suggestionsVisible = false;
}

void cSearchBox::addSuggestion(const cString& suggestionText)
{
    m_suggestions.insert(m_suggestions.getSize(), suggestionText);
    m_suggestionsVisible = m_suggestions.getSize() != 0;
    if (m_suggestionIndex >= m_suggestions.getSize()) m_suggestionIndex = 0;
}

void cSearchBox::setSuggestionSelection(uint index)
{
    if (index < m_suggestions.getSize())
    {
        m_suggestionIndex = index;
        m_suggestionsVisible = true;
    }
}

const cString& cSearchBox::suggestion(uint index) const
{
    return m_suggestions[index];
}

uint cSearchBox::suggestionCount() const
{
    return m_suggestions.getSize();
}

bool cSearchBox::suggestionsVisible() const
{
    return m_suggestionsVisible && !m_suggestions.isEmpty();
}

bool cSearchBox::pair(const cString& value, uint cut)
{
    return cut && cut < value.length() && value[cut - 1] >= 0xd800 && value[cut - 1] <= 0xdbff &&
           value[cut] >= 0xdc00 && value[cut] <= 0xdfff;
}

uint cSearchBox::previous(const cString& value, uint position)
{
    if (!position) return 0;
    --position;
    if (pair(value, position)) --position;
    return position;
}

uint cSearchBox::next(const cString& value, uint position)
{
    if (position < value.length()) ++position;
    if (pair(value, position)) ++position;
    return position;
}

void cSearchBox::clampState()
{
    const uint length = text.length();
    if (cursor > length) cursor = length;
    if (anchor > length) anchor = length;
    if (pair(text, cursor)) --cursor;
    if (pair(text, anchor)) --anchor;
    if (anchor == cursor) selected = false;
}

gint cSearchBox::textLeft(const cRect& bounds, const cModernStyle& style) const
{
    const gint left = bounds.getUpperLeftX();
    const gint padding = style.px(12);
    return left + padding + (m_leadingIcon ? style.px(28) : 0);
}

gint cSearchBox::textRight(const cRect& bounds, const cModernStyle& style) const
{
    const gint right = bounds.getBottomRightX();
    const bool clear = m_clearEnabled && text.length() != 0;
    return right - style.px(12) - ((clear || m_trailingIcon) ? style.px(28) : 0);
}

void cSearchBox::range(cDC& dc, const cFont& font, uint limit, bool useCaret,
                       uint& start, uint& finish) const
{
    const uint length = text.length();
    uint caret = useCaret ? cursor : 0;
    if (caret > length) caret = length;
    if (pair(text, caret)) --caret;

    start = 0;
    if (dc.getTextWidth(text.part(start, caret), font) > limit)
    {
        uint tooWide = 0;
        uint fits = caret;
        while (next(text, tooWide) < fits)
        {
            uint mid = tooWide + (fits - tooWide) / 2;
            if (pair(text, mid)) ++mid;
            if (mid <= tooWide) mid = next(text, tooWide);
            if (mid >= fits) break;
            if (dc.getTextWidth(text.part(mid, caret), font) <= limit)
                fits = mid;
            else
                tooWide = mid;
        }
        start = fits;
    }

    finish = caret;
    if (finish < length)
    {
        // Text which fits is shown whole, wherever the caret is.
        if (dc.getTextWidth(text.part(start, length), font) <= limit)
        {
            finish = length;
            return;
        }
        uint fits = finish;
        uint tooWide = length;
        while (next(text, fits) < tooWide)
        {
            uint mid = fits + (tooWide - fits) / 2;
            if (pair(text, mid)) ++mid;
            if (mid <= fits) mid = next(text, fits);
            if (mid >= tooWide) break;
            if (dc.getTextWidth(text.part(start, mid), font) <= limit)
                fits = mid;
            else
                tooWide = mid;
        }
        finish = fits;
    }
}

uint cSearchBox::position(cDC& dc, const cFont& font, gint x, uint limit) const
{
    uint start, finish;
    range(dc, font, limit, !selected || begin() != 0, start, finish);
    gint left = 0;
    for (uint i = start; i < finish; ++i)
    {
        if (pair(text, i + 1)) continue;
        const gint right = dc.getTextWidth(text.part(start, i + 1), font);
        if (x < (left + right) / 2) return pair(text, i) ? i - 1 : i;
        left = right;
    }
    return finish;
}

void cSearchBox::paintText(cDC& dc, const cFont& font, gint x, gint centerY, uint limit,
                           bool focus, const cString& placeholder) const
{
    if (!limit) return;
    dc.setFont(font);
    const gint cellHeight = dc.getTextHeight("Ag", font);
    const gint cellTop = centerY - cellHeight / 2;
    const cModernStyle& style = cModernStyle::current();
    const bool hasSelection = focus && selected && begin() != end();
    const bool caret = focus && !hasSelection;
    if (!text.length())
    {
        if (placeholder.length() && dc.getTextWidth(placeholder, font) <= limit)
        {
            dc.setForegroundColor(style.muted);
            dc.transparentTextout(x, cellTop, placeholder);
        }
        if (caret)
        {
            dc.setForegroundColor(style.text);
            dc.line(x, cellTop, x, cellTop + cellHeight);
        }
        return;
    }

    uint start, finish;
    range(dc, font, limit, focus && (!hasSelection || begin() != 0), start, finish);
    const cString shown = text.part(start, finish);
    if (hasSelection)
    {
        const uint low = begin() > start ? begin() : start;
        const uint high = end() < finish ? end() : finish;
        if (low < high)
        {
            const gint selectionLeft = x + dc.getTextWidth(text.part(start, low), font);
            const gint selectionRight = x + dc.getTextWidth(text.part(start, high), font);
            dc.setForegroundColor(style.selection);
            dc.fillRect(selectionLeft, cellTop - style.px(2), selectionRight,
                        cellTop + cellHeight + style.px(2));
        }
    }
    dc.setForegroundColor(style.text);
    dc.transparentTextout(x, cellTop, shown);
    if (caret)
    {
        uint caretAt = cursor < start ? start : cursor;
        if (caretAt > text.length()) caretAt = text.length();
        if (pair(text, caretAt)) --caretAt;
        if (caretAt > finish) caretAt = finish;
        const gint caretX = x + dc.getTextWidth(text.part(start, caretAt), font);
        dc.line(caretX, cellTop, caretX, cellTop + cellHeight);
    }
}

bool cSearchBox::suggestionRow(const cRect& bounds, gint y, uint& row) const
{
    if (!suggestionsVisible()) return false;
    const cModernStyle& style = cModernStyle::current();
    const gint top = bounds.getBottomRightY() + style.px(4);
    const gint rowHeight = style.px(30);
    if (y < top || rowHeight <= 0) return false;
    const uint index = (uint)((y - top) / rowHeight);
    if (index >= m_suggestions.getSize()) return false;
    row = index;
    return true;
}

void cSearchBox::paint(cDC& dc, const cRect& bounds) const
{
    const cModernStyle& style = cModernStyle::current();
    const gint left = bounds.getUpperLeftX(), top = bounds.getUpperLeftY();
    const gint right = bounds.getBottomRightX(), bottom = bounds.getBottomRightY();
    const gint radius = style.px(10);
    const cFont font = style.font(14, false);
    const gint fieldWidth = right - left;
    const gint fieldHeight = bottom - top;
    if (fieldWidth <= 0 || fieldHeight <= 0) return;

    style.framed(dc, bounds, radius, style.surface, editing ? style.accent : style.border,
                 style.px(editing ? 2 : 1));

    if (m_leadingIcon)
    {
        const gint iconWidth = (gint)m_leadingIcon->getWidth();
        const gint iconHeight = (gint)m_leadingIcon->getHeight();
        const gint iconX = left + style.px(10);
        const gint iconY = top + (fieldHeight - iconHeight) / 2;
        dc.draw(cRect(iconX, iconY, iconX + iconWidth, iconY + iconHeight), *m_leadingIcon);
    }

    const bool showClear = m_clearEnabled && text.length() != 0;
    const gint contentLeft = textLeft(bounds, style);
    const gint contentRight = textRight(bounds, style);
    const gint contentWidth = contentRight - contentLeft;
    if (contentWidth > 0)
        paintText(dc, font, contentLeft, top + fieldHeight / 2, (uint)contentWidth,
                  editing, m_placeholder);

    if (m_trailingIcon && !showClear)
    {
        const gint iconWidth = (gint)m_trailingIcon->getWidth();
        const gint iconHeight = (gint)m_trailingIcon->getHeight();
        const gint iconX = right - style.px(10) - iconWidth;
        const gint iconY = top + (fieldHeight - iconHeight) / 2;
        dc.draw(cRect(iconX, iconY, iconX + iconWidth, iconY + iconHeight), *m_trailingIcon);
    }
    else if (showClear)
    {
        const gint centerX = right - style.px(20);
        const gint centerY = top + fieldHeight / 2;
        const gint half = style.px(4);
        dc.setForegroundColor(style.muted);
        dc.line(centerX - half, centerY - half, centerX + half, centerY + half);
        dc.line(centerX - half, centerY + half, centerX + half, centerY - half);
    }

    if (suggestionsVisible())
    {
        const gint popupTop = bottom + style.px(4);
        const gint rowHeight = style.px(30);
        const gint popupBottom = popupTop + rowHeight * (gint)m_suggestions.getSize();
        style.framed(dc, cRect(left, popupTop, right, popupBottom), style.px(10),
                     style.surface, style.border, style.px(1));
        dc.setFont(font);
        for (uint i = 0; i < m_suggestions.getSize(); ++i)
        {
            const gint rowTop = popupTop + rowHeight * (gint)i;
            if (i == m_suggestionIndex)
            {
                style.rounded(dc, left + style.px(4), rowTop + style.px(2),
                              right - style.px(4), rowTop + rowHeight - style.px(2),
                              style.px(7), style.selection);
            }
            const cString label = style.fitLabel(dc, m_suggestions[i], font,
                                                 fieldWidth - style.px(24));
            dc.setForegroundColor(style.text);
            const gint textY = rowTop + (rowHeight - (gint)dc.getTextHeight("Ag", font)) / 2;
            dc.transparentTextout(left + style.px(12), textY, label);
        }
    }
}

cSearchBox::MouseResult cSearchBox::mouseDown(cDC& dc, const cRect& bounds, gint x, gint y)
{
    const cModernStyle& style = cModernStyle::current();
    uint row;
    if (suggestionRow(bounds, y, row) && x >= bounds.getUpperLeftX() &&
        x < bounds.getBottomRightX())
    {
        m_suggestionIndex = row;
        acceptSuggestion();
        editing = true;
        return MouseSuggestion;
    }

    const gint left = bounds.getUpperLeftX(), top = bounds.getUpperLeftY();
    const gint right = bounds.getBottomRightX(), bottom = bounds.getBottomRightY();
    if (x < left || x >= right || y < top || y >= bottom) return MouseIgnored;
    editing = true;
    if (m_leadingIcon && x < textLeft(bounds, style)) return MouseLeadingIcon;
    if (m_clearEnabled && text.length() && x >= textRight(bounds, style))
    {
        text = cString();
        cursor = anchor = 0;
        selected = false;
        m_pendingHighSurrogate = 0;
        m_suggestionsVisible = false;
        return MouseCleared;
    }
    if (m_trailingIcon && !(m_clearEnabled && text.length()) &&
        x >= right - style.px(10) - (gint)m_trailingIcon->getWidth())
        return MouseTrailingIcon;

    const cFont font = style.font(14, false);
    const gint contentLeft = textLeft(bounds, style);
    const gint available = textRight(bounds, style) - contentLeft;
    if (available > 0)
        cursor = position(dc, font, x - contentLeft, (uint)available);
    else
        cursor = 0;
    anchor = cursor;
    selected = false;
    return MouseText;
}

bool cSearchBox::mouseMove(const cRect& bounds, gint x, gint y)
{
    uint row;
    if (!suggestionRow(bounds, y, row) || x < bounds.getUpperLeftX() ||
        x >= bounds.getBottomRightX()) return false;
    if (row == m_suggestionIndex) return false;
    m_suggestionIndex = row;
    return true;
}

void cSearchBox::acceptSuggestion()
{
    if (m_suggestionIndex >= m_suggestions.getSize()) return;
    text = m_suggestions[m_suggestionIndex];
    cursor = anchor = text.length();
    selected = false;
    m_pendingHighSurrogate = 0;
    m_suggestionsVisible = false;
}

cSearchBox::KeyResult cSearchBox::handleKey(uint16 key, bool shift, bool control)
{
    clampState();
    if (suggestionsVisible())
    {
        if (key == GWS_VK_UP || key == GWS_VK_DOWN)
        {
            if (key == GWS_VK_UP && m_suggestionIndex) --m_suggestionIndex;
            else if (key == GWS_VK_DOWN && m_suggestionIndex + 1 < m_suggestions.getSize())
                ++m_suggestionIndex;
            return KeyChanged;
        }
        if (key == GWS_VK_RETURN)
        {
            acceptSuggestion();
            return KeySuggestionAccepted;
        }
        if (key == GWS_VK_ESCAPE)
        {
            m_suggestionsVisible = false;
            return KeyChanged;
        }
    }

    if (key == 1 || (control && (key == 'a' || key == 'A')))
    {
        selectAll();
        return KeyChanged;
    }
    if (key == GWS_VK_RETURN) return KeySubmit;
    if (key == GWS_VK_ESCAPE) return KeyCanceled;

    const uint length = text.length();
    if (key == GWS_VK_HOME || key == GWS_VK_END || key == GWS_VK_LEFT || key == GWS_VK_RIGHT)
    {
        if (!selected) anchor = cursor;
        if (key == GWS_VK_HOME) cursor = 0;
        else if (key == GWS_VK_END) cursor = length;
        else if (!shift && selected) cursor = key == GWS_VK_LEFT ? begin() : end();
        else if (key == GWS_VK_LEFT) cursor = previous(text, cursor);
        else if (cursor < length) cursor = next(text, cursor);
        selected = shift && anchor != cursor;
        m_pendingHighSurrogate = 0;
        return KeyChanged;
    }

    if (key == GWS_VK_BACK || key == GWS_VK_DELETE)
    {
        if (!selected)
        {
            anchor = cursor;
            if (key == GWS_VK_BACK && anchor) anchor = previous(text, anchor);
            if (key == GWS_VK_DELETE && anchor < length) anchor = next(text, anchor);
            selected = anchor != cursor;
        }
        replace(cString());
        m_suggestionsVisible = false;
        return KeyChanged;
    }

    if (key >= 0xd800 && key <= 0xdbff)
    {
        m_pendingHighSurrogate = key;
        return KeyChanged;
    }

    if (key >= 0xdc00 && key <= 0xdfff)
    {
        if (!m_pendingHighSurrogate) return KeyIgnored;
        cString pairText;
        pairText += (character)m_pendingHighSurrogate;
        pairText += (character)key;
        m_pendingHighSurrogate = 0;
        return replace(pairText) ? KeyChanged : KeyIgnored;
    }

    m_pendingHighSurrogate = 0;
    if (key >= 32 && key < 0xff00)
    {
        cString unit;
        unit += (character)key;
        return replace(unit) ? KeyChanged : KeyIgnored;
    }
    return KeyIgnored;
}
