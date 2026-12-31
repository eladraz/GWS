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
 * @file toolBar.h
 * @brief Reusable owner-drawn toolbar, icon button and delayed tooltip.
 * @author Elad Raz <e@eladraz.com>
 */

#ifndef GWS_TOOLBAR_H
#define GWS_TOOLBAR_H

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "GWS/wnd.h"
#include "GWS/ModernStyle/style.h"

/** @brief Built-in symbols that can be painted by cToolBar and cIconButton. */
enum cToolBarGlyph
{
    GWS_TOOLBAR_GLYPH_NONE = 0,
    GWS_TOOLBAR_GLYPH_BACK,
    GWS_TOOLBAR_GLYPH_FORWARD,
    GWS_TOOLBAR_GLYPH_RELOAD,
    GWS_TOOLBAR_GLYPH_STOP,
    GWS_TOOLBAR_GLYPH_HOME,
    GWS_TOOLBAR_GLYPH_DOWNLOAD,
    GWS_TOOLBAR_GLYPH_MENU,
    GWS_TOOLBAR_GLYPH_OVERFLOW
};

/** @brief Renderer for an application-supplied vector icon. */
typedef void (*cToolBarIconPainter)(cDC& dc, const cRect& bounds,
                                    cColor color, void* context);

/** @brief Command callback shared by toolbar actions and icon buttons. */
typedef void (*cToolBarCommand)(void* context, uint32 commandId);

/** @brief Paint a built-in toolbar symbol into a device-independent rectangle. */
void cToolBarPaintGlyph(cDC& dc, const cRect& bounds, cToolBarGlyph glyph,
                        cColor color);

/**
 * @brief Delayed, owner-painted tooltip state.
 * @details Attach this helper to the window whose timer and paint callbacks
 *          will drive it. Bounds are client coordinates and are used to clamp
 *          the complete tooltip into the available area.
 */
class cToolTip
{
public:
    /** @brief Initialize a hidden tooltip with the standard display delay. */
    cToolTip();

    /** @brief Cancel any pending or visible tooltip. */
    void cancel();

    /**
     * @brief Start a delayed tooltip at an anchor point.
     * @param host Window that supplies onTimer() and onPaint().
     * @param text Tooltip contents; empty text cancels the tooltip.
     * @param anchorX Horizontal anchor in host-client coordinates.
     * @param anchorY Vertical anchor in host-client coordinates.
     * @param left,top,right,bottom Available client bounds, right/bottom exclusive.
     * @param delayMs Delay before showing, in milliseconds.
     */
    void schedule(cWnd& host, const cString& text, gint anchorX, gint anchorY,
                  gint left, gint top, gint right, gint bottom,
                  guint delayMs = 600);

    /** @brief Consume the tooltip timer; return true when the id was handled. */
    bool onTimer(guint id);

    /** @brief Paint the visible tooltip after the owner has painted its content. */
    void paint(cDC& dc, const cModernStyle& style = cModernStyle::current()) const;

    /** @return True once the delay has elapsed and the tooltip is visible. */
    bool isVisible() const;

    /** @brief Timer id used by this helper; owners should pass it to onTimer(). */
    static guint timerId();

private:
    cWnd* m_host;
    cString m_text;
    gint m_anchorX, m_anchorY;
    gint m_left, m_top, m_right, m_bottom;
    guint m_delay;
    bool m_visible;
    bool m_pending;
};

/**
 * @brief Standalone owner-drawn icon button with hover, press and focus states.
 */
class cIconButton : public cWnd
{
public:
    /** @brief Construct a disabled-free button with no icon or callback. */
    cIconButton();

    /** @brief Set the built-in glyph and accessible/tooltip label. */
    void setGlyph(cToolBarGlyph glyph, const cString& label = cString(""));

    /** @brief Set an application-owned icon renderer and its context. */
    void setCustomIcon(cToolBarIconPainter painter, void* context,
                       const cString& label = cString(""));

    /** @brief Set callback information used after a successful click. */
    void setCommand(uint32 commandId, cToolBarCommand command, void* context = NULL);

    /** @brief Enable or disable the button. Disabled buttons ignore input. */
    void setEnabled(bool enabled);

    /** @brief Assign tooltip text and its delay in milliseconds. */
    void setToolTip(const cString& text, guint delayMs = 600);

    /** @brief Return the current enabled state. */
    bool isEnabled() const;

    /** @brief Paint the button, icon, label and any delayed tooltip. */
    virtual void onPaint(cDC& dc);
    virtual void onMouseMove(uint32 flags, const cPoint& point);
    virtual void onLButtonDown(uint32 flags, const cPoint& point);
    virtual void onLButtonUp(uint32 flags, const cPoint& point);
    virtual void onEnter();
    virtual void onLeave();
    virtual void onFocusIn();
    virtual void onFocusOut();
    virtual void onTimer(guint id);
    virtual void onChar(uint32 flags, gchar character);

private:
    bool contains(const cPoint& point);
    void invoke();
    void invalidateIfCreated();

    cToolBarGlyph m_glyph;
    cToolBarIconPainter m_iconPainter;
    void* m_iconContext;
    cString m_label;
    cString m_toolTipText;
    cToolBarCommand m_command;
    void* m_commandContext;
    uint32 m_commandId;
    guint m_toolTipDelay;
    cToolTip m_toolTip;
    bool m_enabled, m_hover, m_pressed, m_focused;
};

/** @brief Placement of an action relative to the flexible toolbar field. */
enum cToolBarSide
{
    GWS_TOOLBAR_LEADING = 0,
    GWS_TOOLBAR_TRAILING = 1
};

