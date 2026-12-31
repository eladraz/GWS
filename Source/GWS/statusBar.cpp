/*
 * Copyright (c) 2000-2026, Elad Raz. All rights reserved.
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

#include "GWS/gwsPrecompiled.h"
/*
 * statusBar.cpp
 *
 * Owner-drawn status bar, progress meter and toast implementations.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/data/array.h"
#include "xStl/except/trace.h"
#include "GWS/ModernStyle/style.h"
#include "GWS/statusBar.h"

static const guint GWS_STATUSBAR_MESSAGE_TIMER = 0x53544154;
static const guint GWS_PROGRESSBAR_TIMER = 0x50524752;
static const guint GWS_TOAST_TIMER = 0x544F4153;

static cString gwsFitText(cDC& dc, const cString& text, const cFont& font, gint width)
{
    cString result(text);
    while (result.length() && dc.getTextWidth(result, font) > (guint)(width > 0 ? width : 0))
        result = result.mid(0, (int)result.length() - 1);
    return result;
}

static void gwsPaintToastMessage(cDC& dc, const cRect& rect, const cString& message,
                                gint maximumTextWidth)
{
    const cModernStyle& style = cModernStyle::current();
    const gint left = rect.getUpperLeftX();
    const gint top = rect.getUpperLeftY();
    const gint right = rect.getBottomRightX();
    const gint bottom = rect.getBottomRightY();
    if (right <= left || bottom <= top) return;
    style.rounded(dc, left, top, right, bottom, style.px(8), style.surface);
    dc.setForegroundColor(style.border);
    dc.drawRect(left, top, right - 1, bottom - 1);
    const cFont font = style.font(13);
    const gint padding = style.px(14);
    gint textWidth = right - left - padding * 2;
    if (maximumTextWidth < textWidth) textWidth = maximumTextWidth;
    const cString fitted = gwsFitText(dc, message, font, textWidth);
    dc.setFont(font);
    dc.setForegroundColor(style.text);
    dc.transparentTextout(left + padding,
                          top + ((bottom - top) - (gint)dc.getTextHeight(fitted, font)) / 2,
                          fitted);
}

cStatusBar::cStatusBar() :
    m_temporaryDuration(0),
    m_progress(0),
    m_hasTemporaryMessage(false),
    m_progressVisible(false)
{
}

void cStatusBar::create(const cDisplay& display, const cWnd* parent,
                        const cRect& region, cWnd::WindowFlags flags)
{
    const cModernStyle& style = cModernStyle::current();
    cWnd::create(display, parent, XSTL_STRING("Status Bar"), region,
                 style.background, flags);
    if (m_hasTemporaryMessage && m_temporaryDuration)
        setTimer(GWS_STATUSBAR_MESSAGE_TIMER, m_temporaryDuration);
}

uint cStatusBar::addSection(const cString& text, gint width, bool rightAligned)
{
    m_sections.append(Section(text, width, rightAligned));
    invalidateStatus();
    return m_sections.getSize() - 1;
}

void cStatusBar::setSection(uint index, const cString& text)
{
    CHECK(index < m_sections.getSize());
    m_sections[index].text = text;
    invalidateStatus();
}

void cStatusBar::setSectionWidth(uint index, gint width)
{
    CHECK(index < m_sections.getSize());
    m_sections[index].width = width;
    invalidateStatus();
}

void cStatusBar::setSectionRightAligned(uint index, bool rightAligned)
{
    CHECK(index < m_sections.getSize());
    m_sections[index].rightAligned = rightAligned;
    invalidateStatus();
}

uint cStatusBar::getSectionCount() const
{
    return m_sections.getSize();
}

void cStatusBar::showTemporaryMessage(const cString& text, guint durationMs)
{
    m_temporaryMessage = text;
    m_temporaryDuration = durationMs;
    m_hasTemporaryMessage = true;
    if (durationMs && hHandle != H_WND_NULL)
        setTimer(GWS_STATUSBAR_MESSAGE_TIMER, durationMs);
    else
        killTimer(GWS_STATUSBAR_MESSAGE_TIMER);
    invalidateStatus();
}

void cStatusBar::clearTemporaryMessage()
{
    killTimer(GWS_STATUSBAR_MESSAGE_TIMER);
    m_hasTemporaryMessage = false;
    m_temporaryDuration = 0;
    m_temporaryMessage = cString();
    invalidateStatus();
}

void cStatusBar::setProgressVisible(bool visible)
{
    m_progressVisible = visible;
    invalidateStatus();
}

void cStatusBar::setProgress(guint percent)
{
    m_progress = percent > 100 ? 100 : percent;
    invalidateStatus();
}

guint cStatusBar::getProgress() const
{
    return m_progress;
}

void cStatusBar::invalidateStatus()
{
    if (hHandle != H_WND_NULL)
        invalidate(false);
}

void cStatusBar::onPaint(cDC& dc)
{
    cWnd::onPaint(dc);
    const cModernStyle& style = cModernStyle::current();
    const cFont font = style.font(12);
    const gint width = (gint)getClientRect().getWidth();
    const gint height = (gint)getClientRect().getHeight();
    const gint pad = style.px(8);
    const gint meterWidth = m_progressVisible ? style.px(104) : 0;
    gint available = width - pad * 2 - meterWidth;
    if (available < 0) available = 0;

    dc.setForegroundColor(style.background);
    dc.fillRect(0, 0, width, height);
    dc.setForegroundColor(style.border);
    dc.fillRect(0, 0, width, style.px(1));

    if (m_sections.getSize() == 0)
    {
        const cString text = m_hasTemporaryMessage ? m_temporaryMessage : cString();
        const cString fitted = gwsFitText(dc, text, font, available);
        dc.setFont(font);
        dc.setForegroundColor(style.text);
        dc.transparentTextout(pad, (height - (gint)dc.getTextHeight(fitted, font)) / 2, fitted);
    }
    else if (m_hasTemporaryMessage)
    {
        paintHint(dc, cRect(pad, style.px(2), pad + available, height - style.px(2)),
                  m_temporaryMessage);
    }
    else
    {
        guint flexibleCount = 0;
        gint fixedTotal = 0;
        for (uint i = 0; i < m_sections.getSize(); ++i)
        {
            if (m_sections[i].width <= 0)
                ++flexibleCount;
            else
                fixedTotal += m_sections[i].width;
        }
        gint flexibleWidth = flexibleCount ? (available - fixedTotal) / (gint)flexibleCount : 0;
        if (flexibleWidth < 0) flexibleWidth = 0;
        gint x = pad;
        dc.setFont(font);
        for (uint i = 0; i < m_sections.getSize(); ++i)
        {
            const Section& section = m_sections[i];
            gint sectionWidth = section.width > 0 ? section.width : flexibleWidth;
            gint remaining = pad + available - x;
            if (remaining < 0) remaining = 0;
            if (sectionWidth > remaining)
                sectionWidth = remaining;
            if (sectionWidth < 0) sectionWidth = 0;
            cString text = section.text;
            if (m_hasTemporaryMessage && i == 0)
                text = m_temporaryMessage;
            const gint innerWidth = sectionWidth - pad;
            const cString fitted = gwsFitText(dc, text, font, innerWidth);
            const gint textWidth = (gint)dc.getTextWidth(fitted, font);
            const gint textX = x + (section.rightAligned ? sectionWidth - pad - textWidth : pad / 2);
            dc.setForegroundColor(style.text);
            dc.transparentTextout(textX, (height - (gint)dc.getTextHeight(fitted, font)) / 2, fitted);
            x += sectionWidth;
            if (i + 1 < m_sections.getSize() && x < width - pad)
            {
                dc.setForegroundColor(style.border);
                dc.fillRect(x, style.px(4), x + style.px(1), height - style.px(4));
            }
        }
    }

    if (m_progressVisible)
    {
        const gint left = width - pad - meterWidth;
        cProgressBar::paint(dc, cRect(left, style.px(6), width - pad, height - style.px(6)),
                            m_progress, false, 0);
    }
}

void cStatusBar::paintHint(cDC& dc, const cRect& rect, const cString& text)
{
    const cModernStyle& style = cModernStyle::current();
    const gint left = rect.getUpperLeftX();
    const gint top = rect.getUpperLeftY();
    const gint right = rect.getBottomRightX();
    const gint bottom = rect.getBottomRightY();
    if (right <= left || bottom <= top) return;
    style.rounded(dc, left, top, right, bottom, style.px(3), style.surface);
    const cFont font = style.font(12);
    const gint padding = style.px(6);
    const cString fitted = gwsFitText(dc, text, font, right - left - padding * 2);
    dc.setFont(font);
    dc.setForegroundColor(style.muted);
    dc.transparentTextout(left + padding,
                          top + ((bottom - top) - (gint)dc.getTextHeight(fitted, font)) / 2,
                          fitted);
}

void cProgressBar::paint(cDC& dc, const cRect& rect, guint percent,
                         bool indeterminate, guint phase)
{
    const cModernStyle& style = cModernStyle::current();
    const gint left = rect.getUpperLeftX();
    const gint top = rect.getUpperLeftY();
    const gint right = rect.getBottomRightX();
    const gint bottom = rect.getBottomRightY();
    const gint width = right - left;
    const gint height = bottom - top;
    if (width <= 0 || height <= 0) return;
    style.rounded(dc, left, top, right, bottom, style.px(4), style.border);
    const gint inset = style.px(2);
    if (width <= inset * 2 || height <= inset * 2) return;
    style.rounded(dc, left + inset, top + inset, right - inset, bottom - inset,
                  style.px(3), style.surface);
    const gint innerWidth = width - inset * 2;
    if (indeterminate)
    {
        if (phase > 99) phase = 99;
        gint chunk = innerWidth / 3;
        if (chunk < style.px(12)) chunk = innerWidth < style.px(12) ? innerWidth : style.px(12);
        const gint range = innerWidth + chunk;
        gint start = (gint)((range * (gint)phase) / 100) - chunk;
        gint end = start + chunk;
        if (start < 0) start = 0;
        if (end > innerWidth) end = innerWidth;
        if (end > start)
            style.rounded(dc, left + inset + start, top + inset,
                          left + inset + end, bottom - inset,
                          style.px(3), style.accent);
    }
    else
    {
        if (percent > 100) percent = 100;
        const gint fill = innerWidth * (gint)percent / 100;
        if (fill > 0)
            style.rounded(dc, left + inset, top + inset, left + inset + fill,
                          bottom - inset, style.px(3), style.accent);
    }
}

void cStatusBar::onTimer(guint id)
{
    if (id == GWS_STATUSBAR_MESSAGE_TIMER)
        clearTemporaryMessage();
    else
        cWnd::onTimer(id);
}

void cStatusBar::onSize(guint width, guint height)
{
    cWnd::onSize(width, height);
    invalidate(false);
}

cProgressBar::cProgressBar() :
    m_progress(0),
    m_animationOffset(0),
    m_indeterminate(false),
    m_created(false)
{
}

void cProgressBar::create(const cDisplay& display, const cWnd* parent,
                          const cRect& region, cWnd::WindowFlags flags)
{
    const cModernStyle& style = cModernStyle::current();
    cWnd::create(display, parent, XSTL_STRING("Progress Bar"), region,
                 style.background, flags);
    m_created = true;
    updateAnimationTimer();
}

void cProgressBar::setProgress(guint percent)
{
    m_progress = percent > 100 ? 100 : percent;
    if (hHandle != H_WND_NULL)
        invalidate(false);
}

guint cProgressBar::getProgress() const
{
    return m_progress;
}

void cProgressBar::setIndeterminate(bool indeterminate)
{
    if (m_indeterminate == indeterminate) return;
    m_indeterminate = indeterminate;
    updateAnimationTimer();
    if (hHandle != H_WND_NULL)
        invalidate(false);
}

bool cProgressBar::isIndeterminate() const
{
    return m_indeterminate;
}

void cProgressBar::updateAnimationTimer()
{
    if (!m_created) return;
    if (m_indeterminate)
        setTimer(GWS_PROGRESSBAR_TIMER, 32);
    else
        killTimer(GWS_PROGRESSBAR_TIMER);
}

void cProgressBar::onPaint(cDC& dc)
{
    cWnd::onPaint(dc);
    cProgressBar::paint(dc, getClientRect(), m_progress, m_indeterminate,
                        m_animationOffset);
}

void cProgressBar::onTimer(guint id)
{
    if (id == GWS_PROGRESSBAR_TIMER && m_indeterminate)
    {
        m_animationOffset = (m_animationOffset + 4) % 100;
        invalidate(false);
    }
    else
        cWnd::onTimer(id);
}

void cProgressBar::onDestroy()
{
    killTimer(GWS_PROGRESSBAR_TIMER);
    m_created = false;
    cWnd::onDestroy();
}

cToast::cToast() :
    m_duration(0),
    m_actionTextWidth(0),
    m_actionPressed(false)
{
}

void cToast::create(const cDisplay& display, const cWnd* parent,
                    const cRect& region, const cString& message,
                    const cString& actionLabel, guint durationMs)
{
    m_message = message;
    m_actionLabel = actionLabel;
    m_duration = durationMs;
    m_actionTextWidth = 0;
    const cModernStyle& style = cModernStyle::current();
    cWnd::create(display, parent, XSTL_STRING("Notification"), region,
                 style.surface, cWnd::GWS_WNDFLAGS_CHILD |
                 cWnd::GWS_WNDFLAGS_USEBACKGROUND | cWnd::GWS_WNDFLAGS_BACK_PAINT);
    if (m_duration)
        setTimer(GWS_TOAST_TIMER, m_duration);
}

void cToast::setMessage(const cString& message)
{
    m_message = message;
    if (hHandle != H_WND_NULL)
        invalidate(false);
}

void cToast::setActionLabel(const cString& label)
{
    m_actionLabel = label;
    m_actionTextWidth = 0;
    if (hHandle != H_WND_NULL)
        invalidate(false);
}

void cToast::dismiss()
{
    killTimer(GWS_TOAST_TIMER);
    close();
}

void cToast::paintMessage(cDC& dc, const cRect& rect, const cString& message)
{
    const gint width = rect.getBottomRightX() - rect.getUpperLeftX();
    gwsPaintToastMessage(dc, rect, message, width);
}

void cToast::onAction()
{
}

cRect cToast::actionRect()
{
    const cModernStyle& style = cModernStyle::current();
    const gint padding = style.px(12);
    const gint width = (gint)getClientRect().getWidth();
    const gint height = (gint)getClientRect().getHeight();
    gint right = width - padding;
    if (right < padding) right = padding;
    const gint available = right - padding;
    const gint textWidth = m_actionTextWidth > 0 ? m_actionTextWidth :
                           (gint)(m_actionLabel.length() * style.px(8));
    gint buttonWidth = textWidth + padding * 2;
    if (buttonWidth > available) buttonWidth = available;
    gint top = style.px(8);
    gint bottom = height - style.px(8);
    if (bottom < top) bottom = top;
    return cRect(right - buttonWidth, top, right, bottom);
}

void cToast::onPaint(cDC& dc)
{
    cWnd::onPaint(dc);
    const cModernStyle& style = cModernStyle::current();
    const cFont font = style.font(13);
    const gint width = (gint)getClientRect().getWidth();
    const gint height = (gint)getClientRect().getHeight();
    dc.setFont(font);
    m_actionTextWidth = m_actionLabel.length() ? (gint)dc.getTextWidth(m_actionLabel, font) : 0;
    const cRect button = actionRect();
    gint messageWidth = width - style.px(14) * 2;
    if (m_actionLabel.length())
    {
        const gint available = button.getUpperLeftX() - style.px(14) - style.px(10);
        if (available < messageWidth) messageWidth = available;
    }
    gwsPaintToastMessage(dc, cRect(0, 0, width, height), m_message, messageWidth);
    if (m_actionLabel.length())
    {
        style.rounded(dc, button.getUpperLeftX(), button.getUpperLeftY(),
                      button.getBottomRightX(), button.getBottomRightY(),
                      style.px(5), m_actionPressed ? style.pressed : style.hover);
        const cString action = gwsFitText(dc, m_actionLabel, font,
                                          button.getWidth() - style.px(12));
        const gint textWidth = (gint)dc.getTextWidth(action, font);
        dc.setForegroundColor(style.accent);
        dc.transparentTextout(button.getUpperLeftX() + ((gint)button.getWidth() - textWidth) / 2,
                              button.getUpperLeftY() + ((gint)button.getHeight() - (gint)dc.getTextHeight(action, font)) / 2,
                              action);
    }
}

void cToast::onLButtonDown(uint32 flags, const cPoint& point)
{
    if (m_actionLabel.length() && actionRect().isPtInShape(point))
    {
        m_actionPressed = true;
        grabMouse();
        invalidate(false);
    }
    else
        cWnd::onLButtonDown(flags, point);
}

void cToast::onLButtonUp(uint32 flags, const cPoint& point)
{
    const bool activate = m_actionPressed && actionRect().isPtInShape(point);
    if (m_actionPressed)
    {
        m_actionPressed = false;
        releaseGrab();
        invalidate(false);
    }
    if (activate)
    {
        onAction();
        dismiss();
    }
    else
        cWnd::onLButtonUp(flags, point);
}

void cToast::onTimer(guint id)
{
    if (id == GWS_TOAST_TIMER)
        dismiss();
    else
        cWnd::onTimer(id);
}
