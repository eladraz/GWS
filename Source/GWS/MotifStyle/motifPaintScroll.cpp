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

/*
 * motifPaintScroll.cpp
 *
 * The Motif scroll bar painter: layout of the arrows, track, thumb and page parts,
 * the paint, the hit test and the thumb to position conversion. A horizontal bar is laid out as a vertical one on the transposed rectangle
 * and the rectangles are transposed back, so both orientations share one code path.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/MotifStyle/motifPaintInternal.h"

namespace {

cRasterRect transposeRect(const cRasterRect& r)
{
    return cRasterRect(r.top, r.left, r.bottom, r.right);
}

cRasterRect orientRect(bool vertical, const cRasterRect& r)
{
    return vertical ? r : transposeRect(r);
}

// The number of positions the thumb can move over: maxScroll
// (64 bit: the range of a SCROLLINFO may span the whole int32 range)
int64 maxScrollOf(const cMotifScrollInfo& info, int32 page)
{
    int64 span = (int64)info.maxPos - info.minPos;
    return (page > 0) ? (span + 1 - page) : span;
}

// Thumb length along the track: proportional to the page, at least scrollMinThumb; a fixed
// scrollArrow length without a page; never longer than the track.
int32 thumbLengthOf(const cMotifMetrics& metrics, int32 page, int64 range, int32 trackLen)
{
    int32 thumbLen = metrics.scrollArrow;
    if (page > 0)
    {
        thumbLen = (int32)(((int64)trackLen * page) / range);   // range > page > 0
        if (thumbLen < metrics.scrollMinThumb)
            thumbLen = metrics.scrollMinThumb;
    }
    if (thumbLen > trackLen)
        thumbLen = trackLen;
    return thumbLen;
}

// One arrow button with its arrow (pressed: select fill and sunken, arrow moved by (1,1);
// disabled: the etched arrow, never pressed)
void paintScrollArrowButton(const cMotifPainter& painter, cSkinDC& dc, const cRasterRect& rect,
                            eMotifArrow dir, bool pressed, bool disabled)
{
    cMotifInk ink(painter.palette());
    pressed = pressed && !disabled;
    dc.fillRect(rect, pressed ? ink.sel : ink.base);
    painter.paintBevel(dc, rect, 2, !pressed);
    int32 size = 4;
    if (disabled)
    {
        cRasterRect shadow = rect;
        shadow.offset(1, 1);
        painter.paintArrow(dc, shadow, dir, size, ink.ts);
        painter.paintArrow(dc, rect, dir, size, ink.bs);
    }
    else
    {
        cRasterRect arrow = rect;
        if (pressed)
            arrow.offset(1, 1);
        painter.paintArrow(dc, arrow, dir, size, ink.fg);
    }
}

} // namespace

void cMotifPainter::layoutScrollBar(const cRasterRect& rect, const cMotifScrollInfo& info,
                                    cMotifScrollLayout& layout) const
{
    // The vertical frame of the bar
    cRasterRect r = orientRect(info.vertical, rect);
    int32 a = m_metrics.scrollArrow;
    int32 len = r.height();
    cRasterRect lo, hi, track;
    if (len < 2 * a)
    {
        int32 a1 = len / 2;
        int32 a2 = len - a1;
        lo = cRasterRect(r.left, r.top, r.right, r.top + a1);
        hi = cRasterRect(r.left, r.bottom - a2, r.right, r.bottom);
        track = cRasterRect(r.left, r.top + a1, r.right, r.bottom - a2);
    }
    else
    {
        lo = cRasterRect(r.left, r.top, r.right, r.top + a);
        hi = cRasterRect(r.left, r.bottom - a, r.right, r.bottom);
        track = cRasterRect(r.left, r.top + a, r.right, r.bottom - a);
    }

    int32 trackLen = track.height();
    int64 range = (int64)info.maxPos - info.minPos + 1;
    bool hasThumb = !info.disabled && (trackLen > 0) && (range > 0) && (range > info.page);
    cRasterRect thumb, pageLo = track, pageHi;
    if (hasThumb)
    {
        int32 thumbLen = thumbLengthOf(m_metrics, info.page, range, trackLen);
        int64 maxScroll = maxScrollOf(info, info.page);
        int64 p = info.pos;
        if (p < info.minPos)
            p = info.minPos;
        if (p > (int64)info.minPos + maxScroll)
            p = (int64)info.minPos + maxScroll;
        int32 off = 0;
        if (maxScroll > 0)
            off = (int32)(((p - info.minPos) * (trackLen - thumbLen) + maxScroll / 2) / maxScroll);
        thumb = cRasterRect(r.left, track.top + off, r.right, track.top + off + thumbLen);
        pageLo = cRasterRect(r.left, track.top, r.right, thumb.top);
        pageHi = cRasterRect(r.left, thumb.bottom, r.right, track.bottom);
    }

    layout.lineLo = orientRect(info.vertical, lo);
    layout.lineHi = orientRect(info.vertical, hi);
    layout.track = orientRect(info.vertical, track);
    layout.thumb = orientRect(info.vertical, thumb);
    layout.pageLo = orientRect(info.vertical, pageLo);
    layout.pageHi = orientRect(info.vertical, pageHi);
}

eMotifScrollPart cMotifScrollLayout::hitTest(int32 x, int32 y) const
{
    if (lineLo.contains(x, y))
        return MOTIF_SB_LINELO;
    if (lineHi.contains(x, y))
        return MOTIF_SB_LINEHI;
    if (thumb.contains(x, y))
        return MOTIF_SB_THUMB;
    if (pageLo.contains(x, y))
        return MOTIF_SB_PAGELO;
    if (pageHi.contains(x, y))
        return MOTIF_SB_PAGEHI;
    return MOTIF_SB_NONE;
}

void cMotifPainter::paintScrollBar(cSkinDC& dc, const cRasterRect& rect,
                                   const cMotifScrollInfo& info) const
{
    cMotifScrollLayout layout;
    layoutScrollBar(rect, info, layout);
    cMotifInk ink(m_palette);
    bool vertical = info.vertical;

    // The trough, then the part of it that was clicked
    dc.fillRect(layout.track, m_palette.trough());
    if (info.pressed == MOTIF_SB_PAGELO)
        dc.fillRect(layout.pageLo, m_palette.troughPressed());
    else if (info.pressed == MOTIF_SB_PAGEHI)
        dc.fillRect(layout.pageHi, m_palette.troughPressed());

    // The thumb
    if (!layout.thumb.isEmpty())
    {
        dc.fillRect(layout.thumb, (info.pressed == MOTIF_SB_THUMB) ? ink.sel : ink.base);
        paintBevel(dc, layout.thumb, 2, true);
    }

    // The arrow buttons
    paintScrollArrowButton(*this, dc, layout.lineLo, vertical ? MOTIF_ARROW_UP : MOTIF_ARROW_LEFT,
                           info.pressed == MOTIF_SB_LINELO, info.disabled || info.disableLo);
    paintScrollArrowButton(*this, dc, layout.lineHi, vertical ? MOTIF_ARROW_DOWN : MOTIF_ARROW_RIGHT,
                           info.pressed == MOTIF_SB_LINEHI, info.disabled || info.disableHi);
}

int32 cMotifPainter::scrollPosFromThumb(const cRasterRect& rect, const cMotifScrollInfo& info,
                                        int32 thumbEdge) const
{
    cMotifScrollLayout layout;
    layoutScrollBar(rect, info, layout);
    if (layout.thumb.isEmpty())
        return info.minPos;
    int32 trackStart = info.vertical ? layout.track.top : layout.track.left;
    int32 trackLen = info.vertical ? layout.track.height() : layout.track.width();
    int32 thumbLen = info.vertical ? layout.thumb.height() : layout.thumb.width();
    int64 maxScroll = maxScrollOf(info, info.page);
    int32 den = trackLen - thumbLen;
    int32 e = thumbEdge - trackStart;
    if (e < 0)
        e = 0;
    if (e > den)
        e = den;
    if (den == 0)
        return info.minPos;
    return (int32)((int64)info.minPos + ((int64)e * maxScroll + den / 2) / den);
}
