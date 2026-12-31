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

#ifndef GWS_SPLITVIEW_H
#define GWS_SPLITVIEW_H

/**
 * @file splitView.h
 * @brief Two-pane owner-drawn split view with pointer and keyboard resizing.
 * @author Elad Raz <e@eladraz.com>
 */

#include "GWS/wnd.h"

/** @brief Owner-drawn divider for two caller-owned child panes. */
class cSplitView : public cWnd
{
public:
    using cWnd::create;
    /** Vertical means side-by-side panes with a vertical divider. */
    enum Orientation
    {
        Vertical,
        Horizontal
    };

    cSplitView();

    /** @brief Create this container as a child window. */
    void create(const cDisplay& display, const cWnd* parent,
                const cRect& region, Orientation orientation = Vertical,
                cWnd::WindowFlags flags = cWnd::GWS_WNDFLAGS_CHILD |
                cWnd::GWS_WNDFLAGS_USEBACKGROUND | cWnd::GWS_WNDFLAGS_BACK_PAINT);

    /**
     * @brief Assign existing child windows as the two panes.
     * @details Panes are not owned; create them with this split view as parent.
     */
    void setPanes(cWnd* first, cWnd* second);
    cWnd* getFirstPane() const;
    cWnd* getSecondPane() const;

    /** @brief Set divider position as thousandths of the available axis. */
    void setRatio(uint ratioPermille);
    /** @return Divider position as thousandths of the available axis. */
    uint getRatio() const;
    /** @brief Set minimum first/second pane sizes in logical pixels. */
    void setMinimumSizes(guint first, guint second);
    /** @brief Set the divider thickness in logical pixels. */
    void setDividerSize(guint size);

    virtual void onPaint(cDC& dc);
    virtual void onSize(guint width, guint height);
    virtual void onMouseMove(uint32 flags, const cPoint& point);
    virtual void onLButtonDown(uint32 flags, const cPoint& point);
    virtual void onLButtonUp(uint32 flags, const cPoint& point);
    virtual void onChar(uint32 flags, gchar character);
    virtual void onFocusIn();
    virtual void onFocusOut();

private:
    gint axisLength();
    gint dividerThickness();
    gint dividerPosition();
    gint dividerStart();
    cRect dividerRect();
    void updatePanes();
    void setDividerPosition(gint position);

    cWnd* m_firstPane;
    cWnd* m_secondPane;
    Orientation m_orientation;
    guint m_ratio;
    guint m_minimumFirst;
    guint m_minimumSecond;
    guint m_dividerSize;
    gint m_dragOffset;
    bool m_dragging;
    bool m_hasFocus;
};

#endif // GWS_SPLITVIEW_H
