#include "MacOsWindowUtils.h"

#import <AppKit/AppKit.h>

namespace CspDiscordRpcGdCpp::MacOsWindowUtils
{
namespace
{

// The activation policy belongs to the app. Only undo a change made by HideWindow.
bool bRestoreDockIcon{ false };

[[nodiscard]] NSWindow* GetActiveWindow()
{
    NSWindow* ActiveWindow{ NSApp.keyWindow };
    if (ActiveWindow == nil)
    {
        ActiveWindow = NSApp.mainWindow;
    }

    return ActiveWindow;
}

} // namespace

bool PrefersReducedMotion()
{
    return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
}

bool MinimizeActiveWindow()
{
    @autoreleasepool
    {
        NSWindow* ActiveWindow{ GetActiveWindow() };
        if (ActiveWindow == nil)
        {
            return false;
        }

        const NSWindowStyleMask OriginalStyleMask{ ActiveWindow.styleMask };
        if ((OriginalStyleMask & NSWindowStyleMaskMiniaturizable) != 0)
        {
            [ActiveWindow miniaturize:nil];
            return true;
        }

        const BOOL bOriginalTitlebarAppearsTransparent{ ActiveWindow.titlebarAppearsTransparent };
        const NSWindowTitleVisibility OriginalTitleVisibility{ ActiveWindow.titleVisibility };

        ActiveWindow.styleMask = OriginalStyleMask |
                                 NSWindowStyleMaskTitled |
                                 NSWindowStyleMaskMiniaturizable |
                                 NSWindowStyleMaskFullSizeContentView;
        ActiveWindow.titlebarAppearsTransparent = YES;
        ActiveWindow.titleVisibility = NSWindowTitleHidden;
        [ActiveWindow standardWindowButton:NSWindowCloseButton].hidden = YES;
        [ActiveWindow standardWindowButton:NSWindowMiniaturizeButton].hidden = YES;
        [ActiveWindow standardWindowButton:NSWindowZoomButton].hidden = YES;

        [ActiveWindow miniaturize:nil];
        ActiveWindow.styleMask = OriginalStyleMask;
        ActiveWindow.titlebarAppearsTransparent = bOriginalTitlebarAppearsTransparent;
        ActiveWindow.titleVisibility = OriginalTitleVisibility;

        return true;
    }
}

bool HideWindow(const int64_t NativeWindowHandle)
{
    @autoreleasepool
    {
        NSWindow* Window{ reinterpret_cast<NSWindow*>(NativeWindowHandle) };
        if (Window == nil)
        {
            return false;
        }

        [Window orderOut:nil];
        if (Window.visible)
        {
            return false;
        }

        if (!bRestoreDockIcon && NSApp.activationPolicy == NSApplicationActivationPolicyRegular)
        {
            bRestoreDockIcon = [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
            if (!bRestoreDockIcon)
            {
                NSLog(@"Could not hide the Dock icon.");
            }
        }
        return true;
    }
}

bool ShowWindow(const int64_t NativeWindowHandle)
{
    @autoreleasepool
    {
        NSWindow* Window{ reinterpret_cast<NSWindow*>(NativeWindowHandle) };
        if (Window == nil)
        {
            return false;
        }

        if (bRestoreDockIcon)
        {
            if ([NSApp setActivationPolicy:NSApplicationActivationPolicyRegular])
            {
                bRestoreDockIcon = false;
            }
            else
            {
                NSLog(@"Could not restore the Dock icon.");
            }
        }

        if (NSApp.hidden)
        {
            [NSApp unhide:nil];
        }

        if (Window.miniaturized)
        {
            [Window deminiaturize:nil];
        }

        [NSApp activateIgnoringOtherApps:YES];
        [Window makeKeyAndOrderFront:nil];

        if (!Window.visible)
        {
            return false;
        }

        return true;
    }
}

} // namespace CspDiscordRpcGdCpp::MacOsWindowUtils
