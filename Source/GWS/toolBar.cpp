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
 * @file toolBar.cpp
 * @brief Owner-drawn toolbar, icon button and delayed tooltip implementation.
 * @author Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "GWS/toolBar.h"

namespace
{
    const guint TOOLTIP_TIMER = 0x5449;

    gint minInt(gint a, gint b) { return a < b ? a : b; }
    gint maxInt(gint a, gint b) { return a > b ? a : b; }

    bool isInside(const cRect& rect, const cPoint& point)
    {
        return rect.isPtInShape(point);
    }

    /** @brief Draw a small centered square used for the ellipsis glyph. */
    void dot(cDC& dc, gint x, gint y, gint size)
    {
        dc.fillRect(x - size / 2, y - size / 2,
                    x + (size + 1) / 2, y + (size + 1) / 2);
    }
}

void cToolBarPaintGlyph(cDC& dc, const cRect& bounds, cToolBarGlyph glyph,
                        cColor color)
{
    const gint left = bounds.getUpperLeftX();
    const gint top = bounds.getUpperLeftY();
    const gint right = bounds.getBottomRightX();
    const gint bottom = bounds.getBottomRightY();
    const gint cx = (left + right) / 2;
    const gint cy = (top + bottom) / 2;
    const gint size = minInt(right - left, bottom - top);
    if (size < 8) return;
    const gint half = size / 2;
    const gint x0 = cx - half;
    const gint x1 = cx + half;
    const gint y0 = cy - half;
    const gint y1 = cy + half;
    const gint wing = maxInt(3, size / 3);

    dc.setForegroundColor(color);
    switch (glyph)
    {
    case GWS_TOOLBAR_GLYPH_BACK:
    case GWS_TOOLBAR_GLYPH_FORWARD:
    {
        const gint direction = glyph == GWS_TOOLBAR_GLYPH_BACK ? -1 : 1;
        const gint tip = cx + direction * (half - 1);
        dc.fillRect(x0 + 1, cy - 1, x1 - 1, cy + 1);
        dc.line(tip, cy, tip - direction * wing, cy - wing);
        dc.line(tip, cy, tip - direction * wing, cy + wing);
        dc.line(tip - direction, cy, tip - direction * (wing + 1), cy - wing);
        dc.line(tip - direction, cy, tip - direction * (wing + 1), cy + wing);
        break;
    }
    case GWS_TOOLBAR_GLYPH_RELOAD:
    {
        const gint r = half - 1;
        const gint d = r * 3 / 4;
        dc.line(cx + r, cy + 2, cx + d, cy + d);
        dc.line(cx + d, cy + d, cx, cy + r);
        dc.line(cx, cy + r, cx - d, cy + d);
        dc.line(cx - d, cy + d, cx - r, cy);
        dc.line(cx - r, cy, cx - d, cy - d);
        dc.line(cx - d, cy - d, cx, cy - r);
        dc.line(cx, cy - r, cx + d, cy - d);
        dc.line(cx + d, cy - d, cx + r, cy - 3);
        dc.line(cx + r, cy - 3, cx + r, cy - 3 - wing);
        dc.line(cx + r, cy - 3, cx + r - wing, cy - 3);
        break;
    }
    case GWS_TOOLBAR_GLYPH_STOP:
        dc.drawRect(cx - wing, cy - wing, cx + wing + 1, cy + wing + 1);
        break;
    case GWS_TOOLBAR_GLYPH_HOME:
        dc.line(x0, cy, cx, y0);
        dc.line(cx, y0, x1, cy);
        dc.line(x0 + 2, cy - 1, x0 + 2, y1);
        dc.line(x0 + 2, y1, x1 - 2, y1);
        dc.line(x1 - 2, y1, x1 - 2, cy - 1);
        dc.line(cx - 2, y1, cx - 2, cy + 2);
        dc.line(cx + 2, y1, cx + 2, cy + 2);
        dc.line(cx - 2, cy + 2, cx + 2, cy + 2);
        break;
    case GWS_TOOLBAR_GLYPH_DOWNLOAD:
        dc.line(cx, y0, cx, cy + 2);
        dc.line(cx, cy + 2, cx - wing, cy - 1);
        dc.line(cx, cy + 2, cx + wing, cy - 1);
        dc.line(x0, y1 - 2, x0, y1);
        dc.line(x0, y1, x1, y1);
        dc.line(x1, y1, x1, y1 - 2);
        break;
    case GWS_TOOLBAR_GLYPH_MENU:
        for (gint i = -1; i <= 1; ++i)
            dc.fillRect(x0 + 1, cy + i * wing - 1, x1 - 1, cy + i * wing + 1);
        break;
    case GWS_TOOLBAR_GLYPH_OVERFLOW:
        dot(dc, cx - wing, cy, maxInt(2, size / 6));
        dot(dc, cx, cy, maxInt(2, size / 6));
        dot(dc, cx + wing, cy, maxInt(2, size / 6));
        break;
    case GWS_TOOLBAR_GLYPH_NONE:
    default:
        break;
    }
}

