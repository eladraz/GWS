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


#ifndef __TBA_STL_GWS_WND_H_UNIXOS
#define __TBA_STL_GWS_WND_H_UNIXOS

/*
 * wnd_os.h
 *
 * Declare a standart function which used at the unix
 * enviroment system.
 */

/* Include files */
#include <X11/Xlib.h>
#include <xStl/types.h>
#include <xStl/string.h>
#include "app_unix_os.h"
#include "h_wnd.h"

#include <xStl/GWS/color.h>
#include <xStl/GWS/dcdef.h>





/*
 * wndos_CreateWindow
 *
 * Private function of the windows operation system.
 * Create a valid window with a message queue and
 * connect it to the cWnd class
 */
H_WND wndos_CreateWindow(cDisplay & display, cWnd * parent_object, cString & window_name, cRect & region, cColor background, DWORD flags, cWnd *thisWindow)
{
    /*
     * This implementation of the back-paint
     * at the Xlib library has preformace
     * problem. The cause to this problem
     * is unknown so meanwhile we remove
     * the BACK_PAINT option at the Xlib
     * library.
     */
    if (thisWindow->m_backPaint)
        thisWindow->m_backPaint = FALSE;
    /*EOChange*/


    H_WND  parent = parent_object->get_handle();
    Window win;
    XTextProperty windowName;
    unsigned int broder = 0;

    if (flags & GWS_WNDFLAGS_WINDOW_BORDER)
        broder = 1;

    XColor back_color;
    back_color.red   = background.R << 8;
    back_color.green = background.G << 8;
    back_color.blue  = background.B << 8;
    XAllocColor(display.get_handle()->display,
                DefaultColormap(display.get_handle()->display,
                                display.get_handle()->screen_num),
                &back_color);

    unsigned long        mask = 0;
    XSetWindowAttributes attributes;
    attributes.border_pixel      = BlackPixel(display.get_handle()->display, display.get_handle()->screen_num);
    attributes.background_pixel  = back_color.pixel;
    attributes.override_redirect = TRUE;

    if ((flags & GWS_WNDFLAGS_USEBACKGROUND) &&
        (!thisWindow->m_backPaint))
        mask|= CWBackPixel;


    /* The LINUX Windows-Manager don't support real transparenty */
    /* Instead we use the parent-picture. */
    if (thisWindow->isTransparent)
    {
        thisWindow->isTransparent = FALSE;
        thisWindow->isParentPicture = TRUE;
    }


    if (thisWindow->isParentPicture)
    {
        if (parent != RootWindow(display.get_handle()->display,
                                 display.get_handle()->screen_num))
        {
            /* Redraw the parent */
            cDC dc = parent_object->get_dc();
            parent_object->OnPaint(dc);
            XFlush(display.get_handle()->display);
        }

        XGCValues values;
        GC gc;
        gc = XCreateGC(display.get_handle()->display,
                       parent,
                       0,
                       &values);


        /* Create background pixmap match the background */
        PIXMAP pix = XCreatePixmap(display.get_handle()->display,
                                   parent,
                                   region.get_width(),
                                   region.get_height(),
                                   DefaultDepth(display.get_handle()->display, display.get_handle()->screen_num));
        XCopyArea(display.get_handle()->display,
                  parent, pix,
                  gc,
                  region.get_upper_left().get_x(), region.get_upper_left().get_y(),
                  region.get_width(), region.get_height(),
                  0,0);

        /* Only if there isnb't back-paint then */
        if (thisWindow->m_backPaint)
        {
            thisWindow->hHandleExtra.m_parent_image = pix;
        } else
        {
            mask|= CWBackPixmap;
            attributes.background_pixmap = pix;
        }
    }


    if (flags & GWS_WNDFLAGS_WINDOW_BORDER)
        mask|= CWBorderPixel;

    if (!(flags & GWS_WNDFLAGS_APPLICATION))
        mask|= CWOverrideRedirect;

    win = XCreateWindow(display.get_handle()->display,
                        parent,
                        region.get_upper_left().get_x(),
                        region.get_upper_left().get_y(),
                        region.get_width(),
                        region.get_height(),
                        broder,
                        CopyFromParent,
                        InputOutput,
                        CopyFromParent,
                        mask,
                        &attributes);

    if (win != H_WND_NULL)
    {
        /* Change window attributes */
        char *buffer = window_name.get_buffer();
        if (XStringListToTextProperty(&buffer, 1, &windowName) != 0)
        {
            XSetWMName(display.get_handle()->display,
                       win,
                       &windowName);
        } else
            TRACE(TRACE_VERY_HIGH, "Cannot allocate name for the window");

        /*
         * Change messages of the window
         * Create the window as input window
         * Tunnel the XEvent to the main window
         */
        XWMHints * hit;

        hit =  XAllocWMHints();

        hit->input = TRUE;
        hit->flags = InputHint;

        XSetWMHints(display.get_handle()->display,
                    win,
                    hit);


        /*
         * Since OnMouseMove should capture all mouse movment
         * it's takes a lot of time. Only class how implements
         * handler for the "OnMouseMove" will receive mouse grabing
         */
        unsigned int pointerMotionMask = 0;

        //
        // stupid g++ sais that
        // iso forbit this!!!
        //
        // How can I get the VTBL?
        //
        // if (thisWindow->OnMouseMove != cWnd::OnMouseMove)
            pointerMotionMask = PointerMotionMask; // PointerMotionHintMask


        XSelectInput(display.get_handle()->display,
                     win,
                     ExposureMask    | pointerMotionMask | StructureNotifyMask |
                     KeyPressMask    | FocusChangeMask   | EnterWindowMask     |
                     LeaveWindowMask | ButtonPressMask   | ButtonReleaseMask   |
                     SubstructureNotifyMask);
	}

	return win;
}