/**
 * @brief Owner-drawn navigation row with action groups and an embedded field.
 * @details Actions can be appended at either end. The field expands to consume
 *          remaining width; low-priority actions are hidden first when the row
 *          is narrow and represented by an overflow button.
 */
class cToolBar : public cWnd
{
public:
    /** @brief Construct an empty toolbar with a 120 logical-pixel minimum field. */
    cToolBar();

    /**
     * @brief Append an icon action to the leading or trailing group.
     * @param id Stable application command id; zero is reserved for overflow.
     * @param glyph Built-in glyph (or NONE when using customIcon).
     * @param tip Tooltip text; also used as a default label when label is empty.
     * @param command Callback invoked on click or matching shortcut.
     * @param context Opaque application callback context.
     * @param side Leading actions are left of the field; trailing are right.
     * @param width Logical button width; zero selects the standard width.
     * @param priority Higher-priority actions remain visible longer on overflow.
     * @param label Optional visible label.
     * @return Index of the newly appended action.
     */
    uint addAction(uint32 id, cToolBarGlyph glyph, const cString& tip,
                   cToolBarCommand command, void* context = NULL,
                   cToolBarSide side = GWS_TOOLBAR_LEADING,
                   gint width = 0, gint priority = 0,
                   const cString& label = cString(""));

    /** @brief Add an action rendered by an application-supplied icon callback. */
    uint addCustomAction(uint32 id, cToolBarIconPainter painter, void* iconContext,
                         const cString& tip, cToolBarCommand command,
                         void* commandContext = NULL,
                         cToolBarSide side = GWS_TOOLBAR_LEADING,
                         gint width = 0, gint priority = 0,
                         const cString& label = cString(""));

    /** @brief Insert a visual separator at the requested side of the field. */
    void addSeparator(cToolBarSide side = GWS_TOOLBAR_LEADING);

    /** @brief Set the minimum flexible-field width in logical pixels. */
    void setFieldMinimum(gint logicalWidth);

    /** @brief Set a custom field painter; NULL leaves a plain styled field. */
    void setFieldPainter(cToolBarIconPainter painter, void* context = NULL);

    /** @brief Request focus styling for an embedded editor or address field. */
    void setFieldFocused(bool focused);

    /** @brief Configure the callback invoked when the overflow affordance is clicked. */
    void setOverflowCommand(cToolBarCommand command, void* context = NULL);

    /** @brief Configure an action keyboard shortcut and modifier mask. */
    void setShortcut(uint actionIndex, gchar key, uint32 modifiers);

    /** @brief Change enabled state by action index. */
    void setActionEnabled(uint actionIndex, bool enabled);

    /** @brief Determine whether an action is currently hidden by overflow. */
    bool isActionOverflowed(uint actionIndex);

    /** @return Current embedded-field rectangle in toolbar client coordinates. */
    cRect getFieldRect();

    /** @return Embedded-field rectangle laid out inside the supplied parent bounds. */
    cRect getFieldRect(const cRect& bounds);

    /**
     * @brief Paint the toolbar into an existing parent window's paint context.
     * @details This overload does not create/query a window or paint the toolbar's
     *          internal tooltip. The parent may supply its own tooltip helper.
     * @param dc Parent's borrowed paint context.
     * @param bounds Toolbar rectangle in parent-client coordinates.
     * @param hoverId Action command id to render hovered, or -1 for none; zero
     *                identifies the overflow affordance.
     */
    void paint(cDC& dc, const cRect& bounds, gint hoverId = -1);

    /**
     * @brief Return the action id under a parent-client point, or -1.
     * @details The overflow affordance returns zero. Disabled actions and
     *          separators are not commands.
     */
    gint commandAt(const cRect& bounds, const cPoint& point);

    /** @brief Return tooltip text for a configured action id, or an empty string. */
    cString toolTipForCommand(uint32 commandId) const;

    /** @brief Owner-drawn painting and mouse, keyboard, focus and timer handling. */
    virtual void onPaint(cDC& dc);
    virtual void onMouseMove(uint32 flags, const cPoint& point);
    virtual void onLButtonDown(uint32 flags, const cPoint& point);
    virtual void onLButtonUp(uint32 flags, const cPoint& point);
    virtual void onEnter();
    virtual void onLeave();
    virtual void onFocusIn();
    virtual void onFocusOut();
    virtual void onTimer(guint id);
    virtual void onChar(uint32 flags, gchar character);
    virtual bool onShortcut(gchar key);

private:
    struct cAction
    {
        cAction();
        uint32 id;
        cToolBarGlyph glyph;
        cToolBarIconPainter painter;
        void* iconContext;
        cString label, tip;
        cToolBarCommand command;
        void* commandContext;
        gint width, priority;
        gchar shortcut;
        uint32 modifiers;
        cToolBarSide side;
        cRect bounds;
        bool separator, enabled, overflowed;
    };

    void layout();
    void layout(const cRect& bounds);
    void invalidateIfCreated();
    gint actionWidth(const cAction& action) const;
    gint hitTest(const cPoint& point) const;
    void activate(gint index);
    void updateToolTip(gint index);
    void paintAction(cDC& dc, const cAction& action, bool hovered,
                     bool pressed, bool focused) const;

    cArray<cAction> m_actions;
    cToolTip m_toolTip;
    cToolBarIconPainter m_fieldPainter;
    void* m_fieldContext;
    cToolBarCommand m_overflowCommand;
    void* m_overflowContext;
    cRect m_fieldBounds, m_overflowBounds;
    gint m_fieldMinimum;
    gint m_hovered, m_pressed, m_keyboardFocus;
    guint m_toolTipDelay;
    bool m_overflowVisible, m_hover, m_focused, m_fieldFocused;
};

#endif // GWS_TOOLBAR_H
