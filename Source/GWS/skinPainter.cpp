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
#include "GWS/skinPainter.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/Win95Style/win95Paint.h"
#include "GWS/BorlandStyle/borlandSkin.h"

/*
 * skinPainter.cpp
 *
 * The skin names, the skin defaults and the painter factory. The Win95 kind has its own palette, metrics and painter.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

const char* gwsSkinName(eGwsSkinKind kind)
{
    switch (kind)
    {
    case GWS_SKIN_MOTIF: return "motif";
    case GWS_SKIN_WIN95: return "win95";
    case GWS_SKIN_BORLAND: return "borland";
    default:             return NULL;
    }
}

bool gwsSkinFromName(const char* name, eGwsSkinKind& kind)
{
    if (name == NULL)
        return false;
    for (uint32 k = 0; k < (uint32)GWS_SKIN_COUNT; k++)
    {
        const char* candidate = gwsSkinName((eGwsSkinKind)k);
        uint32 i = 0;
        // ASCII case-insensitive comparison, exact length
        while (candidate[i] != 0 && name[i] != 0)
        {
            char a = candidate[i];
            char b = name[i];
            if (b >= 'A' && b <= 'Z')
                b = (char)(b - 'A' + 'a');
            if (a != b)
                break;
            i++;
        }
        if (candidate[i] == 0 && name[i] == 0)
        {
            kind = (eGwsSkinKind)k;
            return true;
        }
    }
    return false;
}

void gwsSkinDefaults(eGwsSkinKind kind, cMotifPalette& palette, cMotifMetrics& metrics)
{
    switch (kind)
    {
    case GWS_SKIN_MOTIF:
        palette = cMotifPalette();
        metrics = cMotifMetrics();
        break;
    case GWS_SKIN_WIN95:
        win95SkinDefaults(palette, metrics);
        break;
    case GWS_SKIN_BORLAND:
        borlandSkinDefaults(palette, metrics);
        break;
    default:
        break;
    }
}

cSkinPainter* gwsCreateSkinPainter(eGwsSkinKind kind)
{
    switch (kind)
    {
    case GWS_SKIN_MOTIF:
        return new cMotifPainter();
    case GWS_SKIN_WIN95:
        return new cWin95Painter();
    case GWS_SKIN_BORLAND:
        return new cBorlandPainter();
    default:
        return NULL;
    }
}
