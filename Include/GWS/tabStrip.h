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

#ifndef GWS_TAB_STRIP_H
#define GWS_TAB_STRIP_H

/**
 * @file tabStrip.h
 * @brief Geometry, interaction and view association for owner-drawn tabs.
 * @author Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/array.h"
#include "xStl/data/string.h"
#include "GWS/keycode.h"
#include "GWS/pixmap.h"
#include "GWS/wnd.h"
#include "GWS/ModernStyle/style.h"

/**
 * @brief Geometry and interaction state for a horizontal tab row.
 * @details Geometry retains the public fields and four-argument constructor
 *    used by Chevron's tab-row implementation. The optional action occupies
 *    the former menu-button position but has no browser-specific behavior.
 */
class cTabStrip
{
public:
    /** @brief Pointer hit target within the tab strip. */
    enum Action
    {
        NONE,
        SELECT,
        CLOSE,
        NEW_TAB,
        PREVIOUS,
        NEXT,
        ACTION_BUTTON,
        DROPDOWN = ACTION_BUTTON
    };

    /** @brief A hit target and its associated tab index, if any. */
    struct cHit
    {
        Action action;
        uint index;
    };

    /** @brief Fixed geometry units retained from Chevron's existing layout. */
    enum Dimensions
    {
        ARROW = 24,
        BUTTON = 32
    };

    /** @brief Requests emitted for the owner to apply to its tab model. */
    enum RequestType
    {
        REQUEST_NONE,
        REQUEST_SELECT,
        REQUEST_CLOSE,
        REQUEST_NEW_TAB,
        REQUEST_MOVE,
        REQUEST_DETACH,
        REQUEST_ACTION,
        REQUEST_CANCELLED
    };

    /** @brief One pending interaction request. */
    struct cRequest
    {
        RequestType type;
        uint index;
        uint from;
        uint to;
        uint actionId;
    };

    /** @brief Visible item's text and state supplied by a borrowed model. */
    struct cPaintItem
    {
        cString title;
        bool busy;
        bool hasIcon;
    };

    /** @brief Borrowed tab data and lazy icon drawing used by the shared painter. */
    class cItemSource
    {
    public:
        virtual ~cItemSource() {}
        virtual uint getItemCount() const = 0;
        virtual bool getPaintItem(uint index, cPaintItem& item) const = 0;
        virtual void paintIcon(cDC& dc, uint index, bool active,
                               gint x, gint y, gint size) const = 0;
    };

    /**
     * @brief Calculate a visible range for the tab row.
     * @param width Client width in pixels.
     * @param total Number of tabs.
     * @param current Selected tab, or zero when there are no tabs.
     * @param start Previously visible first tab.
     * @param actionVisible Reserve the optional generic action button.
     */
    cTabStrip(int width = 0, uint total = 0, uint current = 0,
              uint start = 0, bool actionVisible = true);

    /** @brief Recalculate geometry, optionally reserving the generic action. */
    void setLayout(int width, uint total, uint current, uint start,
                   bool actionVisible = true, bool keepCurrentVisible = true);

    /** @brief Locate a visible tab's leading edge. */
    int x(uint index) const;

    /** @brief Find a target in the first row; clicks in other rows are ignored. */
    cHit hit(int px, int py) const;

    /** @brief Map a dragged tab center to the nearest visible tab index. */
    uint destination(int center) const;

    /** @brief Set the opaque value included in a generic action request. */
    void setActionId(uint actionId);

    /** @brief Update pointer hover and begin a captured left-button gesture. */
    void pointerDown(int px, int py);

    /** @brief Update hover or the current captured drag position. */
    void pointerMove(int px, int py);

    /** @brief Finish the current gesture and emit its request, if any. */
    void pointerUp(int px, int py);

    /** @brief Scroll one tab at an edge during captured drag; call periodically. */
    bool scrollEdge();

    /** @brief Cancel capture and restore drag state without issuing a move. */
    void cancel();

    /** @brief Handle navigation, activation, close, add and Escape key requests. */
    bool keyDown(uint32 key, bool shift = false);

    /** @brief Consume the pending request, returning false when none is pending. */
    bool takeRequest(cRequest& request);

    /** @return True while the pointer gesture owns capture. */
    bool isCaptured() const;

    /** @return True once the drag threshold has been crossed. */
    bool isDragging() const;

    /** @return Current hover target. */
    cHit getHover() const;

    /** @return Source tab of the captured drag, or the invalid-index sentinel. */
    uint getDraggedIndex() const;

    /** @return Original source index for cancellation and request bookkeeping. */
    uint getDragOrigin() const;

    /** @return Current proposed drag destination. */
    uint getDragDestination() const;

    /** @return Left edge of the captured tab at its current pointer position. */
    int getDragX() const;