/*
 * void wndos_MakeExtraData(cWnd *window)
 *
 * Before the registration you must call this function
 */
void wndos_MakeExtraData(cWnd *window)
{
    if (window->m_backPaint)
    {
        /* Craete the back-painting */
        window->hHandleExtra.m_back_paint =
                     XCreatePixmap(window->hDisplay.get_handle()->display,
                                   window->get_handle(),
                                   window->m_saveRect.get_width(),
                                   window->m_saveRect.get_height(),
                                   DefaultDepth(window->hDisplay.get_handle()->display,
                                                window->hDisplay.get_handle()->screen_num));
    }
}



/*
 * void wndos_ResgiterWindowCallback(H_WND window, cWnd *object)
 *
 * Register the Callback messages for this window
 * to the GWS internal system.
 */
void wndos_ResgiterWindowCallback(cDisplay & display, H_WND window, cWnd *object)
{

	/* The GWS system is thread-safe protected by the */
	/* MUTEX of the Window-List                       */
	gws_Unix_OS_WND_LIST_MUTEX.lock();

	// Append the window
	gws_Unix_OS_WND_LIST.append(window, object);

	gws_Unix_OS_WND_LIST_MUTEX.unlock();


	// Map the window
	XMapWindow(display.get_handle()->display, window);
}




/*
 * void wndos_UnresgiterWindowCallback(H_WND window, cWnd *object)
 *
 * Deattach the window messages callback from the
 * cWnd object.
 */
void wndos_UnresgiterWindowCallback(cDisplay & display, H_WND window)
{

	XUnmapWindow(display.get_handle()->display, window);

	/* The GWS system is thread-safe protected by the */
	/* MUTEX of the Window-List                       */
	gws_Unix_OS_WND_LIST_MUTEX.lock();


	// Unregister the window
	// The window must be attach or OUT_OF_RANGE
	// exception will be send, this could be if
	// the user or the interface hasn't wrriten
	// in approporate mode.
	gws_Unix_OS_WND_LIST.remove(window);

	gws_Unix_OS_WND_LIST_MUTEX.unlock();
}






/*
 * wndos_DestoryWindow(cWnd * window)
 *
 * Destory the window.
 */
void wndos_DestoryWindow(cWnd* window)
{
    /* Free memory */
	XDestroyWindow(window->hDisplay.get_handle()->display, window->get_handle());

    /* The pixmap memory was earsed by calling the XDestroyWindow */
    if (window->m_backPaint)
    {
        if (window->isParentPicture)
        {
        }
    }
}



/*
 * wndos_Invalidate(H_WND window)
 *
 * Send Paint Message
 */
void wndos_Invalidate(cDisplay &disp, H_WND window, BOOL earse)
{
	if (earse)
	{
		XClearWindow(disp.get_handle()->display, window);
	}
	XClearArea(disp.get_handle()->display, window, 0,0,0,0, true);
    XFlush(disp.get_handle()->display);
}

void wndos_InvalidateRect(cDisplay & display, H_WND window,
						  unsigned int x1, unsigned int y1,
						  unsigned int x2, unsigned int y2, BOOL earse)
{
	XClearArea(display.get_handle()->display, window, x1,y1, x2-x1, y2-y1, false);
	XClearArea(display.get_handle()->display, window, x1,y1, x2-x1, y2-y1, true);
    XFlush(display.get_handle()->display);
}