cToolTip::cToolTip() :
    m_host(NULL), m_anchorX(0), m_anchorY(0), m_left(0), m_top(0),
    m_right(0), m_bottom(0), m_delay(600), m_visible(false), m_pending(false)
{
}

guint cToolTip::timerId()
{
    return TOOLTIP_TIMER;
}

void cToolTip::cancel()
{
    if (m_pending && (m_host != NULL))
        m_host->killTimer(TOOLTIP_TIMER);
    m_pending = false;
    m_visible = false;
    m_host = NULL;
}

void cToolTip::schedule(cWnd& host, const cString& text,
                        gint anchorX, gint anchorY,
                        gint left, gint top, gint right, gint bottom,
                        guint delayMs)
{
    cancel();
    if (text.length() == 0 || right <= left || bottom <= top) return;
    m_host = &host;
    m_text = text;
    m_anchorX = anchorX;
    m_anchorY = anchorY;
    m_left = left;
    m_top = top;
    m_right = right;
    m_bottom = bottom;
    m_delay = delayMs == 0 ? 1 : delayMs;
    m_pending = true;
    m_host->setTimer(TOOLTIP_TIMER, m_delay);
}

bool cToolTip::onTimer(guint id)
{
    if ((id != TOOLTIP_TIMER) || !m_pending) return false;
    m_host->killTimer(TOOLTIP_TIMER);
    m_pending = false;
    m_visible = true;
    return true;
}

bool cToolTip::isVisible() const
{
    return m_visible;
}

void cToolTip::paint(cDC& dc, const cModernStyle& style) const
{
    if (!m_visible || m_text.length() == 0) return;

    const gint paddingX = style.px(10);
    const gint paddingY = style.px(5);
    const cFont font = style.font(13);
    const gint availableWidth = m_right - m_left - paddingX * 2;
    const gint availableHeight = m_bottom - m_top;
    if (availableWidth <= 0 || availableHeight <= 0) return;

    const gint fullWidth = (gint)dc.getTextWidth(m_text, font);
    const gint height = (gint)dc.getTextHeight("Ag", font) + paddingY * 2;
    const gint width = minInt(fullWidth + paddingX * 2, m_right - m_left);
    const gint boxHeight = minInt(height, availableHeight);
    if (width <= 0 || boxHeight <= 0) return;

    gint x = m_anchorX - width / 2;
    gint y = m_anchorY + style.px(6);
    if (x < m_left) x = m_left;
    if (x + width > m_right) x = m_right - width;
    if (y + boxHeight > m_bottom) y = m_anchorY - style.px(6) - boxHeight;
    if (y < m_top) y = m_top;

    style.rounded(dc, x, y, x + width, y + boxHeight, style.px(8), style.text);

    const cString shown = style.fitLabel(dc, m_text, font, width - paddingX * 2);
    dc.setFont(font);
    dc.setForegroundColor(style.surface);
    const gint textHeight = (gint)dc.getTextHeight("Ag", font);
    dc.transparentTextout(x + paddingX,
                          y + maxInt(0, (boxHeight - textHeight) / 2), shown);
}

cIconButton::cIconButton() :
    m_glyph(GWS_TOOLBAR_GLYPH_NONE), m_iconPainter(NULL), m_iconContext(NULL),
    m_command(NULL), m_commandContext(NULL), m_commandId(0), m_toolTipDelay(600),
    m_enabled(true), m_hover(false), m_pressed(false), m_focused(false)
{
}

