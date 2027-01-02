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

#ifndef __TBA_STL_GWS_BORLAND_SKIN_H
#define __TBA_STL_GWS_BORLAND_SKIN_H

/**
 * @file borlandSkin.h
 * @brief Borland palette and GWS skin painter for image-backed controls.
 * @author F9 contributors
 */
#include "GWS/MotifStyle/skin.h"

/** @brief Set the 16-color palette and cell metrics used by the Borland painter. */
void borlandSkinDefaults(cMotifPalette& palette, cMotifMetrics& metrics);

/** A GWS painter using the desktop's 16-color palette. */
class cBorlandPainter : public cMotifPainter {
public:
    /// Construct a painter with the Borland palette and cell-sized metrics.
    cBorlandPainter();
    virtual eGwsSkinKind kind() const { return GWS_SKIN_BORLAND; }

    /** @brief Look up a desktop color.
     * @param index Palette index, wrapped at 16.
     * @return Color as 0xRRGGBB.
     */
    static uint32 color(uint index);

    /** @brief Paint the stippled desktop.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     */
    void paintDesktop(cSkinDC& dc, const cRasterRect& rect) const;
    /** @brief Paint a dialog face.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     */
    void paintDialogFace(cSkinDC& dc, const cRasterRect& rect) const;
    /** @brief Paint an editable field.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     */
    void paintEditFace(cSkinDC& dc, const cRasterRect& rect) const;
    /** @brief Paint a list face or selected row.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param selected Whether the row is selected.
     */
    void paintListFace(cSkinDC& dc, const cRasterRect& rect, bool selected = false) const;
    /** @brief Draw a flat frame inside the bounds.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param width Number of rings.
     * @param raised Whether the light edge is at top and left.
     */
    virtual void paintBevel(cSkinDC& dc, const cRasterRect& rect, int32 width, bool raised) const;
    /** @brief Draw a frame and optionally fill its interior.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param style Requested GWS frame style.
     * @param width Number of rings.
     * @param fillInside Whether to fill the interior.
     * @return Inset rectangle.
     */
    virtual cRasterRect paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                                     int32 width = 2, bool fillInside = false) const;
    /** @brief Paint a button and optional label.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param state GWS control state flags.
     * @param text Optional UTF-16 label.
     * @param count Number of UTF-16 units.
     */
    virtual void paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                 const char16* text, uint32 count) const;
    /** @brief Paint a check indicator and optional label.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param state GWS control state flags.
     * @param text Optional UTF-16 label.
     * @param count Number of UTF-16 units.
     */
    virtual void paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state, const char16* text,
                            uint32 count) const;
    /** @brief Paint a radio indicator and optional label.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param state GWS control state flags.
     * @param text Optional UTF-16 label.
     * @param count Number of UTF-16 units.
     */
    virtual void paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state, const char16* text,
                            uint32 count) const;
    /** @brief Paint a scrollbar using the GWS layout.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param info Scrollbar orientation, range and state.
     */
    virtual void paintScrollBar(cSkinDC& dc, const cRasterRect& rect,
                                const cMotifScrollInfo& info) const;
    /** @brief Paint a menu bar.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     */
    virtual void paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const;
    /** @brief Paint a popup menu.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     */
    virtual void paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const;
    /** @brief Paint a menu item.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param item Label, accelerator and state.
     */
    virtual void paintMenuItem(cSkinDC& dc, const cRasterRect& rect,
                               const cMotifMenuItem& item) const;
    /** @brief Paint a status pane and optional label.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param state GWS control state flags.
     * @param text Optional UTF-16 label.
     * @param count Number of UTF-16 units.
     */
    virtual void paintStatusPane(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                 const char16* text, uint32 count) const;
    /** @brief Paint a caption and optional title.
     * @param dc Destination drawing context.
     * @param rect Bounds in logical coordinates.
     * @param info Caption content, buttons and state.
     */
    virtual void paintCaption(cSkinDC& dc, const cRasterRect& rect,
                              const cMotifCaption& info) const;
};

/**
 * GWS control factory carrying the Borland colors and custom raster painter.
 * Legacy controls created by the inherited factory use their Motif drawing
 * implementations. Image-surface clients call getPainter() for Borland painting.
 */
class cBorlandSkin : public cMotifSkin {
public:
    /// Construct the GWS skin and initialize its colors.
    cBorlandSkin();
    virtual uint32 getSkinValue() { return cSkin::BorlandSkin; }

    /** @brief Access the custom GWS painter.
     * @return Painter owned by this skin.
     */
    virtual cBorlandPainter& getPainter() { return m_borlandPainter; }
    /** @brief Access the custom GWS painter.
     * @return Const painter owned by this skin.
     */
    virtual const cBorlandPainter& getPainter() const { return m_borlandPainter; }

private:
    cBorlandPainter m_borlandPainter;
};
#endif
