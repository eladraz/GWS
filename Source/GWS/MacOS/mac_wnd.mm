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

#include "GWS/MacOS/macInternal.h"
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "GWS/application.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"
#include "GWS/wndOs.h"
#include "GWS/keycode.h"

/*
 * mac_wnd.mm
 *
 * macOS (Cocoa) implementation of cWndOs and of the window part of the
 * message loop: the NSWindow / GWSView classes, the back-buffer painting
 * and the translation of Cocoa events into the cWnd virtual callbacks.
 * See macInternal.h for the design.
 *
 * Coordinates: GWS uses an upper-left origin in points. GWSView is flipped,
 * and the top-level NSWindow frames are converted from the bottom-left
 * origin of the primary screen (macPrimaryScreenHeight).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

/////////////////////////////////////////////////////////////////////////////
// Cocoa classes

/*
 * The NSWindow of top-level windows. A borderless window cannot become key
 * by default, but GWS popups need the keyboard like Win32 WS_POPUP windows.
 */
@interface GWSWindow : NSWindow
@end

/*
 * Window delegate of a top-level window. Forwards the close and move/resize
 * notifications to the cMacWindow.
 */
@interface GWSWindowDelegate : NSObject <NSWindowDelegate>
{
@public
    cMacWindow* m_macWindow;
}
@end

/*
 * The view of a GWS window (the content view of a top-level window or a
 * subview of the parent window). Flipped so that the origin is upper-left.
 */
@interface GWSView : NSView <NSDraggingDestination>
{
@public
    cMacWindow* m_macWindow;
}
@end

/////////////////////////////////////////////////////////////////////////////
// Global state

// The desktop pseudo-window (created on demand)
static cMacWindow* g_macDesktop = NULL;
// The window holding the mouse capture (cWndOs::setCapture), or NULL
static cMacWindow* g_macCapture = NULL;
// The local event monitor which routes the mouse while captured
static id g_macCaptureMonitor = nil;

struct cMacSizeFrame
{
    cMacWindow* m_window;
    bool m_hasPending;
    guint m_pendingWidth;
    guint m_pendingHeight;
};

/////////////////////////////////////////////////////////////////////////////
// Helpers

/*
 * Run 'body' and report any GWS exception instead of letting it unwind
 * through the Cocoa run loop (which cannot handle C++ exceptions).
 */
template <typename F>
static void macGuard(F body)
{
    XSTL_TRY
    {
        body();
    }
    XSTL_CATCH(cException& e)
    {
        e.print();
    }
    XSTL_CATCH(...)
    {
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("Unknown exception in a window callback\n"));
    }
}

/* Round a Cocoa coordinate (points) to a GWS coordinate */
static gint macToGint(CGFloat value)
{
    return (gint)floor(value + 0.5);
}

/* Convert a cString to an NSString */
static NSString* macToNSString(const cString& text)
{
    uint length = text.length();
    const character* buffer = text.getBuffer();
    if ((length == 0) || (buffer == NULL))
        return @"";

    NSStringEncoding encoding = NSUTF8StringEncoding;
    if (sizeof(character) == 4)
        encoding = NSUTF32LittleEndianStringEncoding;
    else if (sizeof(character) == 2)
        encoding = NSUTF16LittleEndianStringEncoding;

    NSString* result = [[NSString alloc] initWithBytes:buffer
                                                length:length * sizeof(character)
                                              encoding:encoding];
    return (result != nil) ? result : @"";
}

/*
 * Convert a GWS rectangle in screen coordinates (upper-left origin) into a
 * Cocoa frame (bottom-left origin of the primary screen).
 */
static NSRect macGWSRectToScreen(const cRect& rect)
{
    CGFloat x = rect.getUpperLeft().getX();
    CGFloat y = rect.getUpperLeft().getY();
    CGFloat w = rect.getWidth();
    CGFloat h = rect.getHeight();
    return NSMakeRect(x, macPrimaryScreenHeight() - (y + h), w, h);
}

/* The inverse of macGWSRectToScreen */
static cRect macScreenRectToGWS(NSRect frame)
{
    gint left = macToGint(frame.origin.x);
    gint top = macToGint(macPrimaryScreenHeight() - (frame.origin.y + frame.size.height));
    gint right = left + macToGint(frame.size.width);
    gint bottom = top + macToGint(frame.size.height);
    return cRect(left, top, right, bottom);
}

/* The rectangle of 'w' relative to the screen (GWS coordinates) */
static cRect macScreenRect(cMacWindow* w)
{
    if (w->m_isDesktop)
    {
        CGSize size = macMainScreenSize();
        return cRect(0, 0, macToGint(size.width), macToGint(size.height));
    }
    if (w->m_window != nil)
        return macScreenRectToGWS(w->m_window.frame);
    if ((w->m_view != nil) && (w->m_view.window != nil))
    {
        NSRect rect = [w->m_view convertRect:w->m_view.bounds toView:nil];
        rect = [w->m_view.window convertRectToScreen:rect];
        return macScreenRectToGWS(rect);
    }
    return cRect(0, 0, 0, 0);
}

/* The rectangle of 'w' relative to its parent (GWS coordinates) */
static cRect macParentRect(cMacWindow* w)
{
    if ((w->m_window != nil) || (w->m_view == nil))
        return macScreenRect(w);

    NSRect frame = w->m_view.frame;
    gint left = macToGint(frame.origin.x);
    gint top = macToGint(frame.origin.y);
    return cRect(left, top,
                 left + macToGint(frame.size.width),
                 top + macToGint(frame.size.height));
}

/////////////////////////////////////////////////////////////////////////////
// Mouse and keyboard dispatch

enum macMouseKind
{
    macMouseDown,
    macMouseDoubleDown,
    macRightMouseDown,
    macMouseUp,
    macMouseMove
};

static uint32 macMouseFlags(NSEventModifierFlags modifiers)
{
    uint32 flags = 0;
    // Command-click is the mouse form of Control-click on other systems.
    if (modifiers & (NSEventModifierFlagControl | NSEventModifierFlagCommand))
        flags |= cWnd::ControlDown;
    if (modifiers & NSEventModifierFlagShift)
        flags |= cWnd::ShiftDown;
    return flags;
}