void cIconButton::setGlyph(cToolBarGlyph glyph, const cString& label)
{
    m_glyph = glyph;
    m_iconPainter = NULL;
    m_iconContext = NULL;
    m_label = label;
    invalidateIfCreated();
}

void cIconButton::setCustomIcon(cToolBarIconPainter painter, void* context,
                                const cString& label)
{
    m_iconPainter = painter;
    m_iconContext = context;
    m_glyph = GWS_TOOLBAR_GLYPH_NONE;
    m_label = label;
    invalidateIfCreated();
}

void cIconButton::setCommand(uint32 commandId, cToolBarCommand command, void* context)
{
    m_commandId = commandId;
    m_command = command;
    m_commandContext = context;
}

void cIconButton::setEnabled(bool enabled)
{
    if (m_enabled == enabled) return;
    m_enabled = enabled;
    if (!enabled)
    {
        m_pressed = false;
        m_toolTip.cancel();
    }
    invalidateIfCreated();
}

void cIconButton::setToolTip(const cString& text, guint delayMs)
{
    m_toolTipText = text;
    m_toolTipDelay = delayMs;
    m_toolTip.cancel();
    invalidateIfCreated();
}

bool cIconButton::isEnabled() const
{
    return m_enabled;
}

bool cIconButton::contains(const cPoint& point)
{
    return isInside(getClientRect(), point);
}

void cIconButton::invalidateIfCreated()
{
    if (isValid()) invalidate();
}

void cIconButton::invoke()
{
    if (!m_enabled || m_command == NULL) return;
    cToolBarCommand callback = m_command;
    void* context = m_commandContext;
    const uint32 id = m_commandId;
    callback(context, id);
}

void cIconButton::onPaint(cDC& dc)
{
    const cModernStyle& style = cModernStyle::current();
    const cRect client = getClientRect();
    const gint left = client.getUpperLeftX();
    const gint top = client.getUpperLeftY();
    const gint right = client.getBottomRightX();
    const gint bottom = client.getBottomRightY();
    const gint width = right - left;
    const gint height = bottom - top;
    dc.setForegroundColor(style.background);
    dc.fillRect(left, top, right, bottom);

    if (m_enabled && (m_hover || m_pressed || m_focused))
    {
        const gint pad = style.px(2);
        style.framed(dc, cRect(left + pad, top + pad, right - pad, bottom - pad),
                     style.px(9), m_pressed ? style.pressed : style.hover,
                     style.accent, m_focused ? pad : 0);
    }

    const gint iconSize = minInt(style.px(20), minInt(width - style.px(8), height - style.px(8)));
    const gint iconTop = m_label.length() == 0 ? top + (height - iconSize) / 2 : top + style.px(4);
    const cRect iconBounds(left + (width - iconSize) / 2, iconTop,
                           left + (width + iconSize) / 2, iconTop + iconSize);
    const cColor ink = m_enabled ? style.text : style.disabled;
    if (m_iconPainter != NULL)
        m_iconPainter(dc, iconBounds, ink, m_iconContext);
    else
        cToolBarPaintGlyph(dc, iconBounds, m_glyph, ink);

    if (m_label.length() != 0 && height > style.px(20))
    {
        const cFont font = style.font(10);
        dc.setFont(font);
        dc.setForegroundColor(ink);
        const gint textWidth = (gint)dc.getTextWidth(m_label, font);
        dc.transparentTextout(left + (width - textWidth) / 2,
                              bottom - (gint)dc.getTextHeight("Ag", font) - style.px(2), m_label);
    }
    m_toolTip.paint(dc, style);
}

void cIconButton::onMouseMove(uint32, const cPoint& point)
{
    const bool inside = contains(point);
    if (inside != m_hover)
    {
        m_hover = inside;
        invalidateIfCreated();
    }
    if (inside && m_enabled && m_toolTipText.length() != 0 && !m_toolTip.isVisible())
    {
        const cRect client = getClientRect();
        m_toolTip.schedule(*this, m_toolTipText,
                           (client.getUpperLeftX() + client.getBottomRightX()) / 2,
                           client.getBottomRightY(), client.getUpperLeftX(), client.getUpperLeftY(),
                           client.getBottomRightX(), client.getBottomRightY(), m_toolTipDelay);
    }
    else if (!inside)
        m_toolTip.cancel();
}

