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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER AND CONTRIBUTORS "AS IS"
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
#include "GWS/tabStrip.h"

cTabStrip::cTabStrip(int width, uint total, uint current, uint start,
                     bool actionVisible) :
    count(0),
    clientWidth(0),
    first(0),
    visible(0),
    left(0),
    end(0),
    slot(0),
    add(0),
    dropdown(0),
    arrows(0),
    overflow(false),
    m_actionVisible(false),
    m_captured(false),
    m_dragging(false),
    m_hasRequest(false),
    m_hover({NONE, 0}),
    m_pressed({NONE, 0}),
    m_request({REQUEST_NONE, 0, 0, 0, 0}),
    m_actionId(0),
    m_origin(0),
    m_dragIndex(0xffffffffU),
    m_dragDestination(0),
    m_edgeTicks(0),
    m_downX(0),
    m_downY(0),
    m_pointerX(0),
    m_pointerY(0),
    m_offset(0),
    m_currentIndex(0)
{
    setLayout(width, total, current, start, actionVisible);
}

void cTabStrip::setLayout(int width, uint total, uint current, uint start,
                          bool actionVisible, bool keepCurrentVisible)
{
    const cModernStyle& style = cModernStyle::current();
    const int button = style.px(cTabStrip::BUTTON);
    const int arrow = style.px(cTabStrip::ARROW);
    const int margin = style.px(8);
    count = total;
    clientWidth = width > 0 ? width : 0;
    m_actionVisible = actionVisible;
    width = clientWidth;
    dropdown = m_actionVisible && width > 2 * button + style.px(16) ? width - button - margin : 0;
    left = width ? margin : 0;
    const int rightControl = dropdown ? dropdown : width - button - margin;
    int room = rightControl - button - style.px(4) - left;
    if (room < 0) room = 0;
    overflow = total > 1 && total > (uint)(room / style.px(100));
    arrows = overflow && room >= 2 * arrow + style.px(44) ? arrow : 0;
    room -= arrows * 2;
    left += arrows;

    if (total == 0)
    {
        first = 0;
        visible = 0;
        slot = 0;
    }
    else
    {
        visible = room >= style.px(100) ? (uint)(room / style.px(100)) : 1;
        if (visible > total) visible = total;
        if (start > total - visible) start = total - visible;
        if (current >= total) current = total - 1;
        if (keepCurrentVisible)
        {
            if (current < start) start = current;
            if (current >= start + visible) start = current - visible + 1;
        }
        first = start;
        slot = room > 0 ? room / (int)visible : 0;
        if (slot > style.px(240)) slot = style.px(240);
        m_currentIndex = current;
    }
    if (!total) m_currentIndex = 0;
    end = left + (int)visible * slot;
    add = end + (arrows ? arrows : style.px(4));
    if (m_captured && m_dragging && count)
    {
        if (m_dragIndex >= count) m_dragIndex = count - 1;
        if (m_dragDestination >= count) m_dragDestination = count - 1;
    }
}

int cTabStrip::x(uint index) const
{
    if (index < first || index >= first + visible) return left;
    return left + (int)(index - first) * slot;
}

cTabStrip::cHit cTabStrip::hit(int px, int py) const
{
    const cModernStyle& style = cModernStyle::current();
    const int button = style.px(cTabStrip::BUTTON);
    if (py < style.px(5) || py >= style.px(40) || px < 0 || px >= clientWidth)
        return {NONE, 0};
    if (dropdown && px >= dropdown && px < dropdown + button)
        return {ACTION_BUTTON, 0};
    if (slot > 0 && px >= left && px < end)
    {
        const uint index = first + (uint)((px - left) / slot);
        const int inset = x(index) + slot - px;
        if (slot > style.px(3) && inset <= style.px(3)) return {NONE, 0};
        if (slot >= style.px(52) && inset <= style.px(27) &&
            py >= style.px(10) && py < style.px(35))
            return {CLOSE, index};
        return {SELECT, index};
    }
    if (px >= add && px < add + button) return {NEW_TAB, 0};
    if (arrows && px >= left - arrows && px < left && first)
        return {PREVIOUS, first - 1};
    if (arrows && first + visible < count && px >= end && px < end + arrows)
        return {NEXT, first + visible};
    return {NONE, 0};
}