/*
 * Dispatch a mouse event to the window. 'local' is the point in the window
 * view coordinates (points, upper-left origin); the scrolling is added as the
 * Win32 backend does.
 */
static void macDispatchMouse(cMacWindow* w,
                             macMouseKind kind,
                             uint32 flags,
                             NSPoint local)
{
    cWnd* object = w->m_object;
    if ((object == NULL) || w->m_isDestroyed)
        return;

    cPoint point(macToGint(local.x) + object->getScrollX(),
                 macToGint(local.y) + object->getScrollY());

    switch (kind)
    {
    case macMouseDown:
        macGuard([=] { object->onLButtonDown(flags, point); });
        break;
    case macRightMouseDown:
        macGuard([=] { object->onRButtonDown(flags, point); });
        break;
    case macMouseDoubleDown:
        macGuard([=] { object->onLButtonDoubleDown(flags, point); });
        break;
    case macMouseUp:
        macGuard([=] { object->onLButtonUp(flags, point); });
        break;
    case macMouseMove:
        macGuard([=] { object->onMouseMove(flags, point); });
        break;
    }
}

static void macDispatchEnter(cMacWindow* w, bool entered)
{
    cWnd* object = w->m_object;
    if ((object == NULL) || w->m_isDestroyed)
        return;

    if (entered)
        macGuard([=] { object->onEnter(); });
    else
        macGuard([=] { object->onLeave(); });
}

static void macDispatchFocus(cMacWindow* w, bool focusIn)
{
    cWnd* object = w->m_object;
    if ((object == NULL) || w->m_isDestroyed)
        return;

    if (focusIn)
        macGuard([=] { object->onFocusIn(); });
    else
        macGuard([=] { object->onFocusOut(); });
}

static uint32 macKeyFlags(cMacWindow* w)
{
    uint32 flags = 0;
    if (w->m_extra.m_isControlDown)
        flags |= cWnd::ControlDown;
    if (w->m_extra.m_isShiftDown)
        flags |= cWnd::ShiftDown;
    return flags;
}

/* Copy the modifier keys state from Cocoa into the window (no callbacks) */
static void macUpdateModifiers(cMacWindow* w, NSEventModifierFlags modifiers)
{
    w->m_extra.m_isShiftDown = (modifiers & NSEventModifierFlagShift) != 0;
    w->m_extra.m_isAltDown = (modifiers & NSEventModifierFlagOption) != 0;
    w->m_extra.m_isControlDown = (modifiers & NSEventModifierFlagControl) != 0;
}

static void macDispatchChar(cMacWindow* w, uint32 flags, gchar key)
{
    cWnd* object = w->m_object;
    if ((object == NULL) || w->m_isDestroyed)
        return;
    macGuard([=] { object->onChar(flags, key); });
}

/*
 * Map the keys which Win32 reports through WM_KEYDOWN (and not WM_CHAR) to
 * GWS codes. Other keys are translated from their characters.
 * The key codes are the Carbon virtual key codes (HIToolbox kVK_*).
 */
static bool macSpecialKey(unsigned short keyCode, gchar& key)
{
    switch (keyCode)
    {
    case 0x7B: key = GWS_VK_LEFT;     return true;   // kVK_LeftArrow
    case 0x7C: key = GWS_VK_RIGHT;    return true;   // kVK_RightArrow
    case 0x7D: key = GWS_VK_DOWN;     return true;   // kVK_DownArrow
    case 0x7E: key = GWS_VK_UP;       return true;   // kVK_UpArrow
    case 0x75: key = GWS_VK_DELETE;   return true;   // kVK_ForwardDelete
    case 0x73: key = GWS_VK_HOME;     return true;   // kVK_Home
    case 0x77: key = GWS_VK_END;      return true;   // kVK_End
    case 0x74: key = GWS_VK_PAGEUP;   return true;   // kVK_PageUp
    case 0x79: key = GWS_VK_PAGEDOWN; return true;   // kVK_PageDown
    case 0x33: key = GWS_VK_BACK;     return true;   // kVK_Delete (backspace)
    case 0x24: key = GWS_VK_RETURN;   return true;   // kVK_Return
    case 0x4C: key = GWS_VK_RETURN;   return true;   // kVK_ANSI_KeypadEnter
    case 0x30: key = GWS_VK_TAB;      return true;   // kVK_Tab
    case 0x35: key = GWS_VK_ESCAPE;   return true;   // kVK_Escape
    case 0x67: key = GWS_VK_F11;      return true;   // kVK_F11
    default:   return false;
    }
}

/////////////////////////////////////////////////////////////////////////////
// Mouse capture

static void macReleaseCapture()
{
    g_macCapture = NULL;
    if (g_macCaptureMonitor != nil)
    {
        [NSEvent removeMonitor:g_macCaptureMonitor];
        g_macCaptureMonitor = nil;
    }
}

/*
 * Local event monitor installed by cWndOs::setCapture. The mouse events are
 * sent to the captured window (converted to its view coordinates) and
 * consumed, so no other window sees them until the capture is released.
 */
static NSEvent* macRouteCapturedEvent(NSEvent* event)
{
    cMacWindow* w = g_macCapture;
    if ((w == NULL) || (w->m_view == nil) || (w->m_view.window == nil))
        return event;

    // The location of the event itself (queued and synthetic events may differ
    // from the current mouse position returned by [NSEvent mouseLocation])
    NSPoint windowPoint = [event locationInWindow];
    NSWindow* source = [event window];
    if ((source != nil) && (source != w->m_view.window))
    {
        NSRect screenRect = [source convertRectToScreen:NSMakeRect(windowPoint.x, windowPoint.y, 0, 0)];
        windowPoint = [w->m_view.window convertRectFromScreen:screenRect].origin;
    }
    NSPoint local = [w->m_view convertPoint:windowPoint fromView:nil];

    switch ([event type])
    {
    case NSEventTypeLeftMouseDown:
        macDispatchMouse(w,
                         ([event clickCount] == 2) ? macMouseDoubleDown : macMouseDown,
                         macMouseFlags([event modifierFlags]), local);
        break;
    case NSEventTypeRightMouseDown:
        macDispatchMouse(w, macRightMouseDown, macMouseFlags([event modifierFlags]), local);
        break;
    case NSEventTypeLeftMouseUp:
        macDispatchMouse(w, macMouseUp, macMouseFlags([event modifierFlags]), local);
        break;
    case NSEventTypeLeftMouseDragged:
    case NSEventTypeMouseMoved:
        macDispatchMouse(w, macMouseMove, macMouseFlags([event modifierFlags]), local);
        break;
    default:
        return event;
    }
    return nil;
}