/*
 * wndos_GetDesktopWindow(cDisplay &disp)
 *
 * Return the WINDOW of the desktop of
 * some display
 */
H_WND wndos_GetDesktopWindow(cDisplay &disp)
{
	return RootWindow(disp.get_handle()->display, disp.get_handle()->screen_num);
}





cString wndos_GetWindowName(cDisplay & display, H_WND window)
{
	XTextProperty windowName;
	char **list;
	int    count;
	XGetWMName(display.get_handle()->display, window, &windowName);

	XTextPropertyToStringList(&windowName, &list, &count);

	return cString(*list);
}

cRect wndos_GetWindowRect(cDisplay & display, H_WND wnd)
{
	cRect rect;
	Window root;
	int x,y;
	unsigned int width, height, broder, depth;
	XGetGeometry(display.get_handle()->display, wnd, &root,
	             &x, &y, &width, &height, &broder, &depth);

	rect = cRect(x, y , x + width, y + height);

	return rect;
}


cRect wndos_GetClientRect(cDisplay & display, H_WND wnd)
{
	cRect rect;
	Window root;
	int x,y;
	unsigned int width, height, broder, depth;
	XGetGeometry(display.get_handle()->display, wnd, &root,
	             &x, &y, &width, &height, &broder, &depth);

	rect = cRect(x, y , x + width - broder, y + height - broder);

	return rect;
}



/*
 * wndos_SetWindowName(cDisplay & display, H_WND window, cString name)
 *
 * Change the window name. Usually this cause the window
 * to change it's caption on the screen.
 */
void wndos_SetWindowName(cDisplay & display, H_WND window, cString name)
{
	XTextProperty windowName;
	char *buffer = name.get_buffer();
	if (XStringListToTextProperty(&buffer, 1, &windowName) != 0)
	{
		XSetWMName(display.get_handle()->display,
		           window,
		           &windowName);
	} else
		TRACE(TRACE_VERY_HIGH, "Cannot allocate name for the window");
}




void wndos_SetWindowRect(cDisplay & display, H_WND window, cRect rect)
{
    /*
     * NOT READY
     *
     * RE-CREATE BACK-PAINT PIXMAP.
     */
	XMoveResizeWindow(display.get_handle()->display, window,
	                  rect.get_upper_left().get_x(), rect.get_upper_left().get_y(),
	                  rect.get_width(), rect.get_height());
    XFlush(display.get_handle()->display);
}




void wndos_DefaultPaint(cDC &dc, cWnd *object)
{
    /* For back-painting, prepare the buffer */
    if (object->m_backPaint)
    {
         if (object->isParentPicture)
         {
             // Draw the back-paint.
             XCopyArea(object->hDisplay.get_handle()->display,
                       object->hHandleExtra.m_parent_image, dc.get_hwnd(),
                       dc.get_handle(),
                       0,0,
                       object->m_saveRect.get_width(), object->m_saveRect.get_height(),
                       0,0);
         } else
         {
             // Select the color
             XColor color;
             color.red   = object->hBackgound.R << 8;
             color.green = object->hBackgound.G << 8;
             color.blue  = object->hBackgound.B << 8;
             XAllocColor(object->hDisplay.get_handle()->display,
                     DefaultColormap(object->hDisplay.get_handle()->display,
        	                     object->hDisplay.get_handle()->screen_num),
        	         &color);
       	     XSetForeground(object->hDisplay.get_handle()->display, dc.get_handle(), color.pixel);

             // Fill the pixmap
             XFillRectangle(object->hDisplay.get_handle()->display,
                            dc.get_hwnd(), dc.get_handle(),
                            0,0, object->m_saveRect.get_width(), object->m_saveRect.get_height());
         }
    }
}


void wndos_SetFocus(cDisplay & display, H_WND window)
{
	XSetInputFocus(display.get_handle()->display,
	               window,
	               RevertToParent,
	               CurrentTime);
}



void wndos_SetCapture(cDisplay & display, H_WND window)
{
    /*
    XGrabPointer(display.get_handle()->display,
                 window,
                 TRUE,
                 ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                 GrabModeAsync,
                 GrabModeAsync,
                 None,
                 None,
                 CurrentTime);
    */
}

void wndos_ReleaseCapture(cDisplay & display, H_WND window)
{
    /*
    XUngrabPointer(display.get_handle()->display,
                   CurrentTime);
                   */
}



#endif