uint cTabStrip::destination(int center) const
{
    if (!count) return 0;
    if (!slot || !visible || center < left) return first;
    if (center >= end) return first + visible - 1;
    return first + (uint)((center - left) / slot);
}

void cTabStrip::setActionId(uint actionId)
{
    m_actionId = actionId;
}

void cTabStrip::request(RequestType type, uint index, uint from, uint to)
{
    if (m_hasRequest) return;
    m_request.type = type;
    m_request.index = index;
    m_request.from = from;
    m_request.to = to;
    m_request.actionId = m_actionId;
    m_hasRequest = true;
}

void cTabStrip::updateHover(int px, int py)
{
    const cHit next = hit(px, py);
    m_hover = next;
}

void cTabStrip::pointerDown(int px, int py)
{
    m_pointerX = px;
    m_pointerY = py;
    m_downX = px;
    m_downY = py;
    m_pressed = hit(px, py);
    m_hover = m_pressed;
    m_captured = m_pressed.action != NONE;
    m_dragging = false;
    m_edgeTicks = 0;
    if (m_pressed.action == SELECT)
    {
        m_origin = m_pressed.index;
        m_dragIndex = m_pressed.index;
        m_dragDestination = m_pressed.index;
        m_offset = px - x(m_pressed.index);
    }
}

void cTabStrip::pointerMove(int px, int py)
{
    m_pointerX = px;
    m_pointerY = py;
    if (!m_captured)
    {
        updateHover(px, py);
        return;
    }
    if (m_pressed.action != SELECT) return;

    const int dx = px - m_downX;
    const int dy = py - m_downY;
    const int threshold = cModernStyle::current().px(5);
    if (!m_dragging && (dx <= -threshold || dx >= threshold ||
                        dy <= -threshold || dy >= threshold))
        m_dragging = true;
    if (m_dragging && py >= cModernStyle::current().px(5) &&
        py < cModernStyle::current().px(40))
    {
        m_dragDestination = destination(px - m_offset + slot / 2);
        if (px >= left && px < end) m_edgeTicks = 0;
    }
}

void cTabStrip::pointerUp(int px, int py)
{
    if (!m_captured)
    {
        pointerMove(px, py);
        return;
    }
    pointerMove(px, py);
    const bool dragged = m_dragging;
    const cHit released = hit(px, py);
    // Live reorder clients have already moved the item to m_dragIndex.
    const uint origin = m_dragIndex;
    const uint target = m_dragDestination;
    const int rowBottom = cModernStyle::current().px(40);
    const int detachTop = cModernStyle::current().px(60);
    const bool detach = dragged &&
        (py >= detachTop || py < 0 || px < 0 || px >= clientWidth);

    m_captured = false;
    m_dragging = false;
    m_edgeTicks = 0;
    m_pressed = {NONE, 0};
    m_dragIndex = 0xffffffffU;

    if (dragged)
    {
        if (detach) request(REQUEST_DETACH, origin, origin, target);
        else if (py >= cModernStyle::current().px(5) && py < rowBottom && target != origin)
            request(REQUEST_MOVE, origin, origin, target);
        updateHover(px, py);
        return;
    }
    if (released.action != m_hover.action || released.index != m_hover.index)
    {
        updateHover(px, py);
        return;
    }
    switch (released.action)
    {
    case SELECT:
        request(REQUEST_SELECT, released.index);
        break;
    case CLOSE:
        request(REQUEST_CLOSE, released.index);
        break;
    case NEW_TAB:
        request(REQUEST_NEW_TAB);
        break;
    case PREVIOUS:
    case NEXT:
        request(REQUEST_SELECT, released.index);
        break;
    case ACTION_BUTTON:
        request(REQUEST_ACTION, 0);
        break;
    default:
        break;
    }
    updateHover(px, py);
}