/////////////////////////////////////////////////////////////////////////////
// Window life-cycle

/*
 * The window is gone (closed by the user or by cWndOs::destroyWindow).
 * Dispatch onDestroy once and terminate the application if this was the
 * main window. The cMacWindow itself stays alive until destroyWindow.
 */
/* Stop every timer of 'w' (cWndOs::setTimer) */
static void macKillTimers(cMacWindow* w)
{
    NSMutableDictionary* timers = w->m_timers;
    w->m_timers = nil;
    for (NSTimer* timer in [timers allValues])
        [timer invalidate];
}

static void macMarkDestroyed(cMacWindow* w)
{
    if (w->m_isDestroyed)
        return;
    w->m_isDestroyed = true;
    macKillTimers(w);

    // Everything that needs 'w' is done before onDestroy: the callback may
    // delete the cWnd, which frees 'w' (see cWndOs::destroyWindow).
    if (g_macCapture == w)
        macReleaseCapture();

    cApplication* app = cApplication::getApp();
    bool isMain = (app != NULL) && (app->m_mainWindow != NULL) &&
                  (app->m_mainWindow->getHandle() == w);

    cWnd* object = w->m_object;
    if (object != NULL)
        macGuard([=] { object->onDestroy(); });

    if (isMain)
        macStopApplication();
}

/* Free the cMacWindow and the Cocoa objects it owns */
static void macFreeWindow(cMacWindow* w)
{
    if (g_macCapture == w)
        macReleaseCapture();

    if (w->m_sizeDispatch != NULL)
        ((cMacSizeFrame*)w->m_sizeDispatch)->m_window = NULL;

    // Keep the Cocoa objects alive until the end of the current event, since
    // this may be called from one of their own methods.
    __autoreleasing GWSView* keepView = w->m_view;
    __autoreleasing NSWindow* keepWindow = w->m_window;
    __autoreleasing id keepDelegate = w->m_delegate;
    (void)keepDelegate;

    // Stop the callbacks from reaching the window being freed
    if (keepView != nil)
        keepView->m_macWindow = NULL;

    if (keepDelegate != nil)
        ((GWSWindowDelegate*)keepDelegate)->m_macWindow = NULL;

    if (keepWindow != nil)
    {
        [keepWindow setDelegate:nil];
        [keepWindow setContentView:nil];
        [keepWindow orderOut:nil];
        [keepWindow close];
    }
    if (keepView != nil)
        [keepView removeFromSuperview];

    macKillTimers(w);
    w->m_view = nil;
    w->m_window = nil;
    w->m_delegate = nil;

    if (w->m_backBuffer != NULL)
    {
        CGContextRelease(w->m_backBuffer);
        w->m_backBuffer = NULL;
    }
    if (w->m_parentImage != NULL)
    {
        CGImageRelease(w->m_parentImage);
        w->m_parentImage = NULL;
    }
    delete w;
}

/* Copy the picture under 'region' of 'parent' (GWS_WNDFLAGS_PARENT_IMAGE) */
static void macSnapshotParent(cMacWindow* parent, const cRect& region, cMacWindow* child)
{
    if (parent->m_backBuffer == NULL)
        return;

    CGFloat scale = (parent->m_scale > 0) ? parent->m_scale : 1;
    CGImageRef full = CGBitmapContextCreateImage(parent->m_backBuffer);
    if (full == NULL)
        return;

    CGRect rect = CGRectMake(region.getUpperLeft().getX() * scale,
                             region.getUpperLeft().getY() * scale,
                             region.getWidth() * scale,
                             region.getHeight() * scale);
    child->m_parentImage = CGImageCreateWithImageInRect(full, rect);
    CGImageRelease(full);
}

/* Paint the window: clear the back-buffer and dispatch onPaint */
struct macDcScope
{
    cMacDC* m_dc;

    macDcScope(cMacDC* dc) : m_dc(dc)
    {
    }

    ~macDcScope()
    {
        cMacDC::destroy(m_dc);
    }
};

static void macPaint(cMacWindow* w)
{
    cWnd* object = w->m_object;

    macGuard([&] {
        cMacDC* handle = cMacDC::create(w);
        macDcScope scope(handle);

        if (w->m_useBackground)
        {
            CGFloat red, green, blue;
            macColorToRGB(w->m_background, red, green, blue);
            CGContextSetRGBFillColor(handle->m_context, red, green, blue, 1.0);
            CGContextFillRect(handle->m_context,
                              CGRectMake(0, 0,
                                         w->m_backWidth / w->m_scale,
                                         w->m_backHeight / w->m_scale));
        }
        else
        {
            // Without a background the window is transparent: start from an
            // empty (clear) buffer, so the parent view shows through and the
            // previous content (e.g. erased text) doesn't stay.
            CGContextClearRect(handle->m_context,
                               CGRectMake(0, 0,
                                          w->m_backWidth / w->m_scale,
                                          w->m_backHeight / w->m_scale));
        }

        cDC dc(object->getDisplay(), w, handle,
               object->getScrollX(), object->getScrollY());
        object->onPaint(dc);
    });
}

/* Propagate a frame change of the view or the window to the cWnd cache */
static void macSyncRect(cMacWindow* w)
{
    if ((w == NULL) || (w->m_object == NULL) || w->m_isDestroyed)
        return;
    cWndOs::changeBackPaintWindow(w->m_object);
}