void cIconButton::onLButtonDown(uint32, const cPoint& point)
{
    if (!m_enabled || !contains(point)) return;
    m_pressed = true;
    m_focused = true;
    setFocus();
    invalidateIfCreated();
}

void cIconButton::onLButtonUp(uint32, const cPoint& point)
{
    const bool invokeCommand = m_pressed && m_enabled && contains(point);
    m_pressed = false;
    invalidateIfCreated();
    if (invokeCommand) invoke();
}

void cIconButton::onEnter()
{
    if (m_enabled) m_hover = true;
    invalidateIfCreated();
}

void cIconButton::onLeave()
{
    m_hover = false;
    m_pressed = false;
    m_toolTip.cancel();
    invalidateIfCreated();
}

void cIconButton::onFocusIn()
{
    m_focused = true;
    invalidateIfCreated();
}

void cIconButton::onFocusOut()
{
    m_focused = false;
    m_pressed = false;
    invalidateIfCreated();
}

void cIconButton::onTimer(guint id)
{
    if (m_toolTip.onTimer(id))
        invalidateIfCreated();
    else
        cWnd::onTimer(id);
}

void cIconButton::onChar(uint32, gchar character)
{
    if (m_enabled && m_focused &&
        ((character == GWS_VK_RETURN) || (character == GWS_VK_SPACE)))
        invoke();
}

cToolBar::cAction::cAction() :
    id(0), glyph(GWS_TOOLBAR_GLYPH_NONE), painter(NULL), iconContext(NULL),
    command(NULL), commandContext(NULL), width(0), priority(0), shortcut(0),
    modifiers(0), side(GWS_TOOLBAR_LEADING), separator(false), enabled(true),
    overflowed(false)
{
}

cToolBar::cToolBar() :
    m_fieldPainter(NULL), m_fieldContext(NULL), m_overflowCommand(NULL),
    m_overflowContext(NULL), m_fieldMinimum(120), m_hovered(-1), m_pressed(-1),
    m_keyboardFocus(-1), m_toolTipDelay(600), m_overflowVisible(false),
    m_hover(false), m_focused(false), m_fieldFocused(false)
{
}

uint cToolBar::addAction(uint32 id, cToolBarGlyph glyph, const cString& tip,
                         cToolBarCommand command, void* context,
                         cToolBarSide side, gint width, gint priority,
                         const cString& label)
{
    cAction action;
    action.id = id;
    action.glyph = glyph;
    action.tip = tip;
    action.label = label;
    action.command = command;
    action.commandContext = context;
    action.side = side;
    action.width = width;
    action.priority = priority;
    m_actions.append(action);
    const uint index = m_actions.getSize() - 1;
    invalidateIfCreated();
    return index;
}

uint cToolBar::addCustomAction(uint32 id, cToolBarIconPainter painter,
                               void* iconContext, const cString& tip,
                               cToolBarCommand command, void* commandContext,
                               cToolBarSide side, gint width, gint priority,
                               const cString& label)
{
    const uint index = addAction(id, GWS_TOOLBAR_GLYPH_NONE, tip, command,
                                 commandContext, side, width, priority, label);
    m_actions[index].painter = painter;
    m_actions[index].iconContext = iconContext;
    return index;
}

void cToolBar::addSeparator(cToolBarSide side)
{
    cAction action;
    action.side = side;
    action.separator = true;
    action.priority = -1000;
    m_actions.append(action);
    invalidateIfCreated();
}

void cToolBar::setFieldMinimum(gint logicalWidth)
{
    m_fieldMinimum = logicalWidth < 0 ? 0 : logicalWidth;
    invalidateIfCreated();
}

void cToolBar::setFieldPainter(cToolBarIconPainter painter, void* context)
{
    m_fieldPainter = painter;
    m_fieldContext = context;
    invalidateIfCreated();
}

void cToolBar::setFieldFocused(bool focused)
{
    if (m_fieldFocused == focused) return;
    m_fieldFocused = focused;
    invalidateIfCreated();
}

void cToolBar::setOverflowCommand(cToolBarCommand command, void* context)
{
    m_overflowCommand = command;
    m_overflowContext = context;
}