bool cTabStrip::scrollEdge()
{
    if (!m_captured || !m_dragging || m_pressed.action != SELECT ||
        !overflow || m_pointerY < cModernStyle::current().px(5) ||
        m_pointerY >= cModernStyle::current().px(40))
    {
        m_edgeTicks = 0;
        return false;
    }
    if ((m_pointerX >= left && m_pointerX < end) || ++m_edgeTicks < 8)
        return false;
    m_edgeTicks = 0;
    if (m_pointerX < left && first)
        --first;
    else if (m_pointerX >= end && first + visible < count)
        ++first;
    else
        return false;
    end = left + (int)visible * slot;
    add = end + (arrows ? arrows : 4);
    m_dragDestination = destination(m_pointerX - m_offset + slot / 2);
    return true;
}

void cTabStrip::cancel()
{
    if (m_captured && m_dragging)
        request(REQUEST_CANCELLED, m_origin, m_origin, m_dragDestination);
    m_captured = false;
    m_dragging = false;
    m_edgeTicks = 0;
    m_pressed = {NONE, 0};
    m_dragIndex = 0xffffffffU;
    m_hover = {NONE, 0};
}

bool cTabStrip::keyDown(uint32 key, bool shift)
{
    if (key == GWS_VK_ESCAPE)
    {
        if (m_captured || m_dragging) cancel();
        return true;
    }
    if (!count) return key == GWS_VK_LEFT || key == GWS_VK_RIGHT ||
                       key == GWS_VK_HOME || key == GWS_VK_END;

    uint selected = m_currentIndex;
    if (selected >= count) selected = count - 1;
    switch (key)
    {
    case GWS_VK_LEFT:
    case GWS_VK_PAGEUP:
        if (selected) --selected;
        else if (shift) selected = count - 1;
        request(REQUEST_SELECT, selected);
        return true;
    case GWS_VK_RIGHT:
    case GWS_VK_PAGEDOWN:
        if (selected + 1 < count) ++selected;
        else if (shift) selected = 0;
        request(REQUEST_SELECT, selected);
        return true;
    case GWS_VK_HOME:
        request(REQUEST_SELECT, 0);
        return true;
    case GWS_VK_END:
        request(REQUEST_SELECT, count - 1);
        return true;
    case GWS_VK_RETURN:
    case GWS_VK_SPACE:
        request(REQUEST_SELECT, selected);
        return true;
    case GWS_VK_DELETE:
    case GWS_VK_BACK:
        request(REQUEST_CLOSE, selected);
        return true;
    case GWS_VK_TAB:
        if (shift)
            request(REQUEST_SELECT, selected ? selected - 1 : count - 1);
        else
            request(REQUEST_SELECT, selected + 1 < count ? selected + 1 : 0);
        return true;
    case '+':
        request(REQUEST_NEW_TAB);
        return true;
    default:
        return false;
    }
}

bool cTabStrip::takeRequest(cRequest& requestOut)
{
    if (!m_hasRequest) return false;
    requestOut = m_request;
    m_request.type = REQUEST_NONE;
    m_hasRequest = false;
    return true;
}

bool cTabStrip::isCaptured() const { return m_captured; }
bool cTabStrip::isDragging() const { return m_dragging; }
cTabStrip::cHit cTabStrip::getHover() const { return m_hover; }
uint cTabStrip::getDraggedIndex() const { return m_dragIndex; }
uint cTabStrip::getDragOrigin() const { return m_origin; }
uint cTabStrip::getDragDestination() const { return m_dragDestination; }
int cTabStrip::getDragX() const { return m_pointerX - m_offset; }
int cTabStrip::getPointerX() const { return m_pointerX; }
int cTabStrip::getPointerY() const { return m_pointerY; }

void cTabStrip::recordDragMove(uint newIndex, uint selected)
{
    if (!m_captured || !m_dragging || newIndex >= count) return;
    m_dragIndex = newIndex;
    m_dragDestination = newIndex;
    m_currentIndex = selected < count ? selected : count - 1;
}

static void paintTabCross(cDC& dc, const cModernStyle& style,
                          gint x, gint y, cColor color)
{
    dc.setForegroundColor(color);
    const gint d = style.px(4);
    dc.line(x - d, y - d, x + d, y + d);
    dc.line(x - d, y + d, x + d, y - d);
}

static void paintTabArrow(cDC& dc, const cModernStyle& style, gint x, gint y,
                          bool right, cColor color)
{
    dc.setForegroundColor(color);
    const gint d = style.px(4);
    const gint direction = right ? 1 : -1;
    dc.line(x - direction * d, y - d, x + direction * d, y);
    dc.line(x + direction * d, y, x - direction * d, y + d);
}

