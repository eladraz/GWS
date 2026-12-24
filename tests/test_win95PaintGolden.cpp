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
#include "xStl/data/utf16.h"
#include "xStl/os/os.h"
#include "xStl/stream/fileStream.h"
#include "xStl/data/sarray.h"
#include "Vision/image/imageBmp.h"
#include "Vision/font/fontCatalog.h"
#include "GWS/skinDC.h"
#include "GWS/Win95Style/win95Paint.h"
#include "tests.h"

/*
 * test_win95PaintGolden.cpp
 *
 * The thirteen Win95 goldens, the same
 * scenes and sizes as the Motif goldens (test_motifPaintGolden.cpp) plus the caption states and the edge
 * combinations of the design. The goldens are tests/golden/win95/<name>.bmp (24 bpp). WIN95_GOLDEN_UPDATE=1
 * writes them; a normal run compares the bytes, and a missing file fails. A few hand pixels of the same
 * renders are asserted too.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

const uint32 HILIGHT = 0x00FFFFFF;
const uint32 SHADOW = 0x00808080;
const uint32 DKSHADOW = 0x00000000;
const uint32 NAVY = 0x00000080;

const char16 kOK[] = { 'O', 'K' };
const char16 kCheck[] = { 'C', 'h', 'e', 'c', 'k' };
const char16 kRadio[] = { 'R', 'a', 'd', 'i', 'o' };
const char16 kOptions[] = { 'O', 'p', 't', 'i', 'o', 'n', 's' };
const char16 kActive[] = { 'A', 'c', 't', 'i', 'v', 'e' };
const char16 kInactive[] = { 'I', 'n', 'a', 'c', 't', 'i', 'v', 'e' };
const char16 kMax[] = { 'M', 'a', 'x' };
const char16 kClose[] = { 'C', 'l', 'o', 's', 'e' };
const char16 kLong[] = { 'A', ' ', 'v', 'e', 'r', 'y', ' ', 'l', 'o', 'n', 'g', ' ', 'd', 'o', 'c', 'u', 'm', 'e', 'n', 't', ' ', 't', 'i', 't', 'l', 'e' };
const char16 kFile[] = { '&', 'F', 'i', 'l', 'e' };
const char16 kEdit[] = { '&', 'E', 'd', 'i', 't' };
const char16 kView[] = { '&', 'V', 'i', 'e', 'w' };
const char16 kCheckItem[] = { 'C', 'h', 'e', 'c', 'k' };
const char16 kRadioItem[] = { 'R', 'a', 'd', 'i', 'o' };
const char16 kSave[] = { '&', 'S', 'a', 'v', 'e' };
const char16 kCtrlS[] = { 'C', 't', 'r', 'l', '+', 'S' };
const char16 kSub[] = { 'O', 'p', 't', 'i', 'o', 'n', 's' };
const char16 kDisabled[] = { 'D', 'i', 's', 'a', 'b', 'l', 'e', 'd' };
const char16 kHot[] = { 'H', 'o', 't' };
const char16 kReady[] = { 'R', 'e', 'a', 'd', 'y' };
const char16 kLn[] = { 'L', 'n', ' ', '1' };
const char16 kCol[] = { 'C', 'o', 'l' };
const char16 kDoc[] = { 'D', 'o', 'c' };
const char16 kTitle[] = { 'T', 'i', 't', 'l', 'e' };

cSmartPtr<cRasterFont> builtinFont()
{
    cFontCatalog catalog;
    catalog.addBuiltin();
    return catalog.createFont(cFontLogFont());
}

// A background-filled C0C0C0 surface of the given size with the font selected
void newCanvas(cRasterSurface& s, cSkinDC*& dc, uint32 width, uint32 height, const cSmartPtr<cRasterFont>& font)
{
    s.createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
    s.fillAll(s.pixelFromRGB(0xC0, 0xC0, 0xC0));
    dc = new cSkinDC(s);
    dc->setFont(font);
}

// A 16x16 test glyph: a square outline and a diagonal, key 0xFF00FF is transparent
void makeTestGlyph(cRasterSurface& image, cMotifGlyph& glyph)
{
    image.createOwned(16, 16, cRasterFormat::makeBgrx32(), false, 4);
    image.fillAll(image.pixelFromRGB(0xFF, 0x00, 0xFF));
    for (int32 y = 0; y < 16; y++)
        for (int32 x = 0; x < 16; x++)
        {
            bool square = ((x == 2) || (x == 13)) && (y >= 2) && (y <= 13);
            square = square || (((y == 2) || (y == 13)) && (x >= 2) && (x <= 13));
            bool diagonal = (x == y) && (x >= 4) && (x <= 11);
            if (square || diagonal)
                image.pokePixel(x, y, image.pixelFromRGB(0x00, 0x00, 0x00));
        }
    glyph.image = &image;
    glyph.cx = 16;
    glyph.index = 0;
    glyph.useKey = true;
    glyph.key = 0x00FF00FF;
}

void paintPush(cWin95Painter& p, cSkinDC& dc)
{
    for (int32 i = 0; i < 6; i++)
    {
        cRasterRect r(i * 38, 0, i * 38 + 30, 30);
        uint32 state = 0;
        if (i == 1) state = MOTIF_ST_DEFAULT;
        if (i == 2) state = MOTIF_ST_PRESSED;
        if (i == 3) state = MOTIF_ST_DISABLED;
        if (i == 4) state = MOTIF_ST_FOCUSED;
        if (i == 5) state = MOTIF_ST_DEFAULT | MOTIF_ST_FOCUSED;
        p.paintPushButton(dc, r, state, kOK, 2);
    }
}

void paintCheckRow(cWin95Painter& p, cSkinDC& dc, bool radio)
{
    static const uint32 states[7] = {
        0, MOTIF_ST_CHECKED, MOTIF_ST_INDETERMINATE, MOTIF_ST_PRESSED,
        MOTIF_ST_CHECKED | MOTIF_ST_DISABLED, MOTIF_ST_DISABLED, MOTIF_ST_FOCUSED };
    const char16* text = radio ? kRadio : kCheck;
    for (int32 i = 0; i < 7; i++)
    {
        cRasterRect r(i * 57, 0, i * 57 + 52, 20);
        if (radio)
            p.paintRadio(dc, r, states[i], text, 5);
        else
            p.paintCheck(dc, r, states[i], text, 5);
    }
}

void paintFrames(cWin95Painter& p, cSkinDC& dc)
{
    p.paintFrame3D(dc, cRasterRect(0, 7, 26, 33), MOTIF_FRAME_RAISED, 2, false);
    p.paintFrame3D(dc, cRasterRect(34, 7, 60, 33), MOTIF_FRAME_SUNKEN, 2, false);
    p.paintFrame3D(dc, cRasterRect(68, 7, 94, 33), MOTIF_FRAME_ETCHED_IN, 2, false);
    p.paintFrame3D(dc, cRasterRect(102, 7, 128, 33), MOTIF_FRAME_ETCHED_OUT, 2, false);
    p.paintFrame3D(dc, cRasterRect(136, 7, 162, 33), MOTIF_FRAME_WINDOW, 4, false);
    p.paintFrame3D(dc, cRasterRect(170, 7, 196, 33), MOTIF_FRAME_BLACK, 1, false);
}

// Eight caption bars in two columns: active with the fallback box, inactive, maximized, pressed close,
// disabled minimize, a long title, a small (tool window) caption, and a test-generated icon
void paintCaptions(cWin95Painter& p, cSkinDC& dc, const cMotifGlyph& icon)
{
    for (int32 i = 0; i < 8; i++)
    {
        cRasterRect bar((i % 2) * 116, (i / 2) * 20, (i % 2) * 116 + 104, (i / 2) * 20 + 20);
        cMotifCaption c;
        c.title = kActive; c.titleCount = 6;
        if (i == 1) { c.active = false; c.title = kInactive; c.titleCount = 8; }
        if (i == 2) { c.maximized = true; c.title = kMax; c.titleCount = 3; }
        if (i == 3) { c.pressed = MOTIF_CAP_CLOSE; c.title = kClose; c.titleCount = 5; }
        if (i == 4) { c.disabledMinimize = true; c.title = kDoc; c.titleCount = 3; }
        if (i == 5) { c.title = kLong; c.titleCount = 26; }
        if (i == 6)
        {
            c.smallCaption = true; c.hasSysMenu = false; c.hasMinimize = false; c.hasMaximize = false;
            c.title = kTitle; c.titleCount = 5;
            bar = cRasterRect(0, 60, 104, 76);
        }
        if (i == 7) { c.icon = &icon; c.title = kOK; c.titleCount = 2; }
        p.paintCaption(dc, bar, c);
    }
}

void paintMenus(cWin95Painter& p, cSkinDC& dc)
{
    p.paintMenuBar(dc, cRasterRect(0, 0, 240, 20));
    cMotifMenuItem file; file.inBar = true; file.text = kFile; file.textCount = 5; file.state = MOTIF_ST_HOT;
    cMotifMenuItem edit; edit.inBar = true; edit.text = kEdit; edit.textCount = 5;
    cMotifMenuItem view; view.inBar = true; view.text = kView; view.textCount = 5;
    p.paintMenuItem(dc, cRasterRect(0, 0, 40, 20), file);
    p.paintMenuItem(dc, cRasterRect(40, 0, 80, 20), edit);
    p.paintMenuItem(dc, cRasterRect(80, 0, 120, 20), view);

    p.paintMenuPopup(dc, cRasterRect(8, 24, 128, 100));
    cMotifMenuItem check; check.text = kCheckItem; check.textCount = 5; check.state = MOTIF_ST_CHECKED;
    cMotifMenuItem radio; radio.text = kRadioItem; radio.textCount = 5; radio.state = MOTIF_ST_CHECKED; radio.radioCheck = true;
    cMotifMenuItem save; save.text = kSave; save.textCount = 5; save.accel = kCtrlS; save.accelCount = 6;
    p.paintMenuItem(dc, cRasterRect(10, 26, 126, 46), check);
    p.paintMenuItem(dc, cRasterRect(10, 46, 126, 66), radio);
    p.paintMenuItem(dc, cRasterRect(10, 66, 126, 86), save);
    p.paintMenuPopup(dc, cRasterRect(136, 24, 232, 100));
    cMotifMenuItem sub; sub.text = kSub; sub.textCount = 7; sub.subMenu = true;
    cMotifMenuItem off; off.text = kDisabled; off.textCount = 8; off.state = MOTIF_ST_DISABLED;
    cMotifMenuItem hot; hot.text = kHot; hot.textCount = 3; hot.state = MOTIF_ST_HOT;
    p.paintMenuItem(dc, cRasterRect(138, 26, 230, 46), sub);
    p.paintSeparator(dc, cRasterRect(138, 46, 230, 52), false);
    p.paintMenuItem(dc, cRasterRect(138, 52, 230, 72), off);
    p.paintMenuItem(dc, cRasterRect(138, 72, 230, 92), hot);
}

void paintScrolls(cWin95Painter& p, cSkinDC& dc)
{
    cMotifScrollInfo base;
    base.vertical = true; base.minPos = 0; base.maxPos = 99; base.page = 10;
    for (int32 i = 0; i < 6; i++)
    {
        cMotifScrollInfo info = base;
        cRasterRect bar(i * 20, 0, i * 20 + 16, 100);
        if (i == 1) info.pos = 45;
        if (i == 2) info.pos = 99;
        if (i == 3) info.pressed = MOTIF_SB_LINELO;
        if (i == 4) info.pressed = MOTIF_SB_PAGEHI;
        if (i == 5) info.disabled = true;
        p.paintScrollBar(dc, bar, info);
    }
    cMotifScrollInfo h = base;
    h.vertical = false;
    h.pos = 45;
    p.paintScrollBar(dc, cRasterRect(0, 104, 100, 120), h);
}

void paintStatus(cWin95Painter& p, cSkinDC& dc)
{
    p.paintStatusPane(dc, cRasterRect(0, 0, 60, 20), 0, kReady, 5);
    p.paintStatusPane(dc, cRasterRect(64, 0, 124, 20), MOTIF_ST_POPOUT, kLn, 4);
    p.paintStatusPane(dc, cRasterRect(128, 0, 184, 20), MOTIF_ST_NOBORDER, kCol, 3);
    p.paintSizeGrip(dc, cRasterRect(185, 2, 200, 17));
}

void paintTools(cWin95Painter& p, cSkinDC& dc, const cMotifGlyph& glyph)
{
    uint32 states[6] = { 0, MOTIF_ST_PRESSED, MOTIF_ST_CHECKED, MOTIF_ST_DISABLED, MOTIF_ST_FLAT,
                         MOTIF_ST_FLAT | MOTIF_ST_HOT };
    for (int32 i = 0; i < 6; i++)
        p.paintToolbarButton(dc, cRasterRect(i * 30, 19, i * 30 + 22, 41), states[i], &glyph, NULL, 0);
}

void paintTrackbars(cWin95Painter& p, cSkinDC& dc)
{
    cMotifTrackbar ticks; ticks.minPos = 0; ticks.maxPos = 10; ticks.pos = 3; ticks.tickFreq = 5;
    p.paintTrackbar(dc, cRasterRect(0, 0, 100, 30), ticks);
    cMotifTrackbar pressed = ticks; pressed.pos = 5; pressed.state = MOTIF_ST_PRESSED; pressed.tickFreq = 0;
    p.paintTrackbar(dc, cRasterRect(0, 32, 100, 62), pressed);
    cMotifTrackbar disabled = ticks; disabled.pos = 8; disabled.state = MOTIF_ST_DISABLED; disabled.tickFreq = 0;
    p.paintTrackbar(dc, cRasterRect(0, 64, 100, 94), disabled);
    cMotifTrackbar vertical = ticks; vertical.vertical = true; vertical.pos = 5;
    p.paintTrackbar(dc, cRasterRect(110, 0, 140, 100), vertical);
}

void paintCombos(cWin95Painter& p, cSkinDC& dc)
{
    p.paintComboArrow(dc, cRasterRect(0, 3, 16, 21), 0);
    p.paintComboArrow(dc, cRasterRect(24, 3, 40, 21), MOTIF_ST_PRESSED);
    p.paintComboArrow(dc, cRasterRect(48, 3, 64, 21), MOTIF_ST_DISABLED);
}

void paintGroups(cWin95Painter& p, cSkinDC& dc)
{
    p.paintGroupBox(dc, cRasterRect(0, 0, 120, 28), 0, kOptions, 7);
    p.paintGroupBox(dc, cRasterRect(0, 31, 120, 59), MOTIF_ST_DISABLED, kOptions, 7);
}

// The edge combinations, normal (row 0) and soft (row 1), six per row
void paintEdges(cWin95Painter& p, cSkinDC& dc)
{
    const uint32 edges[6] = { WIN95_EDGE_RAISED, WIN95_EDGE_SUNKEN, WIN95_EDGE_ETCHED, WIN95_EDGE_BUMP,
                              WIN95_BDR_RAISEDINNER, WIN95_BDR_SUNKENOUTER };
    for (int32 row = 0; row < 2; row++)
        for (int32 i = 0; i < 6; i++)
            p.paintEdge(dc, cRasterRect(i * 40, row * 30, i * 40 + 36, row * 30 + 26), edges[i], row == 1);
}

// Renders the named golden into a surface and reports its size
void render(const cString& name, cWin95Painter& p, cRasterSurface& s, uint32& width, uint32& height,
            const cSmartPtr<cRasterFont>& font)
{
    cSkinDC* dc = NULL;
    cMotifGlyph glyph;
    cRasterSurface image;
    makeTestGlyph(image, glyph);
    if (name == "push") { width = 220; height = 30; newCanvas(s, dc, width, height, font); paintPush(p, *dc); }
    else if (name == "check") { width = 400; height = 20; newCanvas(s, dc, width, height, font); paintCheckRow(p, *dc, false); }
    else if (name == "radio") { width = 400; height = 20; newCanvas(s, dc, width, height, font); paintCheckRow(p, *dc, true); }
    else if (name == "group") { width = 120; height = 60; newCanvas(s, dc, width, height, font); paintGroups(p, *dc); }
    else if (name == "frames") { width = 200; height = 40; newCanvas(s, dc, width, height, font); paintFrames(p, *dc); }
    else if (name == "caption") { width = 220; height = 80; newCanvas(s, dc, width, height, font); paintCaptions(p, *dc, glyph); }
    else if (name == "menu") { width = 240; height = 100; newCanvas(s, dc, width, height, font); paintMenus(p, *dc); }
    else if (name == "scroll") { width = 120; height = 120; newCanvas(s, dc, width, height, font); paintScrolls(p, *dc); }
    else if (name == "status") { width = 200; height = 40; newCanvas(s, dc, width, height, font); paintStatus(p, *dc); }
    else if (name == "toolbar") { width = 200; height = 60; newCanvas(s, dc, width, height, font); paintTools(p, *dc, glyph); }
    else if (name == "trackbar") { width = 140; height = 100; newCanvas(s, dc, width, height, font); paintTrackbars(p, *dc); }
    else if (name == "combo") { width = 80; height = 24; newCanvas(s, dc, width, height, font); paintCombos(p, *dc); }
    else if (name == "edges") { width = 240; height = 60; newCanvas(s, dc, width, height, font); paintEdges(p, *dc); }
    delete dc;
}

// Writes the surface as a 24 bpp bottom-up BMP to 'path'
void saveBmp(const cRasterSurface& src, const cString& path)
{
    uint32 width = src.getWidth();
    uint32 height = src.getHeight();
    cBMPImage bmp;
    bmp.createNewImage(width, height, 24, 4, true);
    cRasterSurface view;
    view.attachImage(bmp);
    view.bitBlt(0, 0, (int32)width, (int32)height, src, 0, 0);
    cFileStream file(path, cFile::WRITE | cFile::CREATE);
    bmp.saveBMP(file);
}

// The bytes of a file; false if it does not exist
bool readFile(const cString& path, cBuffer& data)
{
    try
    {
        cFileStream in(path, cFile::READ);
        in.readAllStream(data);
    }
    catch (cException&)
    {
        return false;
    }
    return true;
}

bool sameBytes(const cBuffer& a, const cBuffer& b)
{
    if (a.getSize() != b.getSize())
        return false;
    for (uint32 i = 0; i < a.getSize(); i++)
        if (a[i] != b[i])
            return false;
    return true;
}

uint32 rgbOf(const cRasterSurface& s, int32 x, int32 y)
{
    pixelFormat p = 0;
    if (!s.peekPixel(x, y, p))
        return 0xFFFFFFFF;
    color c;
    s.rgbFromPixel(p, c);
    return ((uint32)c.red << 16) | ((uint32)c.green << 8) | (uint32)c.blue;
}

} // namespace

class cTestWin95PaintGolden : public cTestObject
{
public:
    void test_handPixels()
    {
        cSmartPtr<cRasterFont> font = builtinFont();
        cWin95Painter painter;
        cRasterSurface s;
        uint32 w = 0, h = 0;
        render(cString("push"), painter, s, w, h, font);
        TESTS_ASSERT_EQUAL(rgbOf(s, 0, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbOf(s, 38, 0), DKSHADOW);
        render(cString("caption"), painter, s, w, h, font);
        TESTS_ASSERT_EQUAL(rgbOf(s, 0, 0), NAVY);
        TESTS_ASSERT_EQUAL(rgbOf(s, 116, 0), SHADOW);
        // the normal raised edge: the outer top-left pixel is FACE, the next ring HILIGHT (as the popup)
        render(cString("edges"), painter, s, w, h, font);
        TESTS_ASSERT_EQUAL(rgbOf(s, 0, 0), (uint32)0x00C0C0C0);
        TESTS_ASSERT_EQUAL(rgbOf(s, 1, 1), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbOf(s, 35, 25), DKSHADOW);
    }

    void test_goldens()
    {
        cString update;
        bool updating = cOS::getEnvironmentVariable("WIN95_GOLDEN_UPDATE", update) && (update.length() > 0);
        cSmartPtr<cRasterFont> font = builtinFont();
        cWin95Painter painter;
        const char* names[13] = { "push", "check", "radio", "group", "frames", "caption", "menu",
                                  "scroll", "status", "toolbar", "trackbar", "combo", "edges" };
        for (uint32 i = 0; i < 13; i++)
        {
            cString name(names[i]);
            cRasterSurface surface;
            uint32 width = 0, height = 0;
            render(name, painter, surface, width, height, font);
            cString scratch = cString("out/win95Golden_") + name + cString(".bmp");
            saveBmp(surface, scratch);
            cString golden = cString("golden/win95/") + name + cString(".bmp");
            if (updating)
            {
                saveBmp(surface, golden);
                continue;
            }
            cBuffer expected, actual;
            TESTS_ASSERT(readFile(golden, expected));
            TESTS_ASSERT(readFile(scratch, actual));
            TESTS_ASSERT(sameBytes(expected, actual));
        }
    }

    virtual void test()
    {
        test_handPixels();
        test_goldens();
    }
    virtual cString getName() { return __FILE__; }
};

cTestWin95PaintGolden g_globalTestWin95PaintGolden;
