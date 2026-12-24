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
#include "GWS/Win95Style/win95Paint.h"
#include "GWS/Win95Style/win95PaintInternal.h"

/*
 * win95PaintFrame.cpp
 *
 * The Win95 look of the DrawFrameControl parts: the push face,
 * the scroll face, the check box and the radio button, in the Win95 ink (cWin95Ink). Every loop is bounded by the
 * clip bounds. At 13 pixels the check box and the radio button equal the indicators of paintCheck and paintRadio.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The disc of diameter D (square coordinates 0..D-1): (2x+1-D)^2 + (2y+1-D)^2 <= D^2
bool win95InDisc(int32 x, int32 y, int32 D)
{
    if (x < 0 || y < 0 || x >= D || y >= D)
        return false;
    int32 a = 2 * x + 1 - D, b = 2 * y + 1 - D;
    return a * a + b * b <= D * D;
}

// A disc pixel with a 4-neighbour outside the disc
bool win95DiscRing0(int32 x, int32 y, int32 D)
{
    return win95InDisc(x, y, D) &&
           (!win95InDisc(x - 1, y, D) || !win95InDisc(x + 1, y, D) || !win95InDisc(x, y - 1, D) || !win95InDisc(x, y + 1, D));
}

// A disc pixel outside ring 0 with a 4-neighbour outside the disc or in ring 0
bool win95DiscRing1(int32 x, int32 y, int32 D)
{
    if (!win95InDisc(x, y, D) || win95DiscRing0(x, y, D))
        return false;
    int32 nx[4] = { x - 1, x + 1, x, x };
    int32 ny[4] = { y, y, y - 1, y + 1 };
    for (int32 i = 0; i < 4; i++)
        if (!win95InDisc(nx[i], ny[i], D) || win95DiscRing0(nx[i], ny[i], D))
            return true;
    return false;
}

// The tick master: column c covers rows v0(c) .. v0(c) + 2 at u = c + 1
void win95TickMaster(cSkinGlyphMaster& master)
{
    static const int32 top[7] = { 3, 4, 5, 4, 3, 2, 1 };
    master.size = 9;
    for (int32 v = 0; v < 16; v++)
        master.rows[v] = 0;
    for (int32 c = 0; c < 7; c++)
        for (int32 v = top[c]; v < top[c] + 3; v++)
            master.rows[v] |= (uint16)(1u << (c + 1));
}

// Set / clear the pixels [l, r) x [t, b) of a master (bit u of rows[v])
void win95Fill(cSkinGlyphMaster& master, int32 l, int32 t, int32 r, int32 b)
{
    for (int32 v = t; v < b; v++)
        for (int32 u = l; u < r; u++)
            master.rows[v] |= (uint16)(1u << u);
}

void win95Clear(cSkinGlyphMaster& master, int32 l, int32 t, int32 r, int32 b)
{
    for (int32 v = t; v < b; v++)
        for (int32 u = l; u < r; u++)
            master.rows[v] &= (uint16)~(1u << u);
}

// The Win95 caption glyphs: size-14 masters of the 14 x 14 square, and the size-11
// CLOSE of the small caption
bool win95CaptionMaster(uint32 sub, int32 side, cSkinGlyphMaster& master)
{
    master.size = 14;
    for (int32 v = 0; v < 16; v++)
        master.rows[v] = 0;
    switch (sub)
    {
    case SKIN_DFCS_CAPTIONCLOSE:
        if (side == 11)
        {
            master.size = 11;
            for (int32 r = 0; r < 5; r++)
                master.rows[3 + r] |= (uint16)((1u << (2 + r)) | (1u << (3 + r)) | (1u << (6 - r)) | (1u << (7 - r)));
        }
        else
        {
            for (int32 r = 0; r < 7; r++)
                master.rows[3 + r] |= (uint16)((1u << (3 + r)) | (1u << (4 + r)) | (1u << (9 - r)) | (1u << (10 - r)));
        }
        return true;
    case SKIN_DFCS_CAPTIONMIN:
        win95Fill(master, 3, 9, 9, 11);
        return true;
    case SKIN_DFCS_CAPTIONMAX:
        win95Fill(master, 2, 2, 11, 4);      // rows 2, 3
        win95Fill(master, 2, 9, 11, 10);     // row 9
        win95Fill(master, 2, 4, 3, 9);       // column 2
        win95Fill(master, 10, 4, 11, 9);     // column 10
        return true;
    case SKIN_DFCS_CAPTIONRESTORE:
        // the back window (rows 2, 3, 7 over [4, 10); columns 4 and 9 over [4, 7)), minus the front
        // window's area [2, 8) x [5, 11), plus the front window (rows 5, 6, 10 over [2, 8); columns 2 and 7
        // over [7, 10))
        win95Fill(master, 4, 2, 10, 4);
        win95Fill(master, 4, 7, 10, 8);
        win95Fill(master, 4, 4, 5, 7);
        win95Fill(master, 9, 4, 10, 7);
        win95Clear(master, 2, 5, 8, 11);
        win95Fill(master, 2, 5, 8, 7);
        win95Fill(master, 2, 10, 8, 11);
        win95Fill(master, 2, 7, 3, 10);
        win95Fill(master, 7, 7, 8, 10);
        return true;
    case SKIN_DFCS_CAPTIONHELP:
        {
            static const uint16 help[14] = { 0, 0, 0x1E0, 0x330, 0x300, 0x180, 0xC0, 0xC0, 0, 0xC0, 0xC0, 0, 0, 0 };
            for (int32 v = 0; v < 14; v++)
                master.rows[v] = help[v];
        }
        return true;
    }
    return false;
}

} // namespace

bool cWin95Painter::frameGlyph(uint32 type, uint32 sub, int32 side, cSkinGlyphMaster& master) const
{
    if (type == SKIN_DFC_CAPTION)
        return win95CaptionMaster(sub, side, master);
    if (type == SKIN_DFC_MENU)
    {
        if (sub == SKIN_DFCS_MENUCHECK)
        {
            // The 7 x 7 check: column c covers rows kTick7[c] .. kTick7[c] + 2
            static const int32 tick7[7] = { 2, 3, 4, 3, 2, 1, 0 };
            master.size = 7;
            for (int32 v = 0; v < 16; v++)
                master.rows[v] = 0;
            for (int32 c = 0; c < 7; c++)
                for (int32 v = tick7[c]; v < tick7[c] + 3; v++)
                    master.rows[v] |= (uint16)(1u << c);
            return true;
        }
        if (sub == SKIN_DFCS_MENUBULLET)
        {
            // The disc of diameter 4
            static const uint16 disc[4] = { 0x6, 0xF, 0xF, 0x6 };
            master.size = 4;
            for (int32 v = 0; v < 16; v++)
                master.rows[v] = (v < 4) ? disc[v] : 0;
            return true;
        }
    }
    return false;
}

void cWin95Painter::frameSizeGrip(cSkinDC& dc, const cRasterRect& rect, bool right) const
{
    cWin95Ink ink(m_palette);
    dc.fillRect(rect, ink.face);
    int32 m = rect.width() < rect.height() ? rect.width() : rect.height();
    if (m < 1)
        return;
    cRasterRect sq = right ? cRasterRect(rect.left, rect.bottom - m, rect.left + m, rect.bottom)
                           : cRasterRect(rect.right - m, rect.bottom - m, rect.right, rect.bottom);
    cRasterRect vis = sq;
    if (!vis.intersect(skinClipBounds(dc)))
        return;
    for (int32 y = vis.top; y < vis.bottom; y++)
        for (int32 x = vis.left; x < vis.right; x++)
        {
            int32 d = right ? (x - sq.left) + (sq.bottom - 1 - y) : (sq.right - 1 - x) + (sq.bottom - 1 - y);
            if (d < 1 || d > m - 3)
                continue;
            if (d % 4 == 1 || d % 4 == 2)
                dc.setPixel(x, y, ink.shadow);
            else if (d % 4 == 3)
                dc.setPixel(x, y, ink.hilight);
        }
}

void cWin95Painter::frameFace(cSkinDC& dc, const cRasterRect& rect, uint32 state, bool scroll) const
{
    cWin95Ink ink(m_palette);
    bool pushed = (state & SKIN_DFCS_PUSHED) != 0;
    bool checked = (state & SKIN_DFCS_CHECKED) != 0;
    cRasterRect inside(rect.left + 2, rect.top + 2, rect.right - 2, rect.bottom - 2);
    if (!scroll)
    {
        // The push face: a soft edge, sunken when pushed or checked; the inside is the checker when checked
        drawEdge(dc, rect, (pushed || checked) ? SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER
                                               : SKIN_BDR_RAISEDOUTER | SKIN_BDR_RAISEDINNER,
                 SKIN_BF_RECT | SKIN_BF_SOFT, NULL);
        if (checked)
            skinChecker(dc, inside, ink.hilight, ink.face);
        else
            dc.fillRect(inside, ink.face);
        return;
    }
    // The scroll face: pushed is a face with a one-pixel shadow ring (CHECKED is ignored)
    if (pushed)
    {
        dc.fillRect(rect, ink.face);
        dc.hline(rect.left, rect.right, rect.top, ink.shadow);
        dc.hline(rect.left, rect.right, rect.bottom - 1, ink.shadow);
        dc.vline(rect.left, rect.top, rect.bottom - 1, ink.shadow);
        dc.vline(rect.right - 1, rect.top, rect.bottom - 1, ink.shadow);
        return;
    }
    drawEdge(dc, rect, SKIN_BDR_RAISEDOUTER | SKIN_BDR_RAISEDINNER, SKIN_BF_RECT, NULL);
    dc.fillRect(inside, ink.face);
}

void cWin95Painter::frameCheck(cSkinDC& dc, const cRasterRect& square, uint32 state) const
{
    cWin95Ink ink(m_palette);
    uint32 sub = state & 0xFF;
    bool on = (state & SKIN_DFCS_CHECKED) != 0;
    bool down = (state & SKIN_DFCS_PUSHED) != 0;
    bool disabled = (state & SKIN_DFCS_INACTIVE) != 0;
    bool indeterminate = (sub == SKIN_DFCS_BUTTON3STATE);

    if (state & SKIN_DFCS_FLAT)
        drawEdge(dc, square, SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER, SKIN_BF_RECT | SKIN_BF_FLAT, NULL);
    else if (state & SKIN_DFCS_MONO)
        drawEdge(dc, square, SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER, SKIN_BF_RECT | SKIN_BF_MONO, NULL);
    else
        drawEdge(dc, square, SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER, SKIN_BF_RECT, NULL);

    // The interior: n = m - 4 pixels at (+2, +2)
    int32 n = square.width() - 4;
    cRasterRect inner(square.left + 2, square.top + 2, square.right - 2, square.bottom - 2);
    if (down || disabled)
        dc.fillRect(inner, ink.face);
    else if (indeterminate && on)
        skinChecker(dc, inner, ink.hilight, ink.face);
    else
        dc.fillRect(inner, ink.window);

    if (on)
    {
        cSkinGlyphMaster tick;
        win95TickMaster(tick);
        uint32 color = (disabled || indeterminate) ? ink.shadow : ink.windowText;
        skinPaintMaster(dc, tick, inner.left, inner.top, n, color);
    }
}

void cWin95Painter::frameRadio(cSkinDC& dc, const cRasterRect& square, uint32 state) const
{
    cWin95Ink ink(m_palette);
    int32 m = square.width();
    if (m < 1)
        return;
    int32 D = m - 1;                 // the diameter, in square coordinates
    bool on = (state & SKIN_DFCS_CHECKED) != 0;
    bool down = (state & SKIN_DFCS_PUSHED) != 0;
    bool disabled = (state & SKIN_DFCS_INACTIVE) != 0;
    bool flat = (state & SKIN_DFCS_FLAT) != 0, mono = (state & SKIN_DFCS_MONO) != 0;
    bool mask = (state & 0xFF) == SKIN_DFCS_BUTTONRADIOMASK;

    cRasterRect box = square;
    if (!box.intersect(skinClipBounds(dc)))
        return;
    int32 Dd = D / 3;
    if (Dd < 1)
        Dd = 1;
    int32 off = (D - Dd) / 2;
    for (int32 y = box.top; y < box.bottom; y++)
        for (int32 x = box.left; x < box.right; x++)
        {
            int32 lx = x - square.left, ly = y - square.top;
            if (mask)
            {
                dc.setPixel(x, y, win95InDisc(lx, ly, D) ? 0x000000 : 0xFFFFFF);
                continue;
            }
            if (!win95InDisc(lx, ly, D))
                continue;
            bool tl = (lx + ly) <= D - 2;
            uint32 rgb = (down || disabled) ? ink.face : ink.window;
            if (win95DiscRing0(lx, ly, D))
            {
                if (flat)
                    rgb = ink.shadow;
                else if (mono)
                    rgb = ink.frame;
                else
                    rgb = tl ? ink.shadow : ink.hilight;
            }
            else if (win95DiscRing1(lx, ly, D))
            {
                if (flat)
                    rgb = ink.face;
                else if (mono)
                    rgb = ink.window;
                else
                    rgb = tl ? ink.dkshadow : ink.light;
            }
            dc.setPixel(x, y, rgb);
        }
    if (mask || !on)
        return;
    // The dot: the disc of diameter D' at (off, off)
    for (int32 y = box.top; y < box.bottom; y++)
        for (int32 x = box.left; x < box.right; x++)
        {
            int32 lx = x - square.left - off, ly = y - square.top - off;
            if (win95InDisc(lx, ly, Dd))
                dc.setPixel(x, y, disabled ? ink.shadow : ink.windowText);
        }
}