    /** @brief Record a caller-applied live reorder without changing drag origin. */
    void recordDragMove(uint newIndex, uint selected);

    /** @return Current pointer coordinates. */
    int getPointerX() const;
    int getPointerY() const;

    /** @brief Paint visible items from a borrowed source; icons are requested lazily. */
    gint paint(cDC& dc, const cModernStyle& style, const cItemSource& items,
               uint selected, gint top = 0, uint phase = 0) const;

    uint count;       ///< Number of tabs.
    int clientWidth;  ///< Width used to reject clipped hit targets.
    uint first;       ///< First visible tab.
    uint visible;     ///< Number of visible adjacent tabs.
    int left;         ///< Left edge of the first visible tab.
    int end;          ///< First pixel after the visible tabs.
    int slot;         ///< Width of one tab slot.
    int add;          ///< Left edge of the new-tab button.
    int dropdown;     ///< Left edge of the optional generic action button.
    int arrows;       ///< Reserved width at each end when overflow controls fit.
    bool overflow;    ///< True when not all tabs fit.

private:
    void request(RequestType type, uint index = 0, uint from = 0, uint to = 0);
    void updateHover(int px, int py);

    bool m_actionVisible;
    bool m_captured;
    bool m_dragging;
    bool m_hasRequest;
    cHit m_hover;
    cHit m_pressed;
    cRequest m_request;
    uint m_actionId;
    uint m_origin;
    uint m_dragIndex;
    uint m_dragDestination;
    uint m_edgeTicks;
    int m_downX;
    int m_downY;
    int m_pointerX;
    int m_pointerY;
    int m_offset;
    uint m_currentIndex;
};

/** @brief Title, optional pixmap, busy state and non-owned child view. */
struct cTabViewItem
{
    cTabViewItem();
    cTabViewItem(const cString& title, cWnd* view = NULL,
                 cPixmap* icon = NULL, bool busy = false);

    cString title; ///< Display title.
    cWnd* view;     ///< Non-owned child view associated with this tab.
    cPixmap* icon;  ///< Non-owned optional tab icon.
    bool busy;      ///< Draw a busy indicator instead of the icon.
};

/**
 * @brief Owner-drawn tab collection and non-owning child-view association.
 * @details A container owns the view windows. Override onActiveViewChanged to
 *    show/hide pages using its own window policy; GWS itself does not define a
 *    portable child-window visibility operation.
 */
class cTabView : public cTabStrip::cItemSource
{
public:
    cTabView();
    virtual ~cTabView();

    /** @brief Add a tab and its optional child view. Returns its new index. */
    uint addTab(const cString& title, cWnd* view = NULL,
                cPixmap* icon = NULL, bool busy = false);

    /** @brief Remove an item; returns false for an invalid index. */
    bool removeTab(uint index);

    /** @brief Change tab title, icon and busy indicator. */
    bool setTab(uint index, const cString& title, cPixmap* icon, bool busy);

    /** @brief Change the selected tab and notify the child-view hook. */
    bool selectTab(uint index);

    /** @brief Move an item to a new index, keeping the selected item attached. */
    bool moveTab(uint from, uint to);

    /** @brief Return item count, current selection and active child. */
    uint getCount() const;
    uint getSelected() const;
    cWnd* getActiveView() const;
    const cTabViewItem& getTab(uint index) const;
    virtual uint getItemCount() const;
    virtual bool getPaintItem(uint index, cTabStrip::cPaintItem& item) const;
    virtual void paintIcon(cDC& dc, uint index, bool active,
                           gint x, gint y, gint size) const;

    /** @brief Calculate strip geometry for the current model. */
    cTabStrip& layout(int width, bool actionVisible = false);
    cTabStrip& strip();
    const cTabStrip& strip() const;

    /** @brief Paint the row, including tab icons, busy state and controls. */
    void paint(cDC& dc, const cModernStyle& style, gint top = 0);

    /** @brief Called after a selected child view changes; neither view is owned. */
    virtual void onActiveViewChanged(cWnd* previous, cWnd* current);

    /** @brief Forward pointer, keyboard, edge-scroll and cancellation to strip. */
    void pointerDown(int x, int y);
    void pointerMove(int x, int y);
    void pointerUp(int x, int y);
    bool scrollEdge();
    void cancel();
    bool keyDown(uint32 key, bool shift = false);
    bool takeRequest(cTabStrip::cRequest& request);

private:
    void cancelStaleInteraction();

    cArray<cTabViewItem> m_items;
    cTabStrip m_strip;
    uint m_selected;
    int m_layoutWidth;
    gint m_paintTop;
    bool m_actionVisible;
};

#endif // GWS_TAB_STRIP_H
