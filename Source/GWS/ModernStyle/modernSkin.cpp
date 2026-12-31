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
/**
 * @file modernSkin.cpp
 * @brief Modern skin palette and control factories.
 * @author Elad Raz
 */

#include "GWS/ModernStyle/modernSkin.h"
#include "GWS/ModernStyle/style.h"
#include "GWS/MotifStyle/button.h"
#include "GWS/MotifStyle/caret.h"
#include "GWS/MotifStyle/editbox.h"
#include "GWS/MotifStyle/listbox.h"
#include "GWS/MotifStyle/mainwnd.h"
#include "GWS/MotifStyle/pixmapControl.h"
#include "GWS/MotifStyle/scrollbar.h"
#include "GWS/MotifStyle/textControl.h"

namespace
{
gint roundedRowInset(gint radius, gint row)
{
    if (radius <= 0)
        return 0;

    gint inset = radius;
    const gint dy = radius - row - 1;
    while (inset && ((radius - inset + 1) * (radius - inset + 1) + dy * dy <= radius * radius))
        --inset;
    return inset;
}

void drawRoundedOutline(cDC& dc, gint left, gint top, gint right, gint bottom,
                        gint radius, gint thickness, const cColor& color)
{
    const gint width = right - left;
    const gint height = bottom - top;
    if ((width <= 0) || (height <= 0))
        return;

    if (radius > width / 2)
        radius = width / 2;
    if (radius > height / 2)
        radius = height / 2;

    const gint maxThickness = ((width - 1) / 2 < (height - 1) / 2) ?
                              (width - 1) / 2 : (height - 1) / 2;
    if (thickness > maxThickness)
        thickness = maxThickness;
    if (thickness <= 0)
        return;

    const gint innerLeft = left + thickness;
    const gint innerTop = top + thickness;
    const gint innerRight = right - thickness;
    const gint innerBottom = bottom - thickness;
    const gint innerWidth = innerRight - innerLeft;
    const gint innerHeight = innerBottom - innerTop;
    const gint innerRadius = radius > thickness ? radius - thickness : 0;

    dc.setForegroundColor(color);
    for (gint y = top; y < bottom; ++y)
    {
        const gint outerRow = y - top;
        gint outerInset = 0;
        if (outerRow < radius)
            outerInset = roundedRowInset(radius, outerRow);
        else if (outerRow >= height - radius)
            outerInset = roundedRowInset(radius, height - outerRow - 1);

        const gint outerLeft = left + outerInset;
        const gint outerRight = right - outerInset;
        const gint innerRow = y - innerTop;
        if ((innerWidth <= 0) || (innerHeight <= 0) ||
            (innerRow < 0) || (innerRow >= innerHeight))
        {
            dc.fillRect(outerLeft, y, outerRight, y + 1);
            continue;
        }

        gint innerInset = 0;
        if (innerRow < innerRadius)
            innerInset = roundedRowInset(innerRadius, innerRow);
        else if (innerRow >= innerHeight - innerRadius)
            innerInset = roundedRowInset(innerRadius, innerHeight - innerRow - 1);

        const gint cutLeft = innerLeft + innerInset;
        const gint cutRight = innerRight - innerInset;
        if (cutLeft > outerLeft)
            dc.fillRect(outerLeft, y, cutLeft, y + 1);
        if (outerRight > cutRight)
            dc.fillRect(cutRight, y, outerRight, y + 1);
    }
}

class cModernButton : public cMotifStyleButton
{
public:
    virtual void onPaint(cDC& dc)
    {
        const cModernStyle& style = cModernStyle::current();
        const cRect rect = getClientRect();
        const gint width = static_cast<gint>(rect.getWidth());
        const gint height = static_cast<gint>(rect.getHeight());

        if (width <= 0 || height <= 0)
            return;

        cColor face = style.surface;
        cColor text = style.text;
        cColor outline = style.border;
        if (m_internalState == cButton::ButtonStateUp)
            face = style.hover;
        else if (m_internalState == cButton::ButtonStateDown)
        {
            face = style.pressed;
        }
        else if (m_internalState == cButton::ButtonStateFocus)
            outline = style.accent;

        style.framed(dc, rect, style.px(9), face, outline,
                     style.px(m_internalState == cButton::ButtonStateFocus ? 2 : 1));

        const cFont font = style.font(14, false);
        dc.setFont(font);
        dc.setForegroundColor(text);
        if (m_buttonName.length() > 0)
        {
            const gint textWidth = static_cast<gint>(dc.getTextWidth(m_buttonName, font));
            const gint textHeight = static_cast<gint>(dc.getTextHeight(m_buttonName, font));
            dc.transparentTextout((width - textWidth) / 2,
                                  (height - textHeight) / 2,
                                  m_buttonName.getBuffer(), m_buttonName.length());
        }
    }
};

class cModernEdit : public cMotifEdit
{
public:
    cModernEdit() :
        cMotifEdit(static_cast<uint>(cModernStyle::current().px(8)))
    {
        m_multilineMargin = m_leftIntend;
    }

