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



#ifndef __TBA_STL_GWS_PIXMAP_H_UNIXOS
#define __TBA_STL_GWS_PIXMAP_H_UNIXOS

/*
 * h_pixamp.h
 *
 * OS implementation of the PIXMAP
 */



/* Include files */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <xStl/types.h>
#include <xStl/string.h>
#include <xStl/GWS/image.h>


/*
 * Declare the pixmap class
 *
 */
typedef Pixmap PIXMAP;


/*
 * void pixmapos_init(const cImage &image, PIXMAP &id)
 *
 * Generate the PIXMAP value which will be the "image"
 *
 * For now the pixmap with diffrent detph copyied using
 * extracting the color into "STD" colormap WITHOUT
 * any dithering. I am working over the dethering.
 */
void pixmapos_init(cImage &image, PIXMAP &id, cDisplay & display)
{
    XColor       color;
    RGBQUAD      rgb;
    unsigned int temp;
    unsigned int ccolor;
    BYTE         red_shift, blue_shift, green_shift;
    BYTE         rbits, gbits, bbits;


    XGCValues values;
    Drawable root       = RootWindow(display.get_handle()->display, display.get_handle()->screen_num);
    unsigned int Ddepth = DefaultDepth(display.get_handle()->display, display.get_handle()->screen_num);
	GC hGC = XCreateGC(display.get_handle()->display,
                       root,
                       0,
                       &values);

    /* Create compatible pixmap */
    id = XCreatePixmap(display.get_handle()->display,
                       root,
                       image.imageWidth,
                       image.imageHeight,
                       Ddepth);


    /* Translate the image */
    /* Yeh! I know it ugly, but I don't care. It's work!!   */
    char *data = new char[image.imageWidth * image.imageHeight * 5];
    XImage *timage = XCreateImage(display.get_handle()->display,
                                  DefaultVisual(display.get_handle()->display, display.get_handle()->screen_num),
                                  Ddepth, ZPixmap, 0, data, image.imageWidth, image.imageHeight, 32, image.imageWidth*4);

    cImage::iterator src = image.Begin();

    /* 24bit and 32bit depth */
    red_shift   = 16;
    blue_shift  = 0;
    green_shift = 8;
    rbits = gbits = bbits = 0;

    /* 16bpp format */
    if (Ddepth == 16)
    {
        red_shift   = 11;  // 5       <=> 5/5/6 bits per channel
        blue_shift  = 0;   // 5
        green_shift = 5;   // 6
	gbits = 2;
	rbits = bbits = 3;
    }

    /* 8bpp format */
    if (Ddepth == 8)
    {
        red_shift   = 5;   // 3       <=> 3/3/2 bits per channel
        blue_shift  = 0;   // 2
        green_shift = 2;   // 3
	rbits = gbits = 5;
	bbits = 6;
    }


    /* 1/2/4bpp format are unsupported!! */


    if (timage->bitmap_bit_order == MSBFirst)
    {
        temp = blue_shift;
        blue_shift = red_shift;
        red_shift  = temp;
    }

    /* Prepare the image */
    for (unsigned int y = 0; y < image.imageHeight; y++)
    for (unsigned int x = 0; x < image.imageWidth;  x++)
    {
        /* Get the pixel value */
        (*src).VALUE(rgb);
        ++src;

	rgb.rgbRed>>=   rbits;
	rgb.rgbBlue>>=  bbits;
	rgb.rgbGreen>>= gbits;

	ccolor = (rgb.rgbRed << red_shift) |
                 (rgb.rgbBlue << blue_shift) |
                 (rgb.rgbGreen << green_shift);

        /* Put the right color */
	XPutPixel(timage, x,y, ccolor);
    }


    /* Transper the image to the server */
    XPutImage(display.get_handle()->display, id, hGC, timage, 0,0, 0,0, image.imageWidth, image.imageHeight);
    XDestroyImage(timage);

    XFreeGC(display.get_handle()->display, hGC);
}


#endif
