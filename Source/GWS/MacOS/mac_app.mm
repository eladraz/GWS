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
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "GWS/application.h"
#include "GWS/wnd.h"

/*
 * mac_app.mm
 *
 * macOS (Cocoa) application loop. Provides main(), the counterpart of
 * WinMain in WindowsOS/app_win_os.cpp: it opens the display, creates the
 * skin, initializes the application and runs [NSApp run] until the main
 * window is destroyed or the application quits.
 *
 * Environment:
 *   GWS_AUTO_QUIT_MS - if set to a positive number, the application quits
 *                      cleanly after that many milliseconds of running.
 *                      Used by the CI smoke tests.
 *   GWS_SCREENSHOT   - if set together with GWS_AUTO_QUIT_MS, the content of
 *                      every visible window is rendered off-screen into this
 *                      PNG file (the windows are stacked vertically) right
 *                      before the automatic quit. This doesn't need the
 *                      macOS screen-recording permission.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

/* The global and only application object (application.cpp) */
extern cApplication* g_gwsMain;

/*
 * Delegate of NSApplication. Dock and Cmd-Q quit requests are turned into a
 * normal stop of the run loop, so main() can call exitInstance() before it
 * returns.
 */
@interface GWSAppDelegate : NSObject <NSApplicationDelegate>
@end

@implementation GWSAppDelegate

- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender
{
    macStopApplication();
    return NSTerminateCancel;
}

@end

void macStopApplication()
{
    [NSApp stop:nil];

    // [NSApp stop:] only takes effect after the next event, so post one.
    NSEvent* wakeup = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                         location:NSZeroPoint
                                    modifierFlags:0
                                        timestamp:0
                                     windowNumber:0
                                          context:nil
                                          subtype:0
                                            data1:0
                                            data2:0];
    [NSApp postEvent:wakeup atStart:YES];
}

/* Build the menu bar: the application menu with Hide and Quit. */
static void macInstallMainMenu(NSApplication* app)
{
    NSString* name = [[NSProcessInfo processInfo] processName];
    NSMenu* bar = [[NSMenu alloc] init];
    NSMenuItem* appItem = [[NSMenuItem alloc] init];
    [bar addItem:appItem];

    NSMenu* appMenu = [[NSMenu alloc] init];
    [appMenu addItemWithTitle:[@"Hide " stringByAppendingString:name]
                       action:@selector(hide:)
                keyEquivalent:@"h"];
    NSMenuItem* hideOthers = [appMenu addItemWithTitle:@"Hide Others"
                                                action:@selector(hideOtherApplications:)
                                         keyEquivalent:@"h"];
    [hideOthers setKeyEquivalentModifierMask:(NSEventModifierFlagCommand | NSEventModifierFlagOption)];
    [appMenu addItemWithTitle:@"Show All"
                       action:@selector(unhideAllApplications:)
                keyEquivalent:@""];
    [appMenu addItem:[NSMenuItem separatorItem]];
    // 'terminate:' goes to NSApplication, which asks the delegate first.
    [appMenu addItemWithTitle:[@"Quit " stringByAppendingString:name]
                       action:@selector(terminate:)
                keyEquivalent:@"q"];

    [appItem setSubmenu:appMenu];
    [app setMainMenu:bar];
}

/*
 * Render all visible windows into the PNG file named by GWS_SCREENSHOT.
 * Each window's content view is drawn through -cacheDisplayInRect:, which
 * runs the regular drawRect: path (including onPaint of every control).
 */