    virtual void onPaint(cDC& dc)
    {
        const cModernStyle& style = cModernStyle::current();
        const cRect rect = getClientRect();
        const gint width = static_cast<gint>(rect.getWidth());
        const gint height = static_cast<gint>(rect.getHeight());

        if ((width > 2) && (height > 2))
        {
            const gint radiusLimit = (width < height ? width : height) / 2;
            gint radius = style.px(5);
            if (radius > radiusLimit)
                radius = radiusLimit;

            const cColor frame = m_isFocus ? style.accent : style.border;
            const gint thickness = style.px(1) > 0 ? style.px(1) : 1;
            cMotifEdit::onPaint(dc);
            drawRoundedOutline(dc, 0, 0, width, height, radius, thickness, frame);
            return;
        }

        cMotifEdit::onPaint(dc);
    }
};
}

cModernSkin::cModernSkin() :
    cSkin(cModernStyle::current().surface,
          cModernStyle::current().text,
          cModernStyle::current().border,
          cModernStyle::current().background,
          cModernStyle::current().accent,
          cModernStyle::current().text,
          cModernStyle::current().surface,
          cModernStyle::current().selection,
          cModernStyle::current().text,
          cModernStyle::current().surface,
          cModernStyle::current().text,
          cModernStyle::current().text,
          cModernStyle::current().selection,
          cModernStyle::current().accent,
          cModernStyle::current().accent,
          cModernStyle::current().background,
          cModernStyle::current().text,
          cModernStyle::current().muted,
          cModernStyle::current().accent,
          static_cast<guint>(cModernStyle::current().px(15)),
          static_cast<guint>(cModernStyle::current().px(15)),
          cModernStyle::current().font(14, false),
          cModernStyle::current().font(14, false),
          cModernStyle::current().font(14, false),
          cModernStyle::current().font(14, false),
          cModernStyle::current().font(16, true))
{
}

uint32 cModernSkin::getSkinValue()
{
    return cSkin::ModernSkin;
}

cButton* cModernSkin::createNewButton()
{
    return new cModernButton();
}

cScrollBar* cModernSkin::createNewScrollBar()
{
    return new cMotifScrollBar();
}

cCaret* cModernSkin::createNewCaret()
{
    return new cMotifCaret(m_colorCaret, 90, 20, 350);
}

cEdit* cModernSkin::createNewEditbox()
{
    return new cModernEdit();
}

cTextControl* cModernSkin::createNewTextControl()
{
    return new cMotifText();
}

cListbox* cModernSkin::createNewListbox()
{
    return new cMotifStyleListbox();
}

cPixmapControl* cModernSkin::createNewPixmapControl()
{
    return new cMotifPixmap();
}

cMainWindow* cModernSkin::createMainWindow()
{
    return new cMotifMainWindow();
}

void cModernSkin::messageBox(const cDisplay& display,
                             const cString& caption,
                             const cString& message,
                             uint32 messageFlags)
{
    ASSERT(false);
}
