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

/*
 * gwsPrecompiled.h
 *
 * The precompiled header of the GWS library. It includes the xStl precompiled
 * header and the GWS headers, so implementation files can include it first.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/xStlPrecompiled.h"

#include "GWS/application.h"
#include "GWS/button.h"
#include "GWS/caret.h"
#include "GWS/color.h"
#include "GWS/commands.h"
#include "GWS/dc.h"
#include "GWS/dcOs.h"
#include "GWS/display.h"
#include "GWS/displayOs.h"
#include "GWS/dockable.h"
#include "GWS/editbox.h"
#include "GWS/event.h"
#include "GWS/exception.h"
#include "GWS/font.h"
#include "GWS/gwsdef.h"
#include "GWS/hdc.h"
#include "GWS/hdisplay.h"
#include "GWS/hpixmap.h"
#include "GWS/hwnd.h"
#include "GWS/keyboardLayout.h"
#include "GWS/keycode.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/listbox.h"
#include "GWS/mainwnd.h"
//#include "GWS/menu.h"
#include "GWS/package.h"
#include "GWS/pixmap.h"
#include "GWS/pixmapControl.h"
#include "GWS/pixmapOs.h"
#include "GWS/point.h"
#include "GWS/rect.h"
#include "GWS/scrollbar.h"
#include "GWS/shape.h"
#include "GWS/shapedc.h"
#include "GWS/skin.h"
#include "GWS/textControl.h"
#include "GWS/view.h"
#include "GWS/viewport.h"
#include "GWS/wndOs.h"
#include "GWS/wnd.h"
