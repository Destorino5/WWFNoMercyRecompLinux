// The launcher and Metal game share the same SDL-owned Cocoa window.
#import <Cocoa/Cocoa.h>
#include <cstdio>

extern "C" void nm_mac_window_prepare(void *handle) {
    @autoreleasepool {
        NSWindow *window = (__bridge NSWindow *)handle;
        if (!window || ![NSThread isMainThread]) return;
        if (NSApp.activationPolicy != NSApplicationActivationPolicyRegular)
            [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        window.level = NSNormalWindowLevel;
        window.excludedFromWindowsMenu = NO;
        auto behavior = window.collectionBehavior;
        behavior &= ~(NSWindowCollectionBehaviorIgnoresCycle | NSWindowCollectionBehaviorTransient);
        window.collectionBehavior = behavior | NSWindowCollectionBehaviorParticipatesInCycle;
        if (window.sharingType == NSWindowSharingNone)
            window.sharingType = NSWindowSharingReadOnly;
        // Expose the top-level window before its first order-on-screen event.
        // The CAMetalLayer stays inside the existing content view.
        [window setAccessibilityElement:YES];
        [window setAccessibilityRole:NSAccessibilityWindowRole];
        [window setAccessibilitySubrole:NSAccessibilityStandardWindowSubrole];
        [window setAccessibilityLabel:window.title];
    }
}

extern "C" void nm_mac_window_shown(void *handle) {
    @autoreleasepool {
        NSWindow *window = (__bridge NSWindow *)handle;
        if (!window || ![NSThread isMainThread]) return;
        if (window.isKeyWindow && window.canBecomeMainWindow && !window.isMainWindow)
            [window makeMainWindow];
        NSAccessibilityPostNotification(window, NSAccessibilityWindowCreatedNotification);
        if (window.isMainWindow)
            NSAccessibilityPostNotification(NSApp, NSAccessibilityMainWindowChangedNotification);
        if (window.isKeyWindow)
            NSAccessibilityPostNotification(NSApp, NSAccessibilityFocusedWindowChangedNotification);
        std::fprintf(stderr, "[mac window] id=%ld visible=%d level=%ld main=%d key=%d AX=%s/%s sharing=%lu\n",
            (long)window.windowNumber, window.isVisible, (long)window.level, window.isMainWindow,
            window.isKeyWindow, window.accessibilityRole.UTF8String ?: "-",
            window.accessibilitySubrole.UTF8String ?: "-", (unsigned long)window.sharingType);
    }
}

// The presenter can hold the UI lock while AppKit is waiting for a frame.
// Queue the sheet and return immediately. Its completion owns the promise,
// never the document or a reference to an entry in the roster.
#include <filesystem>
#include <future>
#include <stdexcept>
#include <memory>
#include <string>
std::future<std::string> nm_mac_pick_media(bool folder) {
    auto answer = std::make_shared<std::promise<std::string>>();
    auto result = answer->get_future();
    dispatch_async(dispatch_get_main_queue(), ^{
        @autoreleasepool {
            NSWindow *owner = NSApp.mainWindow ?: NSApp.keyWindow;
            if (!owner || owner.attachedSheet) {
                answer->set_value({});
                return;
            }
            NSOpenPanel *panel = [NSOpenPanel openPanel];
            panel.allowsMultipleSelection = NO;
            panel.canChooseDirectories = folder;
            panel.canChooseFiles = !folder;
            [panel beginSheetModalForWindow:owner completionHandler:^(NSModalResponse response) {
                const char *path = response == NSModalResponseOK ? panel.URL.fileSystemRepresentation : nullptr;
                if (!path) { answer->set_value({}); return; }
                const std::string selection(path);
                dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
                    try {
                        namespace fs = std::filesystem;
                        if (folder ? !fs::is_directory(selection) :
                            (!fs::is_regular_file(selection) || !fs::file_size(selection)))
                            throw std::runtime_error("Invalid media selection");
                        answer->set_value(selection);
                    } catch (...) {
                        answer->set_exception(std::current_exception());
                    }
                });
            }];
        }
    });
    return result;
}