/* Dispatch size changes once, serializing any resize caused by onSize(). */
static void macDispatchSize(cMacWindow* w, guint width, guint height)
{
    if ((w == NULL) || (w->m_object == NULL) || w->m_isDestroyed)
        return;
    if ((w->m_lastSizeWidth == width) && (w->m_lastSizeHeight == height))
        return;

    w->m_lastSizeWidth = width;
    w->m_lastSizeHeight = height;
    cWnd* object = w->m_object;
    cMacSizeFrame* active = (cMacSizeFrame*)w->m_sizeDispatch;
    if (active != NULL)
    {
        active->m_hasPending = true;
        active->m_pendingWidth = width;
        active->m_pendingHeight = height;
        return;
    }

    cMacSizeFrame frame;
    frame.m_window = w;
    frame.m_hasPending = false;
    frame.m_pendingWidth = 0;
    frame.m_pendingHeight = 0;
    w->m_sizeDispatch = &frame;

    do
    {
        frame.m_hasPending = false;
        cMacWindow* liveWindow = frame.m_window;
        if ((liveWindow == NULL) || liveWindow->m_isDestroyed ||
            (liveWindow->m_object != object))
        {
            break;
        }

        macGuard([=] { object->onSize(width, height); });

        // macFreeWindow clears frame.m_window before freeing the window. After
        // onSize, consult only this stack frame until that lifetime check.
        if (frame.m_window == NULL || !frame.m_hasPending ||
            ((frame.m_pendingWidth == width) &&
             (frame.m_pendingHeight == height)))
        {
            break;
        }
        width = frame.m_pendingWidth;
        height = frame.m_pendingHeight;
    }
    while (frame.m_window != NULL);

    if (frame.m_window != NULL)
        frame.m_window->m_sizeDispatch = NULL;
}

/////////////////////////////////////////////////////////////////////////////
// NSWindow / NSView implementations

@implementation GWSWindow

- (BOOL)canBecomeKeyWindow
{
    return YES;
}

@end

@implementation GWSWindowDelegate

- (BOOL)windowShouldClose:(NSWindow*)sender
{
    cMacWindow* w = m_macWindow;
    if ((w == NULL) || w->m_isDestroyed || (w->m_object == NULL))
        return YES;

    // Keep both Cocoa objects alive while the callback runs. It may close and
    // destroy this window; in that case macFreeWindow clears m_macWindow and
    // the original close request must not close it a second time.
    GWSWindowDelegate* delegate = self;
    NSWindow* window = sender;
    cWnd* object = w->m_object;
    macGuard([=] { object->onCloseRequest(); });
    return (delegate->m_macWindow == w) && ([window delegate] == delegate);
}

- (void)windowWillClose:(NSNotification*)notification
{
    if (m_macWindow != NULL)
        macMarkDestroyed(m_macWindow);
}

- (void)windowDidResize:(NSNotification*)notification
{
    cMacWindow* w = m_macWindow;
    macSyncRect(w);
    if ((w != NULL) && (w->m_view != nil))
    {
        NSRect bounds = [w->m_view bounds];
        macDispatchSize(w, (guint)macToGint(bounds.size.width),
                        (guint)macToGint(bounds.size.height));
    }
}

- (void)windowDidMove:(NSNotification*)notification
{
    macSyncRect(m_macWindow);
}

@end

static NSArray* macDropURLs(NSPasteboard* pasteboard)
{
    NSArray* urls = [pasteboard readObjectsForClasses:@[[NSURL class]]
                                              options:@{NSPasteboardURLReadingFileURLsOnlyKey: @NO}];
    if ([urls count] != 0)
        return urls;

    // Older drag sources may only publish the legacy filename list.
    NSArray* paths = [pasteboard propertyListForType:NSFilenamesPboardType];
    if ([paths count] == 0)
        return @[];

    NSMutableArray* fileURLs = [NSMutableArray arrayWithCapacity:[paths count]];
    for (id path in paths)
    {
        if ([path isKindOfClass:[NSString class]])
        {
            NSURL* url = [NSURL fileURLWithPath:[path stringByStandardizingPath]];
            if (url != nil)
                [fileURLs addObject:url];
        }
    }
    return fileURLs;
}

@implementation GWSView

- (BOOL)isFlipped
{
    return YES;
}

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent*)event
{
    return YES;
}

- (void)updateTrackingAreas
{
    for (NSTrackingArea* area in [self trackingAreas])
        [self removeTrackingArea:area];

    NSTrackingAreaOptions options = NSTrackingMouseEnteredAndExited |
                                    NSTrackingMouseMoved |
                                    NSTrackingActiveAlways |
                                    NSTrackingInVisibleRect;
    NSTrackingArea* area = [[NSTrackingArea alloc] initWithRect:[self bounds]
                                                        options:options
                                                          owner:self
                                                       userInfo:nil];
    [self addTrackingArea:area];
    [super updateTrackingAreas];
}

- (void)setFrameSize:(NSSize)newSize
{
    [super setFrameSize:newSize];
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;

    // Same as WM_SIZE in the Win32 backend
    w->ensureBackBuffer();
    w->m_isDirty = true;
    [self setNeedsDisplay:YES];
    macSyncRect(w);

    NSRect bounds = [self bounds];
    macDispatchSize(w, (guint)macToGint(bounds.size.width),
                    (guint)macToGint(bounds.size.height));
}

- (void)viewDidChangeBackingProperties
{
    [super viewDidChangeBackingProperties];
    if (m_macWindow == NULL)
        return;
    m_macWindow->ensureBackBuffer();
    m_macWindow->m_isDirty = true;
    [self setNeedsDisplay:YES];
}

- (void)drawRect:(NSRect)dirtyRect
{
    cMacWindow* w = m_macWindow;
    if ((w == NULL) || w->m_isDesktop)
        return;

    w->ensureBackBuffer();
    if (w->m_backBuffer == NULL)
        return;

    if (w->m_isDirty && (w->m_object != NULL) && !w->m_isDestroyed)
    {
        w->m_isDirty = false;
        macPaint(w);

        // onPaint may have destroyed the window
        w = m_macWindow;
        if ((w == NULL) || (w->m_backBuffer == NULL))
            return;
    }

    CGContextRef target = [[NSGraphicsContext currentContext] CGContext];
    if (target == NULL)
        return;

    // Blit the back-buffer. The view is flipped, so the image is flipped back.
    CGImageRef image = CGBitmapContextCreateImage(w->m_backBuffer);
    if (image != NULL)
    {
        NSRect bounds = [self bounds];
        CGContextSaveGState(target);
        CGContextTranslateCTM(target, 0, bounds.size.height);
        CGContextScaleCTM(target, 1.0, -1.0);
        CGContextDrawImage(target,
                           CGRectMake(0, 0, bounds.size.width, bounds.size.height),
                           image);
        CGContextRestoreGState(target);
        CGImageRelease(image);
    }
}