gint cTabStrip::paint(cDC& dc, const cModernStyle& style, const cItemSource& items,
                      uint selected, gint top, uint phase) const
{
    const cFont font = style.font(15);
    dc.setFont(font);
    const gint centerY = top + style.px(22);
    const gint labelTop = centerY - (gint)dc.getTextHeight(XSTL_STRING("Ag"), font) / 2;
    const cHit hover = m_hover;
    const bool dragging = m_dragging;
    const uint dragIndex = m_dragIndex;
    const uint itemCount = items.getItemCount() < count ? items.getItemCount() : count;

    style.rounded(dc, 0, top, clientWidth, top + style.px(40), style.px(8), style.background);
    for (uint offset = 0; offset < visible; ++offset)
    {
        const uint index = first + offset;
        if (index >= itemCount || (dragging && index == dragIndex)) continue;
        int visualOffset = (int)offset;
        if (dragging && dragIndex >= first && dragIndex < first + visible)
        {
            if (index > dragIndex && index <= m_dragDestination) --visualOffset;
            else if (index < dragIndex && index >= m_dragDestination) ++visualOffset;
        }
        const gint tabX = left + visualOffset * slot;
        const gint right = tabX + slot - style.px(3);
        if (slot < style.px(26)) continue;
        const bool active = index == selected;
        const bool over = !dragging && hover.index == index &&
            (hover.action == SELECT || hover.action == CLOSE);
        if (active)
        {
            style.rounded(dc, tabX, top + style.px(5), right, top + style.px(40),
                          style.px(11), style.surface);
            dc.fillRect(tabX, centerY, right, top + style.px(40));
        }
        else if (over)
            style.rounded(dc, tabX, top + style.px(6), right, top + style.px(37), style.px(10), style.hover);
        else if (index + 1 != selected && index + 1 < first + visible)
        {
            dc.setForegroundColor(style.border);
            dc.fillRect(right, top + style.px(13), right + style.px(1), top + style.px(31));
        }

        cPaintItem item;
        if (!items.getPaintItem(index, item)) continue;
        gint textX = tabX + style.px(10);
        if (!item.busy && item.hasIcon && slot >= style.px(100))
        {
            items.paintIcon(dc, index, active, textX, top + style.px(14), style.px(16));
            textX += style.px(22);
        }
        else if (active && slot >= style.px(132))
        {
            // Sources may provide an active-tab logo in place of a favicon.
            items.paintIcon(dc, index, true, textX, top + style.px(12), style.px(22));
            textX += style.px(29);
        }

        const gint room = right - textX - (slot >= style.px(52) ? style.px(27) : style.px(6));
        const cString title = style.fitLabel(dc, item.title, font, room);
        dc.setForegroundColor(active ? style.text : style.muted);
        if (room > style.px(12)) dc.transparentTextout(textX, labelTop, title);
        if (slot >= style.px(52))
        {
            const gint closeX = right - style.px(12);
            if (over && hover.action == CLOSE)
                style.rounded(dc, closeX - style.px(10), top + style.px(12),
                              closeX + style.px(10), top + style.px(32),
                              style.px(10), style.pressed);
            paintTabCross(dc, style, closeX, centerY, style.muted);
        }
        if (item.busy || (active && dragging))
        {
            const gint busyWidth = right - tabX - style.px(18);
            const gint segment = busyWidth < style.px(28) ? busyWidth : style.px(28);
            const gint offsetPhase = busyWidth > segment ?
                (gint)(phase % (uint)(busyWidth - segment + 1)) : 0;
            if (segment > 0)
            {
                dc.setForegroundColor(style.accent);
                dc.fillRect(tabX + style.px(9) + offsetPhase, top + style.px(6),
                            tabX + style.px(9) + offsetPhase + segment, top + style.px(8));
            }
        }
    }

    if (dragging && dragIndex < itemCount)
    {
        gint tabX = getDragX();
        if (tabX < left) tabX = left;
        if (tabX > end - slot) tabX = end - slot;
        const gint right = tabX + slot - style.px(3);
        style.rounded(dc, tabX, top + style.px(6), right, top + style.px(38), style.px(9), style.pressed);
        cPaintItem item;
        if (items.getPaintItem(dragIndex, item))
        {
            gint textX = tabX + style.px(10);
            if (!item.busy && item.hasIcon && slot >= style.px(100))
            {
                items.paintIcon(dc, dragIndex, true, textX, top + style.px(14), style.px(16));
                textX += style.px(22);
            }
            else if (slot >= style.px(132))
            {
                items.paintIcon(dc, dragIndex, true, textX, top + style.px(12), style.px(22));
                textX += style.px(29);
            }
            const gint room = right - textX - (slot >= style.px(52) ? style.px(27) : style.px(6));
            const cString title = style.fitLabel(dc, item.title, font, room);
            dc.setForegroundColor(style.text);
            if (room > style.px(12)) dc.transparentTextout(textX, labelTop, title);
            if (slot >= style.px(52))
                paintTabCross(dc, style, right - style.px(12), centerY, style.muted);
        }
    }

    if (arrows)
    {
        const gint previousX = left - arrows / 2;
        const gint nextX = end + arrows / 2;
        if (first && hover.action == PREVIOUS)
            style.rounded(dc, previousX - style.px(10), centerY - style.px(10),
                          previousX + style.px(10), centerY + style.px(10),
                          style.px(10), style.hover);
        if (first + visible < count && hover.action == NEXT)
            style.rounded(dc, nextX - style.px(10), centerY - style.px(10),
                          nextX + style.px(10), centerY + style.px(10),
                          style.px(10), style.hover);
        paintTabArrow(dc, style, previousX, centerY, false, first ? style.text : style.disabled);
        paintTabArrow(dc, style, nextX, centerY, true,
                      first + visible < count ? style.text : style.disabled);
    }

    const gint addX = add + style.px(cTabStrip::BUTTON) / 2;
    style.rounded(dc, addX - style.px(14), top + style.px(8),
                  addX + style.px(14), top + style.px(36), style.px(14),
                  hover.action == NEW_TAB ? style.hover : style.background);
    dc.setForegroundColor(style.text);
    dc.line(addX - style.px(5), centerY, addX + style.px(6), centerY);
    dc.line(addX, centerY - style.px(5), addX, centerY + style.px(6));
    if (dropdown)
    {
        const gint actionX = dropdown + style.px(cTabStrip::BUTTON) / 2;
        style.rounded(dc, actionX - style.px(14), top + style.px(8),
                      actionX + style.px(14), top + style.px(36), style.px(14),
                      hover.action == ACTION_BUTTON ? style.hover : style.background);
        dc.setForegroundColor(style.muted);
        dc.line(actionX - style.px(6), centerY - style.px(3),
                actionX, centerY + style.px(3));
        dc.line(actionX, centerY + style.px(3),
                actionX + style.px(6), centerY - style.px(3));
    }
    return dropdown + style.px(cTabStrip::BUTTON);
}