static void macSaveScreenshot()
{
    NSString* path = [[[NSProcessInfo processInfo] environment] objectForKey:@"GWS_SCREENSHOT"];
    if ((path == nil) || ([path length] == 0))
        return;

    NSMutableArray* reps = [NSMutableArray array];
    CGFloat width = 0;
    CGFloat height = 0;
    for (NSWindow* window in [NSApp windows])
    {
        NSView* view = [window contentView];
        if ((![window isVisible]) || (view == nil))
            continue;
        NSRect bounds = [view bounds];
        if ((bounds.size.width <= 0) || (bounds.size.height <= 0))
            continue;
        NSBitmapImageRep* rep = [view bitmapImageRepForCachingDisplayInRect:bounds];
        if (rep == nil)
            continue;
        [view cacheDisplayInRect:bounds toBitmapImageRep:rep];
        [reps addObject:rep];
        width = (bounds.size.width > width) ? bounds.size.width : width;
        height += bounds.size.height;
    }
    if ([reps count] == 0)
    {
        TRACE(TRACE_VERY_HIGH, XSTL_STRING("GWS_SCREENSHOT: no visible window"));
        return;
    }

    // Stack the windows vertically into one image (1 pixel per point)
    NSBitmapImageRep* canvas =
        [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
                                                pixelsWide:(NSInteger)width
                                                pixelsHigh:(NSInteger)height
                                             bitsPerSample:8
                                           samplesPerPixel:4
                                                  hasAlpha:YES
                                                  isPlanar:NO
                                            colorSpaceName:NSDeviceRGBColorSpace
                                               bytesPerRow:0
                                              bitsPerPixel:0];
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithBitmapImageRep:canvas]];
    [[NSColor blackColor] setFill];
    NSRectFill(NSMakeRect(0, 0, width, height));
    CGFloat top = height;
    for (NSBitmapImageRep* rep in reps)
    {
        NSSize size = [rep size];
        top -= size.height;
        [rep drawInRect:NSMakeRect(0, top, size.width, size.height)];
    }
    [NSGraphicsContext restoreGraphicsState];

    NSData* png = [canvas representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    if (![png writeToFile:path atomically:YES])
    {
        TRACE(TRACE_VERY_HIGH, XSTL_STRING("GWS_SCREENSHOT: cannot write the file"));
    }
}

/* Quit after GWS_AUTO_QUIT_MS milliseconds, if the variable is set. */
static void macScheduleAutoQuit()
{
    NSString* value = [[[NSProcessInfo processInfo] environment] objectForKey:@"GWS_AUTO_QUIT_MS"];
    if (value == nil)
        return;

    long long milliseconds = [value longLongValue];
    if (milliseconds <= 0)
        return;

    int64_t delay = (int64_t)(milliseconds * NSEC_PER_MSEC);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, delay),
                   dispatch_get_main_queue(), ^{
                       macSaveScreenshot();
                       macStopApplication();
                   });
}

/*
 * macRunApplication
 *
 * The GWS implementation of the entry point (see WinMain on Windows). It is
 * called by main() in mac_main.mm. main() lives in its own object file, so a
 * program that defines its own main() (e.g. a unit-test runner) can still
 * link with the static GWS library.
 */
int macRunApplication(int argc, const char** argv)
{
    (void)argc;
    (void)argv;

    int result = RC_OK;
    @autoreleasepool
    {
        NSApplication* app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];

        // Kept alive by this scope; NSApplication does not retain its delegate.
        GWSAppDelegate* delegate = [[GWSAppDelegate alloc] init];
        [app setDelegate:delegate];
        macInstallMainMenu(app);

        XSTL_TRY
        {
            if (g_gwsMain == NULL)
            {
                TRACE(TRACE_VERY_HIGH, XSTL_STRING("cApplication object doesn't exist or isn't declared as a global variable"));
                return RC_ERROR;
            }

            // Open the display and create the skin, then initialize the app.
            g_gwsMain->openDisplay();
            g_gwsMain->createSkin();

            bool initialized = g_gwsMain->initInstance();
            if (initialized)
            {
                [app activateIgnoringOtherApps:YES];
                macScheduleAutoQuit();
                [app run];
            }

            g_gwsMain->exitInstance();
        }
        XSTL_CATCH(cException& e)
        {
            e.print();
            result = RC_ERROR;
        }
        XSTL_CATCH(...)
        {
            TRACE(TRACE_VERY_HIGH, XSTL_STRING("GWS main code: unknown exception"));
            result = RC_ERROR;
        }
    }
    return result;
}