- (void)mouseDown:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;
    NSPoint local = [self convertPoint:[event locationInWindow] fromView:nil];
    macDispatchMouse(w,
                     ([event clickCount] == 2) ? macMouseDoubleDown : macMouseDown,
                     macMouseFlags([event modifierFlags]), local);
}

- (void)rightMouseDown:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;
    NSPoint local = [self convertPoint:[event locationInWindow] fromView:nil];
    macDispatchMouse(w, macRightMouseDown, macMouseFlags([event modifierFlags]), local);
}

- (void)mouseUp:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;
    NSPoint local = [self convertPoint:[event locationInWindow] fromView:nil];
    macDispatchMouse(w, macMouseUp, macMouseFlags([event modifierFlags]), local);
}

- (void)mouseDragged:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;
    NSPoint local = [self convertPoint:[event locationInWindow] fromView:nil];
    macDispatchMouse(w, macMouseMove, macMouseFlags([event modifierFlags]), local);
}

- (void)mouseMoved:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;
    NSPoint local = [self convertPoint:[event locationInWindow] fromView:nil];
    macDispatchMouse(w, macMouseMove, macMouseFlags([event modifierFlags]), local);
}

- (void)mouseEntered:(NSEvent*)event
{
    // While the mouse is captured the window does not get enter/leave
    if ((m_macWindow != NULL) && (g_macCapture == NULL))
        macDispatchEnter(m_macWindow, true);
}

- (void)mouseExited:(NSEvent*)event
{
    if ((m_macWindow != NULL) && (g_macCapture == NULL))
        macDispatchEnter(m_macWindow, false);
}

- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender
{
    cMacWindow* w = m_macWindow;
    if ((w == NULL) || w->m_isDestroyed || (w->m_object == NULL))
        return NSDragOperationNone;

    return ([macDropURLs([sender draggingPasteboard]) count] != 0) ?
           NSDragOperationCopy : NSDragOperationNone;
}

- (NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)sender
{
    return [self draggingEntered:sender];
}

- (BOOL)prepareForDragOperation:(id<NSDraggingInfo>)sender
{
    return [macDropURLs([sender draggingPasteboard]) count] != 0;
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender
{
    cMacWindow* w = m_macWindow;
    if ((w == NULL) || w->m_isDestroyed || (w->m_object == NULL))
        return NO;

    NSArray* urls = macDropURLs([sender draggingPasteboard]);
    NSMutableString* uriText = [NSMutableString string];
    for (NSURL* url in urls)
    {
        NSURL* absoluteURL = [url absoluteURL];
        NSString* uri = [absoluteURL absoluteString];
        if ((uri == nil) || ([uri length] == 0) || ([absoluteURL scheme] == nil))
            continue;
        if ([uriText length] != 0)
            [uriText appendString:@"\n"];
        [uriText appendString:uri];
    }
    if ([uriText length] == 0)
        return NO;

    cWnd* object = w->m_object;
    cString uriList;
    for (NSUInteger i = 0; i < [uriText length]; i++)
        uriList += (character)[uriText characterAtIndex:i];
    bool accepted = false;
    macGuard([&] { accepted = object->onDrop(uriList); });
    return accepted ? YES : NO;
}

- (void)keyDown:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;

    // F11 toggles fullscreen; holding it should not dispatch repeated presses.
    if (([event keyCode] == 0x67) && [event isARepeat])
        return;

    macUpdateModifiers(w, [event modifierFlags]);
    uint32 flags = macKeyFlags(w);

    gchar special = 0;
    if (macSpecialKey([event keyCode], special))
    {
        macDispatchChar(w, flags, special);
        return;
    }

    NSString* text = [event characters];
    for (NSUInteger i = 0; i < [text length]; i++)
    {
        unichar c = [text characterAtIndex:i];
        // NSEvent uses the Unicode private area for the function keys
        if ((c >= 0xF700) && (c <= 0xF8FF))
            continue;
        macDispatchChar(w, flags, (gchar)c);
    }
}

// Only the focused view gets a chance to consume the key equivalent.
- (BOOL)performKeyEquivalent:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w && w->m_object && !w->m_isDestroyed && self.window.firstResponder == self &&
        ([event modifierFlags] & NSEventModifierFlagCommand))
    {
        NSString* text = [event charactersIgnoringModifiers];
        if ([text length] == 1)
        {
            bool handled = false;
            macGuard([&] { handled = w->m_object->onShortcut([text characterAtIndex:0]); });
            if (handled) return YES;
        }
    }
    return [super performKeyEquivalent:event];
}

- (void)scrollWheel:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (!w || !w->m_object || w->m_isDestroyed) return;
    CGFloat scale = [event hasPreciseScrollingDeltas] ? 1.0 : 48.0;
    gint pixels = macToGint(-[event scrollingDeltaY] * scale);
    if (pixels) macGuard([=] { w->m_object->onMouseWheel(pixels); });
}

- (void)flagsChanged:(NSEvent*)event
{
    cMacWindow* w = m_macWindow;
    if (w == NULL)
        return;

    // Like WM_KEYDOWN of VK_SHIFT / VK_CONTROL / VK_MENU: report the press
    uint32 flags = macKeyFlags(w);
    NSEventModifierFlags modifiers = [event modifierFlags];

    bool shift = (modifiers & NSEventModifierFlagShift) != 0;
    if (shift && !w->m_extra.m_isShiftDown)
        macDispatchChar(w, flags, GWS_VK_SHIFT);
    bool control = (modifiers & NSEventModifierFlagControl) != 0;
    if (control && !w->m_extra.m_isControlDown)
        macDispatchChar(w, flags, GWS_VK_CONTROL);
    bool alt = (modifiers & NSEventModifierFlagOption) != 0;
    if (alt && !w->m_extra.m_isAltDown)
        macDispatchChar(w, flags, GWS_VK_ALT);

    macUpdateModifiers(w, modifiers);
}