cTabViewItem::cTabViewItem() :
    view(NULL),
    icon(NULL),
    busy(false)
{
}

cTabViewItem::cTabViewItem(const cString& titleValue, cWnd* viewValue,
                           cPixmap* iconValue, bool busyValue) :
    title(titleValue),
    view(viewValue),
    icon(iconValue),
    busy(busyValue)
{
}

cTabView::cTabView() :
    m_selected(0),
    m_layoutWidth(0),
    m_paintTop(0),
    m_actionVisible(false)
{
}

cTabView::~cTabView()
{
}

uint cTabView::addTab(const cString& title, cWnd* view, cPixmap* icon, bool busy)
{
    const bool wasEmpty = m_items.getSize() == 0;
    cancelStaleInteraction();
    m_items.append(cTabViewItem(title, view, icon, busy));
    if (wasEmpty)
    {
        m_selected = 0;
        onActiveViewChanged(NULL, view);
    }
    layout(m_layoutWidth, m_actionVisible);
    return m_items.getSize() - 1;
}

bool cTabView::removeTab(uint index)
{
    const uint size = m_items.getSize();
    if (index >= size) return false;
    cancelStaleInteraction();
    cWnd* const oldActive = getActiveView();
    m_items.remove(index);
    if (m_items.getSize() == 0) m_selected = 0;
    else if (index < m_selected) --m_selected;
    else if (index == m_selected && m_selected >= m_items.getSize())
        m_selected = m_items.getSize() - 1;
    cWnd* const newActive = getActiveView();
    if (oldActive != newActive) onActiveViewChanged(oldActive, newActive);
    layout(m_layoutWidth, m_actionVisible);
    return true;
}

