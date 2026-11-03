/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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
 *   U    U  N    N  IIIII X     X
 *   U    U  NN   N    I    X   X
 *   U    U  N N  N    I     X X
 *   U    U  N  N N    I      X
 *   U    U  N   NN    I     X X
 *    UUUU   N    N  IIIII  X   X     XLib terminals
 *
 * (C) Elad Raz
 * T.B.A.
 */


#ifndef __TBA_STL_GWS_DC_H_UNIXOS
#define __TBA_STL_GWS_DC_H_UNIXOS

/*
 * dc_os.h
 *
 * OS implementation of the DC functions.
 */

/* Include files */
#include <X11/Xlib.h>

#include <xStl/types.h>
#include <xStl/string.h>


#include <xStl/GWS/display.h>
#include <xStl/GWS/font.h>

#include "h_wnd.h"
#include "h_dc.h"



H_DC dcos_GetDC(cDisplay &display, H_WND window)
{
	XGCValues values;
	return XCreateGC(display.get_handle()->display,
                     window,
                     0,
                     &values);
}


XFontStruct * dcos_LoadFont(cDisplay &display, cFont &font)
{
    cString query_string = "-";

    query_string+= font.tmFontName + '-'; // adobe-courier
    query_string+= (font.tmBold)   ? "bold-" : "medium-";
    query_string+= (font.tmItalic) ? "i-*--" : "r-*-*-";
    query_string+= cString(font.tmHeight) + "-*-*-*-*-*-*-*";


    XFontStruct *fnt = XLoadQueryFont(display.get_handle()->display, query_string.get_buffer());

    if (fnt == NULL)
    {
        _THROW cException("Query font faild");
    }

    return fnt;
}


DWORD dcos_GetTextWidth(cDisplay &display, H_WND window, H_DC dc, char *text, unsigned int length, cFont &font)
{
        XFontStruct *font_struct = dcos_LoadFont(display, font);

        if (font_struct == NULL)
        {
                // An errror accured!
                return 0;
        }

        return XTextWidth(font_struct, text, length);
}

DWORD dcos_GetTextHeight(cDisplay &display, H_WND window, H_DC dc, char *text, unsigned int length, cFont &font)
{
    XFontStruct *font_struct = dcos_LoadFont(display, font);

    if (font_struct == NULL)
    {
            // An errror accured!
            return 0;
    }

    return font_struct->ascent + font_struct->descent;
}

DWORD dcos_GetTextAscent(cDisplay &display, H_WND window, H_DC dc, cFont &font)
{
        XFontStruct *font_struct = dcos_LoadFont(display, font);

        if (font_struct == NULL)
        {
                // An errror accured!
                return 0;
        }

	return font_struct->ascent;
}


DWORD dcos_GetTextDescent(cDisplay &display, H_WND window, H_DC dc, cFont &font)
{
        XFontStruct *font_struct = dcos_LoadFont(display, font);

        if (font_struct == NULL)
        {
                // An errror accured!
                return 0;
        }

	return font_struct->descent;
}



void dcos_SetFont(cDisplay &display, H_WND window, H_DC dc, cFont &font)
{
    XFontStruct * fnt = dcos_LoadFont(display, font);

    if (fnt == NULL)
    {
        // An error accured
        return;
    }
    XSetFont(display.get_handle()->display, dc, fnt->fid);
}


void dcos_TextOut(cDisplay &display, H_WND window, H_DC dc, int x, int y, char *message, unsigned int len)
{
    unsigned int h = 0;
    XFontStruct *font_struct;
    font_struct = XQueryFont(display.get_handle()->display, XGContextFromGC(dc));

    if (font_struct != NULL)
	    h = font_struct->ascent;

    XDrawImageString(display.get_handle()->display,
	                 window, dc,
	                 x, y + h,
	                 message, len);
}


void dcos_TransTextOut(cDisplay &display, H_WND window, H_DC dc, int x, int y, char *message, unsigned int len)
{
    unsigned int h = 0;
    XFontStruct *font_struct;
    font_struct = XQueryFont(display.get_handle()->display, XGContextFromGC(dc));

    if (font_struct != NULL)
	    h = font_struct->ascent;

	XDrawString(display.get_handle()->display,
	            window, dc,
	            x, y + h,
	            message, len);
}



void dcos_Relese(cDisplay &display, H_WND window, H_DC dc)
{
	XFreeGC(display.get_handle()->display, dc);
}




void dcos_SetForegroundColor(cDisplay &display, H_WND window, H_DC dc, BYTE r, BYTE g, BYTE b)
{
	XColor color;
	color.red   = r << 8;
	color.green = g << 8;
	color.blue  = b << 8;
	XAllocColor(display.get_handle()->display,
	            DefaultColormap(display.get_handle()->display,
	                            display.get_handle()->screen_num),
	            &color);
	XSetForeground(display.get_handle()->display, dc, color.pixel);
}


void dcos_SetBackgroundColor(cDisplay &display, H_WND window, H_DC dc, BYTE r, BYTE g, BYTE b)
{
	XColor color;
	color.red   = r << 8;
	color.green = g << 8;
	color.blue  = b << 8;
	XAllocColor(display.get_handle()->display,
	            DefaultColormap(display.get_handle()->display,
	                            display.get_handle()->screen_num),
	            &color);
	XSetBackground(display.get_handle()->display, dc, color.pixel);
}




void dcos_FillRect(cDisplay &display, H_WND window, H_DC dc, int x1, int y1, int x2, int y2)
{
	XFillRectangle(display.get_handle()->display, window, dc, x1,y1, x2-x1, y2-y1);
}




void dcos_Draw(cDisplay &display, H_WND window, H_DC dc, int x, int y, cPixmap &id)
{
    XCopyArea(display.get_handle()->display, id.id, window, dc, 0, 0, id.width, id.height , x,y);
}

#endif