- (BOOL)becomeFirstResponder
{
    BOOL accepted = [super becomeFirstResponder];
    if (accepted && (m_macWindow != NULL))
        macDispatchFocus(m_macWindow, true);
    return accepted;
}

- (BOOL)resignFirstResponder
{
    BOOL accepted = [super resignFirstResponder];
    if (accepted && (m_macWindow != NULL))
        macDispatchFocus(m_macWindow, false);
    return accepted;
}

@end

/////////////////////////////////////////////////////////////////////////////
// cMacWindow

void cMacWindow::ensureBackBuffer()
{
    // The desktop (and a window without a view or with an empty view) gets a
    // 1x1 scratch buffer. A DC on it is still useful for text measurement,
    // like Win32 GetDC(GetDesktopWindow()); anything drawn is discarded.
    CGFloat scale = 1.0;
    uint32 width = 1;
    uint32 height = 1;
    if (!m_isDesktop && (m_view != nil))
    {
        NSRect bounds = [m_view bounds];
        if (m_view.window != nil)
            scale = m_view.window.backingScaleFactor;
        else if ([NSScreen mainScreen] != nil)
            scale = [NSScreen mainScreen].backingScaleFactor;
        if (scale <= 0)
            scale = 1.0;

        width = (uint32)ceil(bounds.size.width * scale);
        height = (uint32)ceil(bounds.size.height * scale);
        if ((width == 0) || (height == 0))
        {
            scale = 1.0;
            width = 1;
            height = 1;
        }
    }
    if ((m_backBuffer != NULL) && (m_scale == scale) &&
        (m_backWidth == width) && (m_backHeight == height))
    {
        return;
    }

    if (m_backBuffer != NULL)
    {
        CGContextRelease(m_backBuffer);
        m_backBuffer = NULL;
    }

    m_scale = scale;
    m_backWidth = width;
    m_backHeight = height;
    // The new bitmap has no content, so the window must be painted again
    m_isDirty = true;

    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
    CGContextRef context = CGBitmapContextCreate(NULL, width, height, 8, 0,
                                                 colorSpace,
                                                 kCGBitmapByteOrder32Little |
                                                 kCGImageAlphaPremultipliedFirst);
    CGColorSpaceRelease(colorSpace);
    if (context == NULL)
    {
        m_backWidth = 0;
        m_backHeight = 0;
        return;
    }

    CGContextClearRect(context, CGRectMake(0, 0, width, height));

    // GWS coordinates: upper-left origin, in points (not pixels)
    CGContextTranslateCTM(context, 0, height);
    CGContextScaleCTM(context, scale, -scale);

    m_backBuffer = context;
}

void macWindowNeedsDisplay(cMacWindow* window)
{
    if ((window == NULL) || window->m_isDesktop || (window->m_view == nil))
        return;
    [window->m_view setNeedsDisplay:YES];
}

/////////////////////////////////////////////////////////////////////////////
// cWndOs

H_WND cWndOs::createWindow(const cDisplay&   display,
                           const cWnd*       parentObject,
                           const cString&    windowName,
                           const cRect&      region,
                           const cColor&     background,
                           cWnd::WindowFlags flags,
                           cWnd*             thisWindow)
{
    cMacWindow* parent = parentObject->getHandle();
    if (parent == NULL)
        return H_WND_NULL;

    // Like Win32: application windows and the children of the desktop are
    // top-level windows, anything else is a view inside the parent.
    bool isApplication = (flags & cWnd::GWS_WNDFLAGS_APPLICATION) != 0;
    bool isTopLevel = parent->m_isDesktop || isApplication;
    if (!isTopLevel && (parent->m_view == nil))
        return H_WND_NULL;

    cMacWindow* w = new cMacWindow();
    w->m_object = thisWindow;
    w->m_name = windowName;
    w->m_isDesktop = false;
    w->m_useBackground = (flags & cWnd::GWS_WNDFLAGS_USEBACKGROUND) != 0;
    w->m_background = GWS_RGB(background.getRedChannel(),
                              background.getGreenChannel(),
                              background.getBlueChannel());
    w->m_scale = 1.0;
    w->m_lastSizeWidth = 0;
    w->m_lastSizeHeight = 0;
    w->m_sizeDispatch = NULL;

    if (isTopLevel)
    {
        NSUInteger style = NSWindowStyleMaskBorderless;
        if (isApplication)
        {
            style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                    NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
        }

        NSRect frame = macGWSRectToScreen(region);
        NSRect content = [NSWindow contentRectForFrameRect:frame styleMask:style];

        GWSWindow* window = [[GWSWindow alloc] initWithContentRect:content
                                                         styleMask:style
                                                           backing:NSBackingStoreBuffered
                                                             defer:NO];
        [window setReleasedWhenClosed:NO];
        [window setAcceptsMouseMovedEvents:YES];
        [window setTitle:macToNSString(windowName)];

        GWSView* view = [[GWSView alloc] initWithFrame:NSMakeRect(0, 0,
                                                                  content.size.width,
                                                                  content.size.height)];
        view->m_macWindow = w;
        [window setContentView:view];
        [window setInitialFirstResponder:view];

        GWSWindowDelegate* delegate = [[GWSWindowDelegate alloc] init];
        delegate->m_macWindow = w;
        [window setDelegate:delegate];

        w->m_window = window;
        w->m_view = view;
        w->m_delegate = delegate;

        // An application window owned by a window moves with it
        if (!parent->m_isDesktop && (parent->m_view != nil))
        {
            NSWindow* owner = [parent->m_view window];
            if (owner != nil)
                [owner addChildWindow:window ordered:NSWindowAbove];
        }

        [window makeKeyAndOrderFront:nil];
    }
    else
    {
        // Child window: a subview of the parent view, region is parent-relative
        NSRect local = NSMakeRect(region.getUpperLeft().getX(),
                                  region.getUpperLeft().getY(),
                                  region.getWidth(),
                                  region.getHeight());
        GWSView* view = [[GWSView alloc] initWithFrame:local];
        view->m_macWindow = w;
        [parent->m_view addSubview:view];
        w->m_view = view;
        w->m_parent = parent;

        if (flags & cWnd::GWS_WNDFLAGS_PARENT_IMAGE)
            macSnapshotParent(parent, region, w);
    }

    return w;
}

