// Run from the extension root in a macOS desktop session:
// xcrun clang++ -std=c++23 -framework AppKit Source/Platform/MacOsWindowUtils.mm Ui/Tests/macos_tray.mm -o Build/macos_tray && Build/macos_tray
#include "../../Source/Platform/MacOsWindowUtils.h"

#import <AppKit/AppKit.h>

using namespace CspDiscordRpcGdCpp::MacOsWindowUtils;

int main()
{
    @autoreleasepool
    {
        [NSApplication sharedApplication];
        if (![NSApp setActivationPolicy:NSApplicationActivationPolicyRegular]) return 1;
        [NSApp finishLaunching];
        NSWindow* Window = [[NSWindow alloc] initWithContentRect:NSMakeRect(100, 100, 320, 200)
                                                      styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskMiniaturizable
                                                        backing:NSBackingStoreBuffered
                                                          defer:NO];
        const auto Handle = reinterpret_cast<int64_t>(Window);
        [Window makeKeyAndOrderFront:nil];
        if (!Window.visible) return 1;

        for (int Cycle = 0; Cycle < 2; ++Cycle)
        {
            if (!HideWindow(Handle) || Window.visible || NSApp.activationPolicy != NSApplicationActivationPolicyAccessory)
                return 2;
            if (!ShowWindow(Handle) || !Window.visible || NSApp.activationPolicy != NSApplicationActivationPolicyRegular)
                return 3;
        }

        // An app that started without a Dock icon should stay that way.
        if (![NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory]) return 4;
        if (!HideWindow(Handle) || !ShowWindow(Handle) || NSApp.activationPolicy != NSApplicationActivationPolicyAccessory)
            return 5;
        [Window close];
    }
    return 0;
}
