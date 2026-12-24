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
#include "GWS/skinFrame.h"
#include "GWS/skinPainter.h"

/*
 * skinFrame.cpp
 *
 * The clip-bounded helpers and the DrawFrameControl dispatcher of skinFrame.h: the
 * square, the masters, the faces shared by both skins, the arrows and the menu glyphs.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

cRasterRect skinClipBounds(const cSkinDC& dc)
{
    cRasterRect box = dc.surface().getClipBounds();
    box.offset(-dc.getOriginX(), -dc.getOriginY());
    return box;
}

void skinChecker(cSkinDC& dc, const cRasterRect& rect, uint32 a, uint32 b)
{
    cRasterRect r = rect;
    if (!r.intersect(skinClipBounds(dc)))
        return;
    dc.fillRect(r, b);
    int32 ox = dc.getOriginX();
    int32 oy = dc.getOriginY();
    for (int32 y = r.top; y < r.bottom; y++)
        for (int32 x = r.left; x < r.right; x++)
            if (((x + ox + y + oy) & 1) == 0)
                dc.setPixel(x, y, a);
}

cRasterRect skinSquare(const cRasterRect& rect)
{
    int32 w = rect.width(), h = rect.height();
    int32 m = (w < h) ? w : h;
    if (w > h)
        return cRasterRect(rect.left + (w - h) / 2, rect.top, rect.left + (w - h) / 2 + m, rect.bottom);
    if (h > w)
        return cRasterRect(rect.left, rect.top + (h - w) / 2, rect.right, rect.top + (h - w) / 2 + m);
    return rect;
}

void skinPaintMaster(cSkinDC& dc, const cSkinGlyphMaster& master, int32 x, int32 y, int32 g, uint32 rgb)
{
    if (g < 1 || master.size < 1 || master.size > 16)
        return;
    cRasterRect box(x, y, x + g, y + g);
    if (!box.intersect(skinClipBounds(dc)))
        return;
    int64 size = master.size;
    for (int32 py = box.top; py < box.bottom; py++)
    {
        int64 v = (int64)(py - y) * size / g;
        for (int32 px = box.left; px < box.right; px++)
        {
            int64 u = (int64)(px - x) * size / g;
            if ((master.rows[v] >> u) & 1)
                dc.setPixel(px, py, rgb);
        }
    }
}

namespace {

// The palette roles of the frame parts: FACE 15, HILIGHT 20, SHADOW 16, BTNTEXT 18,
// WINDOW 5, read once per call.
struct cFrameInk
{
    explicit cFrameInk(const cMotifPalette& p) :
        face(p.getSysColor(15)), hilight(p.getSysColor(20)), shadow(p.getSysColor(16)),
        btnText(p.getSysColor(18)) {}

    uint32 face, hilight, shadow, btnText;
};

const uint32 FRAME_WHITE = 0xFFFFFF;   // menu glyph background (the Win32 mask convention, not the palette)
const uint32 FRAME_BLACK = 0x000000;   // menu glyph ink

// A glyph of a caption button: the master in the square at (x, y) in the ink of the frame parts. INACTIVE is
// the etched pair (HILIGHT at +1,+1, then SHADOW at 0,0); the caller has already moved it for PUSHED.
void frameDrawGlyph(cSkinDC& dc, const cFrameInk& ink, const cSkinGlyphMaster& master, int32 x, int32 y,
                    int32 g, bool inactive)
{
    if (inactive)
    {
        skinPaintMaster(dc, master, x + 1, y + 1, g, ink.hilight);
        skinPaintMaster(dc, master, x, y, g, ink.shadow);
    }
    else
        skinPaintMaster(dc, master, x, y, g, ink.btnText);
}

// paintArrow loops over its 'size' rows without a clip bound, so an arrow is painted only when its box
// (the centre plus or minus size) meets the clip bounds. Pixel-neutral: a skipped arrow has no visible pixel.
bool frameArrowVisible(const cSkinDC& dc, const cRasterRect& rect, int32 size)
{
    int32 cx = rect.left + rect.width() / 2;
    int32 cy = rect.top + rect.height() / 2;
    cRasterRect box(cx - size, cy - size, cx + size, cy + size);
    return box.intersect(skinClipBounds(dc));
}

// The arrow of a scroll button (or a combo) in the same ink rules as frameDrawGlyph.
void frameDrawArrow(const cSkinPainter& painter, cSkinDC& dc, const cFrameInk& ink, const cRasterRect& rect,
                    eMotifArrow dir, int32 size, bool inactive)
{
    if (!frameArrowVisible(dc, rect, size))
        return;
    if (inactive)
    {
        painter.paintArrow(dc, cRasterRect(rect.left + 1, rect.top + 1, rect.right + 1, rect.bottom + 1), dir, size,
                           ink.hilight);
        painter.paintArrow(dc, rect, dir, size, ink.shadow);
    }
    else
        painter.paintArrow(dc, rect, dir, size, ink.btnText);
}

} // namespace

bool cSkinPainter::drawFrameControl(cSkinDC& dc, const cRasterRect& rect, uint32 type, uint32 state,
                                    cRasterRect* adjusted) const
{
    uint32 sub = state & 0xFF;
    bool inactive = (state & SKIN_DFCS_INACTIVE) != 0;
    bool pushed = (state & SKIN_DFCS_PUSHED) != 0;
    bool checked = (state & SKIN_DFCS_CHECKED) != 0;
    bool flat = (state & SKIN_DFCS_FLAT) != 0;
    bool mono = (state & SKIN_DFCS_MONO) != 0;

    // The part: a face (a push face or a scroll face), a check, a radio, a glyph or a grip, else unknown
    bool face = false, scroll = false, check = false, radio = false, grip = false, menu = false;
    eMotifArrow arrow = MOTIF_ARROW_UP;
    switch (type)
    {
    case SKIN_DFC_BUTTON:
        if (sub == SKIN_DFCS_BUTTONPUSH)
            face = true;
        else if (sub == SKIN_DFCS_BUTTONCHECK || sub == SKIN_DFCS_BUTTON3STATE)
            check = true;
        else if (sub == SKIN_DFCS_BUTTONRADIO || sub == SKIN_DFCS_BUTTONRADIOIMAGE || sub == SKIN_DFCS_BUTTONRADIOMASK)
            radio = true;
        else
            return false;
        break;
    case SKIN_DFC_CAPTION:
        if (sub > SKIN_DFCS_CAPTIONHELP)
            return false;
        face = true;
        break;
    case SKIN_DFC_SCROLL:
        if (sub == SKIN_DFCS_SCROLLUP) arrow = MOTIF_ARROW_UP;
        else if (sub == SKIN_DFCS_SCROLLDOWN || sub == SKIN_DFCS_SCROLLCOMBOBOX) arrow = MOTIF_ARROW_DOWN;
        else if (sub == SKIN_DFCS_SCROLLLEFT) arrow = MOTIF_ARROW_LEFT;
        else if (sub == SKIN_DFCS_SCROLLRIGHT) arrow = MOTIF_ARROW_RIGHT;
        else if (sub == SKIN_DFCS_SCROLLSIZEGRIP || sub == SKIN_DFCS_SCROLLSIZEGRIPRIGHT)
        {
            grip = true;
            break;
        }
        else
            return false;
        face = true;
        scroll = true;
        break;
    case SKIN_DFC_MENU:
        if (sub != SKIN_DFCS_MENUARROW && sub != SKIN_DFCS_MENUCHECK && sub != SKIN_DFCS_MENUBULLET &&
            sub != SKIN_DFCS_MENUARROWRIGHT)
            return false;
        menu = true;
        break;
    default:
        return false;
    }

    // The adjusted rect: inset by 2 for the faces, the rect for the rest (the adapter writes it back on request)
    if (adjusted)
        *adjusted = face ? cRasterRect(rect.left + 2, rect.top + 2, rect.right - 2, rect.bottom - 2) : rect;
    if (rect.isEmpty())
        return true;

    cFrameInk ink(m_palette);
    cRasterRect square = skinSquare(rect);
    int32 m = square.width();
    int32 offset = pushed ? 1 : 0;

    if (face)
    {
        // Faces of FLAT and MONO (both skins, before the skin hook)
        if (flat || mono)
        {
            if (mono)
                drawEdge(dc, rect, (pushed || checked || flat) ? SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER
                                                              : SKIN_BDR_RAISEDOUTER | SKIN_BDR_RAISEDINNER,
                         SKIN_BF_RECT | SKIN_BF_MONO);
            else
                drawEdge(dc, rect, SKIN_BDR_SUNKENOUTER | SKIN_BDR_SUNKENINNER, SKIN_BF_RECT | SKIN_BF_FLAT);
            cRasterRect in(rect.left + 2, rect.top + 2, rect.right - 2, rect.bottom - 2);
            if (!scroll && checked)
                skinChecker(dc, in, ink.hilight, ink.face);
            else
                dc.fillRect(in, ink.face);
        }
        else
            frameFace(dc, rect, state, scroll);

        // The glyph of a caption button (in the square) or the arrow of a scroll button (in the whole rect)
        if (type == SKIN_DFC_CAPTION)
        {
            cSkinGlyphMaster master;
            if (frameGlyph(SKIN_DFC_CAPTION, sub, m, master))
                frameDrawGlyph(dc, ink, master, square.left + offset, square.top + offset, m, inactive);
        }
        else if (scroll)
        {
            int32 size = (m / 4 > 1) ? m / 4 : 1;
            cRasterRect moved(rect.left + offset, rect.top + offset, rect.right + offset, rect.bottom + offset);
            frameDrawArrow(*this, dc, ink, moved, arrow, size, inactive);
        }
        return true;
    }

    if (grip)
    {
        frameSizeGrip(dc, rect, sub == SKIN_DFCS_SCROLLSIZEGRIPRIGHT);
        return true;
    }
    if (check)
    {
        frameCheck(dc, square, state);
        return true;
    }
    if (radio)
    {
        frameRadio(dc, square, state);
        return true;
    }
    if (menu)
    {
        // The menu glyphs: white background, black ink, the Win32 mask convention (not the palette)
        dc.fillRect(rect, FRAME_WHITE);
        cSkinGlyphMaster master;
        if (sub == SKIN_DFCS_MENUCHECK || sub == SKIN_DFCS_MENUBULLET)
        {
            if (frameGlyph(SKIN_DFC_MENU, sub, m, master))
            {
                int32 g = (m * master.size + 6) / 13;
                if (g < 1)
                    g = 1;
                int32 x = square.left + (m - g) / 2, y = square.top + (m - g) / 2;
                skinPaintMaster(dc, master, x, y, g, FRAME_BLACK);
            }
        }
        else
        {
            int32 size = (m * 4 + 6) / 13;
            if (size < 1)
                size = 1;
            eMotifArrow dir = (sub == SKIN_DFCS_MENUARROW) ? MOTIF_ARROW_RIGHT : MOTIF_ARROW_LEFT;
            if (frameArrowVisible(dc, rect, size))
                paintArrow(dc, rect, dir, size, FRAME_BLACK);
        }
        return true;
    }
    return false;
}

void cSkinPainter::frameFace(cSkinDC& dc, const cRasterRect& rect, uint32 state, bool scroll) const
{
    (void)dc; (void)rect; (void)state; (void)scroll;
}

void cSkinPainter::frameCheck(cSkinDC& dc, const cRasterRect& square, uint32 state) const
{
    (void)dc; (void)square; (void)state;
}

void cSkinPainter::frameRadio(cSkinDC& dc, const cRasterRect& square, uint32 state) const
{
    (void)dc; (void)square; (void)state;
}

bool cSkinPainter::frameGlyph(uint32 type, uint32 sub, int32 side, cSkinGlyphMaster& master) const
{
    (void)type; (void)sub; (void)side; (void)master;
    return false;
}

void cSkinPainter::frameSizeGrip(cSkinDC& dc, const cRasterRect& rect, bool right) const
{
    (void)dc; (void)rect; (void)right;
}