void cWndOs::makeExtraData(cWnd *window)
{
    cMacWindow* w = window->getHandle();
    if (w != NULL)
        w->ensureBackBuffer();
}

void cWndOs::registerWindowCallback(const cDisplay & display,
                                    H_WND window,
                                    cWnd *object)
{
    if (window == NULL)
        return;

    // The events can flow from now on, the onCreate comes after registration
    window->m_object = object;
    if (window->m_view != nil)
    {
        NSRect bounds = [window->m_view bounds];
        window->m_lastSizeWidth = (guint)macToGint(bounds.size.width);
        window->m_lastSizeHeight = (guint)macToGint(bounds.size.height);
    }
    object->onCreate();
    object->m_isCreated = true;
}

void cWndOs::unregisterWindowCallback(const cDisplay & display,
                                      H_WND window)
{
    // cWnd::close calls destroyWindow first, so 'window' is usually NULL here
    if (window != NULL)
        window->m_object = NULL;
}

void cWndOs::destroyWindow(cWnd* window)
{
    cMacWindow* w = window->getHandle();
    if ((w == NULL) || w->m_isDesktop)
        return;

    if (w->m_isDestroying)
    {
        // Re-entered from onDestroy (cWnd::close() or ~cWnd() called again).
        // The outer call still uses 'w', so only mark it here.
        // 'window' is alive here (it is the cWnd executing close()), so the
        // handle can be cleared now.
        w->m_destroyReentered = true;
        w->m_object = NULL;
        window->hHandle = H_WND_NULL;
        return;
    }

    w->m_isDestroying = true;
    macMarkDestroyed(w);

    // onDestroy may have deleted 'window'. From here on only 'w' is used; the
    // cWnd itself is touched only when it was not re-entered (then it is alive).
    bool reentered = w->m_destroyReentered;
    macFreeWindow(w);
    if (!reentered)
        window->hHandle = H_WND_NULL;
}

static void macInvalidate(cMacWindow* w)
{
    if ((w == NULL) || w->m_isDesktop)
        return;
    // Only the whole window is repainted, partial invalidation is not tracked
    w->m_isDirty = true;
    if (w->m_view != nil)
        [w->m_view setNeedsDisplay:YES];
}

void cWndOs::invalidate(const cDisplay & display,
                        H_WND window,
                        bool erase)
{
    macInvalidate(window);
}

void cWndOs::invalidateRect(const cDisplay& display,
                            H_WND window,
                            guint x1, guint y1,
                            guint x2, guint y2,
                            bool erase)
{
    macInvalidate(window);
}