void cToolBar::setShortcut(uint actionIndex, gchar key, uint32 modifiers)
{
    if (actionIndex >= m_actions.getSize()) return;
    m_actions[actionIndex].shortcut = key;
    m_actions[actionIndex].modifiers = modifiers;
}

void cToolBar::setActionEnabled(uint actionIndex, bool enabled)
{
    if (actionIndex >= m_actions.getSize()) return;
    m_actions[actionIndex].enabled = enabled;
    invalidateIfCreated();
}

bool cToolBar::isActionOverflowed(uint actionIndex)
{
    if (isValid()) layout();
    return (actionIndex < m_actions.getSize()) && m_actions[actionIndex].overflowed;
}

cRect cToolBar::getFieldRect()
{
    if (isValid()) layout();
    return m_fieldBounds;
}

cRect cToolBar::getFieldRect(const cRect& bounds)
{
    layout(bounds);
    return m_fieldBounds;
}

gint cToolBar::commandAt(const cRect& bounds, const cPoint& point)
{
    layout(bounds);
    const gint hit = hitTest(point);
    if (hit == -2) return 0;
    if (hit < 0 || !m_actions[(uint)hit].enabled) return -1;
    return (gint)m_actions[(uint)hit].id;
}

cString cToolBar::toolTipForCommand(uint32 commandId) const
{
    for (uint i = 0; i < m_actions.getSize(); ++i)
    {
        if (!m_actions[i].separator && m_actions[i].id == commandId)
            return m_actions[i].tip;
    }
    return cString("");
}

void cToolBar::invalidateIfCreated()
{
    if (isValid()) invalidate();
}

gint cToolBar::actionWidth(const cAction& action) const
{
    const cModernStyle& style = cModernStyle::current();
    if (action.separator) return style.px(9);
    return action.width > 0 ? style.px(action.width) : style.px(36);
}

void cToolBar::layout()
{
    layout(getClientRect());
}

void cToolBar::layout(const cRect& client)
{
    const cModernStyle& style = cModernStyle::current();
    const gint boundsLeft = client.getUpperLeftX();
    const gint boundsTop = client.getUpperLeftY();
    const gint boundsRight = client.getBottomRightX();
    const gint boundsBottom = client.getBottomRightY();
    const gint boundsWidth = maxInt(0, boundsRight - boundsLeft);
    const gint boundsHeight = maxInt(0, boundsBottom - boundsTop);
    const gint margin = minInt(style.px(4), boundsWidth / 2);
    const gint verticalInset = minInt(style.px(3), boundsHeight / 2);
    const gint left = boundsLeft + margin;
    const gint right = boundsRight - margin;
    const gint top = boundsTop;
    const gint bottom = boundsBottom;
    const gint available = maxInt(0, right - left);
    const gint gap = style.px(4);
    const gint fieldMinimum = style.px(m_fieldMinimum);
    const gint overflowWidth = minInt(style.px(36), available);
    bool hidden = false;

    for (uint i = 0; i < m_actions.getSize(); ++i)
    {
        m_actions[i].overflowed = false;
        m_actions[i].bounds = cRect(0, 0, 0, 0);
    }

    gint total = 0;
    for (uint i = 0; i < m_actions.getSize(); ++i)
        total += actionWidth(m_actions[i]);

    while (total + fieldMinimum + (m_actions.getSize() ? gap * 2 : 0) +
           (hidden ? overflowWidth + gap : 0) > available)
    {
        gint candidate = -1;
        gint candidatePriority = 0x7fffffff;
        for (uint i = 0; i < m_actions.getSize(); ++i)
        {
            cAction& action = m_actions[i];
            if (action.overflowed) continue;
            if ((candidate < 0) || (action.priority < candidatePriority))
            {
                candidate = (gint)i;
                candidatePriority = action.priority;
            }
        }
        if (candidate < 0) break;
        cAction& action = m_actions[(uint)candidate];
        action.overflowed = true;
        total -= actionWidth(action);
        hidden = true;
    }

    m_overflowVisible = hidden;
    gint leading = left;
    gint trailing = right;
    if (m_overflowVisible)
    {
        m_overflowBounds = cRect(right - overflowWidth, top, right, bottom);
        trailing -= overflowWidth + gap;
    }
    else
        m_overflowBounds = cRect(0, 0, 0, 0);

    for (uint i = 0; i < m_actions.getSize(); ++i)
    {
        cAction& action = m_actions[i];
        if (action.overflowed || (action.side != GWS_TOOLBAR_LEADING)) continue;
        const gint width = actionWidth(action);
        action.bounds = cRect(leading, top, leading + width, bottom);
        leading += width;
    }
    for (uint i = m_actions.getSize(); i > 0; --i)
    {
        cAction& action = m_actions[i - 1];
        if (action.overflowed || (action.side != GWS_TOOLBAR_TRAILING)) continue;
        const gint width = actionWidth(action);
        action.bounds = cRect(trailing - width, top, trailing, bottom);
        trailing -= width;
    }

    gint fieldLeft = leading;
    gint fieldRight = trailing;
    if (m_actions.getSize())
    {
        fieldLeft += gap;
        fieldRight -= gap;
    }
    if (fieldRight < fieldLeft) fieldRight = fieldLeft;
    m_fieldBounds = cRect(fieldLeft, top + verticalInset,
                          fieldRight, bottom - verticalInset);
}

