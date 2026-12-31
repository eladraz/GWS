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
 * @file popupMenu.cpp
 * @brief ModernStyle rendering and input helpers for popup menus and dialogs.
 * @author Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "GWS/popupMenu.h"
#include "GWS/ModernStyle/style.h"
#include "GWS/keycode.h"

gint cPopupMenu::rowHeight()
{
    return cModernStyle::current().px(32);
}

void cPopupMenu::paint(cDC& dc, const cArray<cItem>& items, uint first, uint selected,
                       uint visible, gint left, gint top, gint width)
{
    if (first >= items.getSize() || !visible || width < 50) return;
    const cModernStyle& style = cModernStyle::current();
    const gint row = rowHeight();
    const gint pad = style.px(16);
    const gint right = left + width;
    const gint bottom = top + visible * row;
    style.framed(dc, cRect(left, top-style.px(5), right, bottom+style.px(5)),
                 style.px(13), style.surface, style.border, style.px(1));
    const cFont labelFont = style.font(15);
    const cFont detailFont = style.font(13);
    uint count = items.getSize() - first;
    if (count > visible) count = visible;
    for (uint n = 0; n < count; ++n)
    {
        const uint index = first+n;
        const cItem& item = items[index];
        const gint y = top+n*row;
        if (item.separatorBefore && n)
        {
            dc.setForegroundColor(style.border);
            dc.fillRect(left+style.px(9),y,right-style.px(9),y+style.px(1));
        }
        if (index == selected && item.enabled)
            style.rounded(dc,left+style.px(6),y+style.px(1),right-style.px(6),
                          y+row-style.px(1),style.px(8),style.selection);
        const gint arrow = item.submenu ? style.px(16) : 0;
        const gint space = dc.getTextWidth(item.detail,detailFont);
        const bool showDetail = space && space <= (width-arrow-style.px(40))/2;
        const gint room = width - 2*pad - arrow - (showDetail ? style.px(12)+space : 0);
        const cString text = style.fitLabel(dc, item.label, labelFont, room);
        dc.setForegroundColor(item.enabled ? style.text : style.disabled);
        dc.setFont(labelFont);
        const gint textHeight = dc.getTextHeight(text,labelFont);
        dc.transparentTextout(left+pad,y+(row-textHeight)/2,text);
        if (showDetail)
        {
            dc.setForegroundColor(item.enabled ? style.muted : style.disabled);
            dc.setFont(detailFont);
            const gint detailHeight = dc.getTextHeight(item.detail,detailFont);
            dc.transparentTextout(right-arrow-space-pad,y+(row-detailHeight)/2,item.detail);
        }
        if (item.submenu)
        {
            const gint x = right-pad, middle = y+row/2, d = style.px(4);
            dc.setForegroundColor(item.enabled ? style.muted : style.disabled);
            dc.line(x-d,middle-d,x,middle);
            dc.line(x,middle,x-d,middle+d);
        }
    }
    if (items.getSize() > visible)
    {
        const uint height = visible * row;
        const gint trackTop = top + height * first / items.getSize();
        const gint trackBottom = top + height * (first+count) / items.getSize();
        style.rounded(dc,right-style.px(6),trackTop,right-style.px(2),trackBottom,
                      style.px(2),style.muted);
    }
}

bool cPopupMenu::hitTest(const cArray<cItem>& items, uint first, uint visible,
                         gint left, gint top, gint width, gint pointX, gint pointY,
                         uint& index)
{
    if (pointX < left || pointX >= left+width || pointY < top || !visible) return false;
    const gint offset = pointY-top;
    if (offset >= (gint)visible*rowHeight()) return false;
    const uint row = first + offset/rowHeight();
    if (row >= items.getSize()) return false;
    index = row;
    return true;
}

void cPopupMenu::move(const cArray<cItem>& items, int delta, uint& selected,
                      uint& first, uint visible)
{
    const uint count = items.getSize();
    if (!count || !visible || !delta) return;
    int index;
    if (selected == (uint)-1) index = delta < 0 ? 0 : (int)count-1;
    else index = (int)selected;
    for (uint tried = 0; tried < count; ++tried)
    {
        index += delta < 0 ? -1 : 1;
        if (index < 0) index = (int)count-1;
        if ((uint)index >= count) index = 0;
        if (items[(uint)index].enabled)
        {
            if ((uint)index == selected) return;
            selected = (uint)index;
            if (selected < first) first = selected;
            else if (selected >= first+visible) first = selected-visible+1;
            return;
        }
    }
}

void cPopupMenu::scroll(const cArray<cItem>& items, int delta, uint& first, uint visible)
{
    if (!items.getSize() || !visible || !delta) return;
    const uint last = items.getSize() > visible ? items.getSize()-visible : 0;
    if (first > last) first = last;
    if (delta < 0)
    {
        if (first) --first;
    }
    else if (first < last) ++first;
}

static bool isHighSurrogate(character value)
{
    return value >= 0xd800 && value <= 0xdbff;
}

static bool isLowSurrogate(character value)
{
    return value >= 0xdc00 && value <= 0xdfff;
}

