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

#ifndef GWS_STATUSBAR_H
#define GWS_STATUSBAR_H

/**
 * @file statusBar.h
 * @brief Reusable owner-drawn status, progress and toast controls.
 * @author Elad Raz <e@eladraz.com>
 */

#include "xStl/data/array.h"
#include "GWS/wnd.h"

/** @brief Owner-drawn status strip with weighted sections, temporary messages and progress. */
class cStatusBar : public cWnd
{
public:
    using cWnd::create;
    /** @brief One status section. A non-positive width shares the remaining space. */
    struct Section
    {
        cString text;
        gint width;
        bool rightAligned;

        Section() : width(0), rightAligned(false) {}
        Section(const cString& value, gint sectionWidth = 0, bool right = false) :
            text(value), width(sectionWidth), rightAligned(right) {}
    };

    cStatusBar();

    /** @brief Create as a child window using the current ModernStyle palette. */
    void create(const cDisplay& display, const cWnd* parent,
                const cRect& region, cWnd::WindowFlags flags =
                cWnd::GWS_WNDFLAGS_CHILD | cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                cWnd::GWS_WNDFLAGS_BACK_PAINT);

    /** @return Appended section index. Width zero makes it share spare width. */
    uint addSection(const cString& text, gint width = 0, bool rightAligned = false);
    void setSection(uint index, const cString& text);
    void setSectionWidth(uint index, gint width);
    void setSectionRightAligned(uint index, bool rightAligned);
    uint getSectionCount() const;

    /**
     * @brief Temporarily replace visible section text.
     * @param text Message to display.
     * @param durationMs Restore the section texts after this many milliseconds;
     *        zero leaves the message until clearTemporaryMessage() is called.
     */
    void showTemporaryMessage(const cString& text, guint durationMs = 3000);
    void clearTemporaryMessage();

    /** @brief Paint a compact styled hint into a borrowed device context. */
    static void paintHint(cDC& dc, const cRect& rect, const cString& text);

    /** @brief Show or hide the compact progress meter at the trailing edge. */
    void setProgressVisible(bool visible);
    /** @brief Set determinate progress in the inclusive range 0..100. */
    void setProgress(guint percent);
    /** @return Current determinate progress, in the range 0..100. */
    guint getProgress() const;
    virtual void onPaint(cDC& dc);
    virtual void onTimer(guint id);
    virtual void onSize(guint width, guint height);

private:
    void invalidateStatus();
    cArray<Section> m_sections;
    cString m_temporaryMessage;
    guint m_temporaryDuration;
    guint m_progress;
    bool m_hasTemporaryMessage;
    bool m_progressVisible;
};

/** @brief Determinate or continuously animated owner-drawn progress meter. */
class cProgressBar : public cWnd
{
public:
    using cWnd::create;
    cProgressBar();

    /** @brief Create a child progress control. */
    void create(const cDisplay& display, const cWnd* parent,
                const cRect& region, cWnd::WindowFlags flags =
                cWnd::GWS_WNDFLAGS_CHILD | cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                cWnd::GWS_WNDFLAGS_BACK_PAINT);
    /** @brief Set determinate progress, in the inclusive range 0..100. */
    void setProgress(guint percent);
    /** @return Determinate progress, in the range 0..100. */
    guint getProgress() const;
    /** @brief Enable an animated indeterminate marquee. */
    void setIndeterminate(bool indeterminate);
    bool isIndeterminate() const;
    /** @brief Paint a determinate or indeterminate meter into a borrowed DC. */
    static void paint(cDC& dc, const cRect& rect, guint percent,
                      bool indeterminate, guint phase);

    virtual void onPaint(cDC& dc);
    virtual void onTimer(guint id);
    virtual void onDestroy();

private:
    void updateAnimationTimer();
    guint m_progress;
    guint m_animationOffset;
    bool m_indeterminate;
    bool m_created;
};

/** @brief Brief owner-drawn notification with optional action and timed dismissal. */
class cToast : public cWnd
{
public:
    using cWnd::create;
    cToast();

    /** @brief Create a toast window; duration zero disables automatic dismissal. */
    void create(const cDisplay& display, const cWnd* parent,
                const cRect& region, const cString& message,
                const cString& actionLabel = cString(),
                guint durationMs = 4000);
    void setMessage(const cString& message);
    void setActionLabel(const cString& label);
    /** @brief Dismiss the toast, closing its native window. */
    void dismiss();
    /** @brief Paint a message bubble into a borrowed device context. */
    static void paintMessage(cDC& dc, const cRect& rect, const cString& message);

    /** @brief Override to handle an action-button activation. */
    virtual void onAction();
    virtual void onPaint(cDC& dc);
    virtual void onLButtonDown(uint32 flags, const cPoint& point);
    virtual void onLButtonUp(uint32 flags, const cPoint& point);
    virtual void onTimer(guint id);

private:
    cRect actionRect();
    cString m_message;
    cString m_actionLabel;
    guint m_duration;
    gint m_actionTextWidth;
    bool m_actionPressed;
};

#endif // GWS_STATUSBAR_H