gint cToolBar::hitTest(const cPoint& point) const
{
    if (m_overflowVisible && isInside(m_overflowBounds, point)) return -2;
    for (uint i = 0; i < m_actions.getSize(); ++i)
    {
        const cAction& action = m_actions[i];
        if (!action.overflowed && !action.separator && isInside(action.bounds, point))
            return (gint)i;
    }
    return -1;
}

void cToolBar::paintAction(cDC& dc, const cAction& action, bool hovered,
                           bool pressed, bool focused) const
{
    const cModernStyle& style = cModernStyle::current();
    const gint left = action.bounds.getUpperLeftX();
    const gint top = action.bounds.getUpperLeftY();
    const gint right = action.bounds.getBottomRightX();
    const gint bottom = action.bounds.getBottomRightY();
    if (action.separator)
    {
        dc.setForegroundColor(style.border);
        const gint x = (left + right) / 2;
        dc.line(x, top + style.px(10), x, bottom - style.px(10));
        return;
    }
    if (action.enabled && (hovered || pressed || focused))
    {
        const gint pad = style.px(2);
        const gint dy = action.label.length() ? pad : maxInt(pad, (bottom - top - style.px(34)) / 2);
        style.framed(dc, cRect(left + pad, top + dy, right - pad, bottom - dy),
                     style.px(10), pressed ? style.pressed : style.hover,
                     style.accent, focused ? pad : 0);
    }

    const gint width = right - left;
    const gint height = bottom - top;
    gint iconSize = style.px(18);
    if (width < iconSize) iconSize = width;
    if (height < iconSize) iconSize = height;
    const bool hasLabel = action.label.length() != 0 && height >= style.px(30);
    const gint iconTop = hasLabel ? top + style.px(3) : top + (height - iconSize) / 2;
    const cRect iconBounds(left + (width - iconSize) / 2, iconTop,
                           left + (width + iconSize) / 2, iconTop + iconSize);
    const cColor ink = action.enabled ? style.text : style.disabled;
    if (action.painter != NULL)
        action.painter(dc, iconBounds, ink, action.iconContext);
    else
        cToolBarPaintGlyph(dc, iconBounds, action.glyph, ink);
    if (hasLabel)
    {
        const cFont font = style.font(10);
        dc.setFont(font);
        dc.setForegroundColor(ink);
        const gint textWidth = (gint)dc.getTextWidth(action.label, font);
        dc.transparentTextout(left + (width - textWidth) / 2,
                              bottom - (gint)dc.getTextHeight("Ag", font) - style.px(1),
                              action.label);
    }
}

void cToolBar::onPaint(cDC& dc)
{
    const cRect client = getClientRect();
    gint hoverId = -1;
    if (m_hovered == -2)
        hoverId = 0;
    else if (m_hovered >= 0 && (uint)m_hovered < m_actions.getSize())
        hoverId = (gint)m_actions[(uint)m_hovered].id;
    paint(dc, client, hoverId);
    if (m_fieldPainter == NULL && m_fieldBounds.getBottomRightX() > m_fieldBounds.getUpperLeftX())
    {
        const cModernStyle& style = cModernStyle::current();
        style.framed(dc, m_fieldBounds, style.px(10), style.surface,
                     m_fieldFocused ? style.accent : style.border, style.px(m_fieldFocused ? 2 : 1));
    }
    m_toolTip.paint(dc, cModernStyle::current());
}