void cDialog::paint(cDC& dc, gint clientWidth, const cString& origin,
                    const cString& message, bool prompt, const cString& answer,
                    bool hasCancel, bool replaceAnswer,
                    uint& lineIndex, uint& lineCount)
{
    const cModernStyle& style = cModernStyle::current();
    const gint mid = clientWidth/2;
    const gint half = mid > style.px(255) ? style.px(245) : mid-style.px(8);
    if (half < style.px(24)) return;
    style.framed(dc, cRect(mid-half, style.px(9), mid+half, style.px(154)),
                 style.px(13), style.surface, style.border, style.px(1));
    const cFont labelFont = style.font(16);
    const cFont hintFont = style.font(14);
    const cString hint(XSTL_STRING("Up/Down"));
    const gint hintWidth = dc.getTextWidth(hint,hintFont);
    const gint width = half*2-style.px(28);
    const bool showHint = width > hintWidth+style.px(32);
    for (uint i = 0; i < 3; ++i)
    {
        if (i == 2 && !prompt) break;
        cString text = i == 0 ? origin : i == 1 ? message : answer + "|";
        if (i == 2)
            style.rounded(dc,mid-half+style.px(8),style.px(73),
                          mid+half-style.px(8),style.px(101),style.px(4),
                          replaceAnswer ? style.selection : style.hover);
        if (i == 1)
        {
            cArray<cString> lines;
            const bool multiline = text.find("\n") < text.length() ||
                                   (gint)dc.getTextWidth(text,labelFont) > width;
            const gint lineWidth = showHint && multiline ? width-hintWidth-style.px(6) : width;
            for (uint start = 0; start < text.length(); )
            {
                uint end = start;
                while (end < text.length() && text[end] != '\n')
                {
                    uint next = end+1;
                    if (next < text.length() && isHighSurrogate(text[end]) &&
                        isLowSurrogate(text[next])) ++next;
                    if (end > start && (gint)dc.getTextWidth(text.part(start,next),labelFont) > lineWidth)
                        break;
                    end = next;
                }
                lines.append(text.part(start,end));
                start = end + (end < text.length() && text[end] == '\n' ? 1 : 0);
            }
            lineCount = lines.getSize();
            if (lineIndex >= lineCount) lineIndex = 0;
            if (lineCount) text = lines[lineIndex];
        }
        const cFont& font = i == 0 ? hintFont : labelFont;
        if (i != 1 && (gint)dc.getTextWidth(text,font) > width)
        {
            uint start = 0;
            const cString ellipsis(XSTL_STRING("..."));
            while (start < text.length() &&
                   (gint)dc.getTextWidth(ellipsis+text.part(start,text.length()),font) > width)
            {
                if (isHighSurrogate(text[start]) && start+1 < text.length() &&
                    isLowSurrogate(text[start+1])) start += 2;
                else ++start;
            }
            text = ellipsis + text.part(start,text.length());
        }
        dc.setForegroundColor(i == 0 ? style.accent : style.text);
        dc.setFont(font);
        const gint textY = i == 0 ? style.px(21) : i == 1 ? style.px(49) : style.px(79);
        dc.transparentTextout(mid-half+style.px(14),textY,text);
        if (i == 1 && lineCount > 1 && showHint)
        {
            dc.setForegroundColor(style.muted);
            dc.setFont(hintFont);
            dc.transparentTextout(mid+half-style.px(14)-hintWidth,textY+style.px(1),hint);
        }
    }
    dc.setFont(labelFont);
    if (hasCancel)
    {
        // Confirm and prompt dialogs expose Cancel; alerts intentionally do not.
        dc.setForegroundColor(style.hover);
        style.rounded(dc,mid-style.px(92),style.px(110),mid-style.px(4),
                      style.px(142),style.px(4),style.hover);
        dc.setForegroundColor(style.text);
        const cString cancel(XSTL_STRING("Cancel"));
        dc.transparentTextout(mid-style.px(92)+(style.px(88)-
            (gint)dc.getTextWidth(cancel,labelFont))/2,style.px(118),cancel);
    }
    style.rounded(dc,mid+style.px(4),style.px(110),mid+style.px(92),
                  style.px(142),style.px(4),style.accent);
    dc.setForegroundColor(style.onAccent);
    const cString ok(XSTL_STRING("OK"));
    dc.transparentTextout(mid+style.px(4)+(style.px(88)-
        (gint)dc.getTextWidth(ok,labelFont))/2,style.px(118),ok);
}

cDialog::Button cDialog::hitButton(gint pointX, gint pointY, gint clientWidth, bool hasCancel)
{
    const cModernStyle& style = cModernStyle::current();
    const gint mid = clientWidth/2;
    const gint x = pointX-mid;
    if (pointY < style.px(110) || pointY >= style.px(142)) return NO_BUTTON;
    if (x >= style.px(4) && x < style.px(92)) return ACCEPT_BUTTON;
    if (hasCancel && x >= -style.px(92) && x < -style.px(4)) return CANCEL_BUTTON;
    return NO_BUTTON;
}

bool cDialog::editPrompt(gchar key, cString& answer, bool& replaceAnswer, uint maximum)
{
    if (key != GWS_VK_BACK && (key < 32 || key >= 0xff00)) return false;
    if (key == GWS_VK_BACK && !answer.length()) return false;
    if (key != GWS_VK_BACK && (!maximum || (!replaceAnswer && answer.length() >= maximum)))
        return false;
    if (replaceAnswer) answer = cString();
    replaceAnswer = false;
    if (key == GWS_VK_BACK)
    {
        uint length = answer.length();
        if (length && isLowSurrogate(answer[length-1]) && length > 1 &&
            isHighSurrogate(answer[length-2])) --length;
        if (length) answer = answer.left(length-1);
    }
    else answer += (character)key;
    return true;
}
