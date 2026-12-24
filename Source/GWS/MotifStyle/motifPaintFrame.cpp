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
#include "xStl/types.h"
#include "GWS/skinDC.h"
#include "GWS/skinFrame.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/MotifStyle/motifPaintInternal.h"

/*
 * motifPaintFrame.cpp
 *
 * The Motif look of the DrawFrameControl parts: the push
 * face, the check box and the radio button. The tick and the bar of a check box are
 * masters (9 x 9 bit tables); the diamond of a radio button is the same rule as the Motif radio painter. Every loop is bounded by the clip bounds (the square's pixels are visited only inside them).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The tick of a check box, 9 x 9 (bit u of row v): the seven pixels of the tick and each
// of them plus (u, v + 1), fourteen in all.
const cSkinGlyphMaster MOTIF_CHECK_TICK = { 9, { 0x000, 0x080, 0x0C0, 0x062, 0x036, 0x01C, 0x008, 0x000,
                                                 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000 } };
// The bar of an indeterminate check box, u in [1, 8), v in [3, 5)
const cSkinGlyphMaster MOTIF_CHECK_BAR = { 9, { 0x000, 0x000, 0x000, 0x0FE, 0x0FE, 0x000, 0x000, 0x000,
                                                 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000 } };

// Bit u of rows[v] is the pixel (u, v) of a master
void motifSetRect(cSkinGlyphMaster& master, int32 l, int32 t, int32 r, int32 b)
{
    for (int32 v = t; v < b; v++)
        for (int32 u = l; u < r; u++)
            master.rows[v] |= (uint16)(1u << u);
}

// The Motif caption glyphs as size-16 masters
bool motifCaptionMaster(uint32 sub, cSkinGlyphMaster& master)
{
    master.size = 16;
    for (int32 v = 0; v < 16; v++)
        master.rows[v] = 0;
    switch (sub)
    {
    case SKIN_DFCS_CAPTIONCLOSE:
        for (int32 i = 0; i < 8; i++)
        {
            motifSetRect(master, 4 + i, 4 + i, 6 + i, 5 + i);
            motifSetRect(master, 11 - i, 4 + i, 13 - i, 5 + i);
        }
        return true;
    case SKIN_DFCS_CAPTIONMIN:
        motifSetRect(master, 6, 6, 10, 10);
        return true;
    case SKIN_DFCS_CAPTIONMAX:
        motifSetRect(master, 3, 3, 13, 5);     // the two filled top rows
        motifSetRect(master, 3, 5, 4, 13);     // the left edge
        motifSetRect(master, 12, 5, 13, 13);   // the right edge
        motifSetRect(master, 3, 12, 13, 13);   // the bottom edge
        return true;
    case SKIN_DFCS_CAPTIONRESTORE:
        // the back window [5,13) x [3,11) (top 2 rows filled), minus the front window's area, plus the
        // front window [3,11) x [5,13) (top 2 rows filled)
        for (int32 v = 3; v < 11; v++)
            for (int32 u = 5; u < 13; u++)
            {
                bool back = (u == 5) || (u == 12) || (v == 3) || (v == 4) || (v == 10);
                bool inFront = (u >= 3) && (u < 11) && (v >= 5) && (v < 13);
                if (back && !inFront)
                    master.rows[v] |= (uint16)(1u << u);
            }
        for (int32 v = 5; v < 13; v++)
            for (int32 u = 3; u < 11; u++)
            {
                bool front = (u == 3) || (u == 10) || (v == 5) || (v == 6) || (v == 12);
                if (front)
                    master.rows[v] |= (uint16)(1u << u);
            }
        return true;
    case SKIN_DFCS_CAPTIONHELP:
        {
            // the Win95 HELP glyph (14 x 14, rows 2..10) moved by (+1,+1)
            static const uint16 help[14] = { 0, 0, 0x1E0, 0x330, 0x300, 0x180, 0xC0, 0xC0, 0, 0xC0, 0xC0, 0, 0, 0 };
            for (int32 v = 0; v < 14; v++)
                master.rows[v + 1] = (uint16)(help[v] << 1);
        }
        return true;
    }
    return false;
}

} // namespace

bool cMotifPainter::frameGlyph(uint32 type, uint32 sub, int32 side, cSkinGlyphMaster& master) const
{
    (void)side;
    if (type == SKIN_DFC_CAPTION)
        return motifCaptionMaster(sub, master);
    if (type == SKIN_DFC_MENU)
    {
        if (sub == SKIN_DFCS_MENUCHECK)
        {
            master = MOTIF_CHECK_TICK;
            return true;
        }
        if (sub == SKIN_DFCS_MENUBULLET)
        {
            // |u - 2| + |v - 2| <= 2 in 5 x 5
            master.size = 5;
            static const uint16 bullet[5] = { 0x04, 0x0E, 0x1F, 0x0E, 0x04 };
            for (int32 v = 0; v < 5; v++)
                master.rows[v] = bullet[v];
            return true;
        }
    }
    return false;
}

void cMotifPainter::frameSizeGrip(cSkinDC& dc, const cRasterRect& rect, bool right) const
{
    cMotifInk ink(m_palette);
    dc.fillRect(rect, ink.base);
    int32 m = rect.width() < rect.height() ? rect.width() : rect.height();
    if (m < 1)
        return;
    // the m x m square in the bottom-right corner (bottom-left when right)
    cRasterRect sq = right ? cRasterRect(rect.left, rect.bottom - m, rect.left + m, rect.bottom)
                           : cRasterRect(rect.right - m, rect.bottom - m, rect.right, rect.bottom);
    cRasterRect vis = sq;
    if (!vis.intersect(skinClipBounds(dc)))
        return;
    for (int32 y = vis.top; y < vis.bottom; y++)
        for (int32 x = vis.left; x < vis.right; x++)
        {
            int32 d = right ? (x - sq.left) + (sq.bottom - 1 - y) : (sq.right - 1 - x) + (sq.bottom - 1 - y);
            if (d < 2 || d > m - 4)
                continue;
            if (d % 4 == 2)
                dc.setPixel(x, y, ink.bs);
            else if (d % 4 == 3)
                dc.setPixel(x, y, ink.ts);
        }
}

void cMotifPainter::frameFace(cSkinDC& dc, const cRasterRect& rect, uint32 state, bool scroll) const
{
    cMotifInk ink(m_palette);
    bool pushed = (state & SKIN_DFCS_PUSHED) != 0;
    bool checked = (state & SKIN_DFCS_CHECKED) != 0;
    // raised unless pushed or (checked and a push face)
    dc.fillRect(rect, ink.base);
    paintBevel(dc, rect, 2, !(pushed || (checked && !scroll)));
    cRasterRect inside = motifInflate(rect, 2);
    if (checked && !scroll)
        skinChecker(dc, inside, ink.ts, ink.base);
    else if (pushed)
        dc.fillRect(inside, ink.sel);
    else
        dc.fillRect(inside, ink.base);
}

void cMotifPainter::frameCheck(cSkinDC& dc, const cRasterRect& square, uint32 state) const
{
    cMotifInk ink(m_palette);
    uint32 sub = state & 0xFF;
    bool on = (state & SKIN_DFCS_CHECKED) != 0;
    bool down = (state & SKIN_DFCS_PUSHED) != 0;
    bool disabled = (state & SKIN_DFCS_INACTIVE) != 0;
    bool pressed = on || down;
    dc.fillRect(square, (pressed && !disabled) ? ink.sel : ink.base);
    if (state & SKIN_DFCS_FLAT)
        drawEdge(dc, square, SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER, SKIN_BF_RECT | SKIN_BF_FLAT, NULL);
    else if (state & SKIN_DFCS_MONO)
        drawEdge(dc, square, SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER, SKIN_BF_RECT | SKIN_BF_MONO, NULL);
    else
        paintBevel(dc, square, 2, !pressed);

    // The interior: n = m - 4 pixels at (+2, +2), the master scaled to n
    int32 n = square.width() - 4;
    cRasterRect inside = motifInflate(square, 2);
    if (on && sub == SKIN_DFCS_BUTTONCHECK)
        skinPaintMaster(dc, MOTIF_CHECK_TICK, inside.left, inside.top, n, disabled ? ink.bs : ink.fg);
    else if (on && sub == SKIN_DFCS_BUTTON3STATE)
        skinPaintMaster(dc, MOTIF_CHECK_BAR, inside.left, inside.top, n, ink.bs);
}

void cMotifPainter::frameRadio(cSkinDC& dc, const cRasterRect& square, uint32 state) const
{
    cMotifInk ink(m_palette);
    int32 m = square.width();
    if (m < 1)
        return;
    int32 rd = (m - 1) / 2;   // the radius of the diamond, in square coordinates
    bool on = (state & SKIN_DFCS_CHECKED) != 0;
    bool down = (state & SKIN_DFCS_PUSHED) != 0;
    bool disabled = (state & SKIN_DFCS_INACTIVE) != 0;
    bool pressed = on || down;
    bool raised = !pressed;
    bool mask = (state & 0xFF) == SKIN_DFCS_BUTTONRADIOMASK;
    bool flat = (state & SKIN_DFCS_FLAT) != 0, mono = (state & SKIN_DFCS_MONO) != 0;
    uint32 fill = (pressed && !disabled) ? ink.sel : ink.base;

    // The visible part of the square: the pixels outside the clip bounds are never visited
    cRasterRect box = square;
    if (!box.intersect(skinClipBounds(dc)))
        return;
    for (int32 y = box.top; y < box.bottom; y++)
        for (int32 x = box.left; x < box.right; x++)
        {
            int32 dx = (x - square.left) - rd, dy = (y - square.top) - rd;
            int32 d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            if (mask)
            {
                dc.setPixel(x, y, d <= rd ? 0x000000 : 0xFFFFFF);
                continue;
            }
            if (d > rd)
                continue;
            if (d <= rd - 2)
            {
                uint32 rgb = fill;
                if (on && d <= rd / 3)
                    rgb = disabled ? ink.bs : ink.fg;
                dc.setPixel(x, y, rgb);
            }
            else if (flat)
                dc.setPixel(x, y, d == rd ? ink.bs : ink.base);
            else if (mono)
                dc.setPixel(x, y, d == rd ? m_palette.getSysColor(6) : m_palette.getSysColor(5));
            else
            {
                bool light = (dy < 0) || (dy == 0 && dx < 0);
                dc.setPixel(x, y, (light == raised) ? ink.ts : ink.bs);
            }
        }
}