void cToolBar::paint(cDC& dc, const cRect& bounds, gint hoverId)
{
    layout(bounds);
    const cModernStyle& style = cModernStyle::current();
    const gint left = bounds.getUpperLeftX();
    const gint top = bounds.getUpperLeftY();
    const gint right = bounds.getBottomRightX();
    const gint bottom = bounds.getBottomRightY();
    dc.setForegroundColor(style.surface);
    dc.fillRect(left, top, right, bottom);

    if (m_fieldPainter != NULL &&
        m_fieldBounds.getBottomRightX() > m_fieldBounds.getUpperLeftX())
    {
        style.framed(dc, m_fieldBounds, style.px(10), style.surface,
                     m_fieldFocused ? style.accent : style.border, style.px(m_fieldFocused ? 2 : 1));
        m_fieldPainter(dc, m_fieldBounds, style.text, m_fieldContext);
    }

    for (uint i = 0; i < m_actions.getSize(); ++i)
    {
        const cAction& action = m_actions[i];
        if (action.overflowed) continue;
        paintAction(dc, action, hoverId >= 0 && (gint)action.id == hoverId,
                    (gint)i == m_pressed,
                    m_focused && ((gint)i == m_keyboardFocus));
    }
    if (m_overflowVisible)
    {
        const gint leftOverflow = m_overflowBounds.getUpperLeftX();
        const gint topOverflow = m_overflowBounds.getUpperLeftY();
        const gint rightOverflow = m_overflowBounds.getBottomRightX();
        const gint bottomOverflow = m_overflowBounds.getBottomRightY();
        if (hoverId == 0 || m_pressed == -2)
            style.rounded(dc, leftOverflow + style.px(2), topOverflow + style.px(3),
                          rightOverflow - style.px(2), bottomOverflow - style.px(3),
                          style.px(6), m_pressed == -2 ? style.pressed : style.hover);
        const gint iconSize = minInt(style.px(18), bottomOverflow - topOverflow);
        const cRect iconBounds((leftOverflow + rightOverflow - iconSize) / 2,
                               (topOverflow + bottomOverflow - iconSize) / 2,
                               (leftOverflow + rightOverflow + iconSize) / 2,
                               (topOverflow + bottomOverflow + iconSize) / 2);
        cToolBarPaintGlyph(dc, iconBounds, GWS_TOOLBAR_GLYPH_OVERFLOW, style.text);
    }
}

void cToolBar::updateToolTip(gint index)
{
    if (index >= 0 && (uint)index < m_actions.getSize() &&
        m_actions[(uint)index].enabled && m_actions[(uint)index].tip.length() != 0)
    {
        const cRect client = getClientRect();
        const cRect action = m_actions[(uint)index].bounds;
        m_toolTip.schedule(*this, m_actions[(uint)index].tip,
                           (action.getUpperLeftX() + action.getBottomRightX()) / 2,
                           action.getBottomRightY(), client.getUpperLeftX(), client.getUpperLeftY(),
                           client.getBottomRightX(), client.getBottomRightY(), m_toolTipDelay);
    }
    else if (index == -2 && m_overflowVisible)
    {
        const cRect client = getClientRect();
        m_toolTip.schedule(*this, cString("More actions"),
                           (m_overflowBounds.getUpperLeftX() + m_overflowBounds.getBottomRightX()) / 2,
                           m_overflowBounds.getBottomRightY(), client.getUpperLeftX(), client.getUpperLeftY(),
                           client.getBottomRightX(), client.getBottomRightY(), m_toolTipDelay);
    }
    else
        m_toolTip.cancel();
}

void cToolBar::onMouseMove(uint32, const cPoint& point)
{
    layout();
    const gint next = hitTest(point);
    if (next != m_hovered)
    {
        m_hovered = next;
        updateToolTip(next);
        invalidateIfCreated();
    }
    m_hover = true;
}