void cWndOs::setTimer(const cDisplay& display,
                      H_WND window,
                      guint id,
                      guint milliseconds)
{
    cMacWindow* w = window;
    if ((w == NULL) || w->m_isDesktop || w->m_isDestroyed || (w->m_view == nil))
        return;

    cWndOs::killTimer(display, window, id);
    if (w->m_timers == nil)
        w->m_timers = [NSMutableDictionary dictionary];

    // The timer reaches the window through its view, which forgets the
    // window when it's freed (macFreeWindow), so a late tick does nothing.
    __weak GWSView* weakView = w->m_view;
    NSTimer* timer = [NSTimer timerWithTimeInterval:(milliseconds / 1000.0)
                                            repeats:YES
                                              block:^(NSTimer* t) {
        GWSView* view = weakView;
        cMacWindow* target = (view != nil) ? view->m_macWindow : NULL;
        if ((target == NULL) || target->m_isDestroyed || (target->m_object == NULL))
        {
            [t invalidate];
            return;
        }
        cWnd* object = target->m_object;
        macGuard([=] { object->onTimer(id); });
    }];
    // Common modes: keep ticking while a window is moved or resized
    [[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
    [(NSMutableDictionary*)w->m_timers setObject:timer forKey:@(id)];
}

void cWndOs::killTimer(const cDisplay& display,
                       H_WND window,
                       guint id)
{
    cMacWindow* w = window;
    if ((w == NULL) || (w->m_timers == nil))
        return;
    NSMutableDictionary* timers = w->m_timers;
    NSTimer* timer = [timers objectForKey:@(id)];
    [timer invalidate];
    [timers removeObjectForKey:@(id)];
}

H_WND cWndOs::getDesktopWindow(const cDisplay &disp)
{
    if (g_macDesktop == NULL)
    {
        g_macDesktop = new cMacWindow();
        g_macDesktop->m_isDesktop = true;
        g_macDesktop->m_object = NULL;
    }
    return g_macDesktop;
}

cString cWndOs::getWindowName(const cDisplay & display,
                              H_WND window)
{
    if (window == NULL)
        return cString();
    return window->m_name;
}

cRect cWndOs::getWindowRect(const cDisplay & display,
                            H_WND window)
{
    if (window == NULL)
        return cRect(0, 0, 0, 0);
    return macScreenRect(window);
}

cRect cWndOs::getClientRect(const cDisplay & display,
                            H_WND window)
{
    if (window == NULL)
        return cRect(0, 0, 0, 0);
    if (window->m_isDesktop)
        return macScreenRect(window);

    // The client rectangle is the view, starting at (0,0)
    NSRect bounds = (window->m_view != nil) ? [window->m_view bounds] : NSZeroRect;
    return cRect(0, 0,
                 macToGint(bounds.size.width),
                 macToGint(bounds.size.height));
}

void cWndOs::setWindowName(const cDisplay& display,
                           H_WND window,
                           const cString& name)
{
    if (window == NULL)
        return;
    window->m_name = name;
    if (window->m_window != nil)
        [window->m_window setTitle:macToNSString(name)];
}

void cWndOs::changeBackPaintWindow(cWnd *object)
{
    // Called after a resize or move. Also refreshes the cached rectangle.
    cMacWindow* w = object->getHandle();
    if (w == NULL)
        return;
    object->m_saveRect = macParentRect(w);
    w->ensureBackBuffer();
}

void cWndOs::setWindowRect(const cDisplay& display,
                           H_WND window,
                           const cRect& rect)
{
    if ((window == NULL) || window->m_isDesktop)
        return;

    if (window->m_window != nil)
    {
        [window->m_window setFrame:macGWSRectToScreen(rect) display:YES];
    }
    else if (window->m_view != nil)
    {
        NSRect frame = NSMakeRect(rect.getUpperLeft().getX(),
                                  rect.getUpperLeft().getY(),
                                  rect.getWidth(),
                                  rect.getHeight());
        [window->m_view setFrame:frame];
    }
}

void cWndOs::defaultPaint(cDC& dc, cWnd* object)
{
    /* Draw background-color, if needed */
    if (object->m_isBackground)
    {
        cRect wRect = object->getClientRect();
        dc.setForegroundColor(object->m_background);
        dc.fillRect(wRect + cPoint(object->getScrollX(), object->getScrollY()));
    }

    /* Draw the parent picture, if needed (at the upper-left corner) */
    cMacWindow* w = object->getHandle();
    if (object->m_isParentPicture && (w != NULL) && (w->m_parentImage != NULL))
    {
        cMacDC* handle = dc.getHandle();
        if (handle != NULL)
        {
            CGFloat scale = (w->m_scale > 0) ? w->m_scale : 1.0;
            CGFloat width = CGImageGetWidth(w->m_parentImage) / scale;
            CGFloat height = CGImageGetHeight(w->m_parentImage) / scale;

            // The back-buffer is flipped, so the image is flipped back
            CGContextRef context = handle->m_context;
            CGContextSaveGState(context);
            CGContextTranslateCTM(context, 0, height);
            CGContextScaleCTM(context, 1.0, -1.0);
            CGContextDrawImage(context, CGRectMake(0, 0, width, height),
                               w->m_parentImage);
            CGContextRestoreGState(context);
        }
    }
}

void cWndOs::setFocus(const cDisplay& display,
                      H_WND window)
{
    if ((window == NULL) || window->m_isDesktop || (window->m_view == nil))
        return;

    NSWindow* owner = window->m_view.window;
    if (owner == nil)
        return;

    [owner makeKeyWindow];
    [owner makeFirstResponder:window->m_view];
}

void cWndOs::setCapture(const cDisplay& display, H_WND window)
{
    if ((window == NULL) || window->m_isDesktop)
        return;

    g_macCapture = window;
    if (g_macCaptureMonitor == nil)
    {
        NSEventMask mask = NSEventMaskLeftMouseDown |
                           NSEventMaskRightMouseDown |
                           NSEventMaskLeftMouseUp |
                           NSEventMaskLeftMouseDragged |
                           NSEventMaskMouseMoved;
        g_macCaptureMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:mask
                                                                    handler:^NSEvent*(NSEvent* event) {
                                                                        return macRouteCapturedEvent(event);
                                                                    }];
    }
}

void cWndOs::releaseCapture(const cDisplay& display, H_WND window)
{
    macReleaseCapture();
}

bool cWndOs::isActive(const cDisplay& display, H_WND window)
{
    // Only top-level windows can be the active (foreground) window
    if ((window == NULL) || (window->m_window == nil))
        return false;
    return [window->m_window isKeyWindow] ? true : false;
}

bool cWndOs::toggleFullscreen(cWnd* window)
{
    if (window == NULL)
        return false;

    cMacWindow* w = window->getHandle();
    if ((w == NULL) || w->m_isDesktop || w->m_isDestroyed || (w->m_window == nil))
        return false;

    [w->m_window toggleFullScreen:nil];
    return true;
}

bool cWndOs::print(H_WND window)
{
    if ((window == NULL) || window->m_isDestroyed || (window->m_view == nil))
        return false;

    @autoreleasepool
    {
        NSPrintInfo* info = [[NSPrintInfo sharedPrintInfo] copy];
        info.horizontalPagination = NSPrintingPaginationModeFit;
        info.verticalPagination = NSPrintingPaginationModeFit;
        NSPrintOperation* operation = [NSPrintOperation printOperationWithView:window->m_view
                                                                     printInfo:info];
        operation.showsPrintPanel = YES;
        return [operation runOperation] ? true : false;
    }
}

bool cWndOs::saveFileDialog(H_WND window, cString& path)
{
    if ((window == NULL) || window->m_isDestroyed || (window->m_view == nil))
        return false;

    @autoreleasepool
    {
        NSSavePanel* panel = [NSSavePanel savePanel];
        panel.nameFieldStringValue = macToNSString(path);
        if ([panel runModal] != NSModalResponseOK)
            return false;
        NSString* filename = panel.URL.path;
        if ([filename length] == 0)
            return false;

        NSStringEncoding encoding = NSUTF8StringEncoding;
        if (sizeof(character) == 4)
            encoding = NSUTF32LittleEndianStringEncoding;
        else if (sizeof(character) == 2)
            encoding = NSUTF16LittleEndianStringEncoding;
        NSData* bytes = [filename dataUsingEncoding:encoding];
        if ((bytes == nil) || ([bytes length] > 65536))
            return false;

        uint length = (uint)([bytes length] / sizeof(character));
        cArray<character> buffer(length + 1);
        [bytes getBytes:buffer.getBuffer() length:[bytes length]];
        buffer[length] = 0;
        path = cString(buffer.getBuffer());
        return true;
    }
}

void cWndOs::enableDrops(cWnd* window)
{
    if (window == NULL)
        return;

    cMacWindow* w = window->getHandle();
    if ((w == NULL) || w->m_isDesktop || w->m_isDestroyed || (w->m_view == nil))
        return;

    [w->m_view registerForDraggedTypes:@[NSPasteboardTypeURL,
                                        NSPasteboardTypeFileURL,
                                        NSFilenamesPboardType]];
}