bool cTabView::setTab(uint index, const cString& title, cPixmap* icon, bool busy)
{
    if (index >= m_items.getSize()) return false;
    m_items[index].title = title;
    m_items[index].icon = icon;
    m_items[index].busy = busy;
    return true;
}

bool cTabView::selectTab(uint index)
{
    if (index >= m_items.getSize()) return false;
    if (index == m_selected) return true;
    cancelStaleInteraction();
    cWnd* const previous = getActiveView();
    m_selected = index;
    onActiveViewChanged(previous, getActiveView());
    layout(m_layoutWidth, m_actionVisible);
    return true;
}

bool cTabView::moveTab(uint from, uint to)
{
    const uint size = m_items.getSize();
    if (from >= size || to >= size) return false;
    if (from == to) return true;
    cancelStaleInteraction();
    const cTabViewItem item = m_items[from];
    m_items.remove(from);
    m_items.insert(to, item);
    if (m_selected == from) m_selected = to;
    else if (from < m_selected && to >= m_selected) --m_selected;
    else if (from > m_selected && to <= m_selected) ++m_selected;
    layout(m_layoutWidth, m_actionVisible);
    return true;
}

uint cTabView::getCount() const { return m_items.getSize(); }
uint cTabView::getSelected() const { return m_selected; }

cWnd* cTabView::getActiveView() const
{
    return m_items.getSize() && m_selected < m_items.getSize() ?
           m_items[m_selected].view : NULL;
}

const cTabViewItem& cTabView::getTab(uint index) const
{
    return m_items[index];
}

uint cTabView::getItemCount() const
{
    return m_items.getSize();
}

bool cTabView::getPaintItem(uint index, cTabStrip::cPaintItem& item) const
{
    if (index >= m_items.getSize()) return false;
    const cTabViewItem& tab = m_items[index];
    item.title = tab.title;
    item.busy = tab.busy;
    item.hasIcon = !tab.busy && tab.icon != NULL;
    return true;
}

void cTabView::paintIcon(cDC& dc, uint index, bool, gint x, gint y, gint size) const
{
    if (index >= m_items.getSize() || m_items[index].icon == NULL) return;
    dc.draw(cRect(x, y, x + size, y + size), *m_items[index].icon);
}

void cTabView::cancelStaleInteraction()
{
    m_strip.cancel();
    cTabStrip::cRequest ignored;
    while (m_strip.takeRequest(ignored)) {}
}

cTabStrip& cTabView::layout(int width, bool actionVisible)
{
    m_layoutWidth = width;
    m_actionVisible = actionVisible;
    m_strip.setLayout(width, m_items.getSize(), m_selected, m_strip.first,
                      actionVisible, !m_strip.isDragging());
    return m_strip;
}

cTabStrip& cTabView::strip() { return m_strip; }
const cTabStrip& cTabView::strip() const { return m_strip; }

void cTabView::paint(cDC& dc, const cModernStyle& style, gint top)
{
    m_paintTop = top;
    m_strip.paint(dc, style, *this, m_selected, top);
}

void cTabView::onActiveViewChanged(cWnd*, cWnd*)
{
}

void cTabView::pointerDown(int x, int y) { m_strip.pointerDown(x, y - m_paintTop); }
void cTabView::pointerMove(int x, int y) { m_strip.pointerMove(x, y - m_paintTop); }
void cTabView::pointerUp(int x, int y) { m_strip.pointerUp(x, y - m_paintTop); }
bool cTabView::scrollEdge() { return m_strip.scrollEdge(); }
void cTabView::cancel() { m_strip.cancel(); }
bool cTabView::keyDown(uint32 key, bool shift) { return m_strip.keyDown(key, shift); }
bool cTabView::takeRequest(cTabStrip::cRequest& request) { return m_strip.takeRequest(request); }