void cToolBar::onLButtonDown(uint32, const cPoint& point)
{
    layout();
    m_pressed = hitTest(point);
    if (m_pressed >= 0)
    {
        const uint index = (uint)m_pressed;
        if (!m_actions[index].enabled) m_pressed = -1;
        else m_keyboardFocus = m_pressed;
    }
    if (m_pressed != -1)
    {
        m_focused = true;
        setFocus();
    }
    invalidateIfCreated();
}

void cToolBar::activate(gint index)
{
    if (index == -2)
    {
        cToolBarCommand callback = m_overflowCommand;
        void* context = m_overflowContext;
        if (callback != NULL) callback(context, 0);
        return;
    }
    if (index < 0 || (uint)index >= m_actions.getSize()) return;
    const cAction& action = m_actions[(uint)index];
    if (!action.enabled || action.command == NULL) return;
    cToolBarCommand callback = action.command;
    void* context = action.commandContext;
    const uint32 id = action.id;
    callback(context, id);
}

void cToolBar::onLButtonUp(uint32, const cPoint& point)
{
    layout();
    const gint released = hitTest(point);
    const gint pressed = m_pressed;
    m_pressed = -1;
    invalidateIfCreated();
    if (released == pressed && pressed != -1) activate(pressed);
}

void cToolBar::onEnter()
{
    m_hover = true;
}

void cToolBar::onLeave()
{
    m_hover = false;
    m_pressed = -1;
    m_hovered = -1;
    m_toolTip.cancel();
    invalidateIfCreated();
}

void cToolBar::onFocusIn()
{
    m_focused = true;
    if (m_keyboardFocus < 0)
    {
        for (uint i = 0; i < m_actions.getSize(); ++i)
        {
            if (!m_actions[i].separator && m_actions[i].enabled &&
                !m_actions[i].overflowed)
            {
                m_keyboardFocus = (gint)i;
                break;
            }
        }
    }
    invalidateIfCreated();
}

void cToolBar::onFocusOut()
{
    m_focused = false;
    m_pressed = -1;
    invalidateIfCreated();
}

void cToolBar::onTimer(guint id)
{
    if (m_toolTip.onTimer(id))
        invalidateIfCreated();
    else
        cWnd::onTimer(id);
}

void cToolBar::onChar(uint32 flags, gchar character)
{
    if ((character == GWS_VK_RETURN) || (character == GWS_VK_SPACE))
    {
        if (m_focused && m_keyboardFocus >= 0)
            activate(m_keyboardFocus);
        return;
    }
    if (character == GWS_VK_TAB)
    {
        const gint direction = (flags & ShiftDown) ? -1 : 1;
        if (m_actions.isEmpty()) return;
        gint index = m_keyboardFocus;
        for (uint count = 0; count < m_actions.getSize(); ++count)
        {
            index += direction;
            if (index < 0) index = (gint)m_actions.getSize() - 1;
            if ((uint)index >= m_actions.getSize()) index = 0;
            if (!m_actions[(uint)index].separator && m_actions[(uint)index].enabled &&
                !m_actions[(uint)index].overflowed)
            {
                m_keyboardFocus = index;
                invalidateIfCreated();
                break;
            }
        }
    }
    for (uint i = 0; i < m_actions.getSize(); ++i)
    {
        const cAction& action = m_actions[i];
        if (!action.enabled || action.shortcut == 0 ||
            action.modifiers != flags) continue;
        if ((action.shortcut == character) ||
            ((action.shortcut >= 'a' && action.shortcut <= 'z') &&
             (action.shortcut - 'a' + 'A' == character)) ||
            ((action.shortcut >= 'A' && action.shortcut <= 'Z') &&
             (action.shortcut - 'A' + 'a' == character)))
        {
            activate((gint)i);
            return;
        }
    }
}

bool cToolBar::onShortcut(gchar key)
{
    for (uint i = 0; i < m_actions.getSize(); ++i)
    {
        const cAction& action = m_actions[i];
        if (action.enabled && action.shortcut != 0 &&
            ((action.shortcut == key) ||
             ((action.shortcut >= 'a' && action.shortcut <= 'z') &&
              (action.shortcut - 'a' + 'A' == key)) ||
             ((action.shortcut >= 'A' && action.shortcut <= 'Z') &&
              (action.shortcut - 'A' + 'a' == key))))
        {
            activate((gint)i);
            return true;
        }
    }
    return false;
}
