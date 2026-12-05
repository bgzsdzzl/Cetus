#include "window.h"
#include "core/cetus_internal.h"
#include <deque>
#import <Cocoa/Cocoa.h>

namespace cetus {
namespace {

class CocoaWindow;

@interface CetusWindowDelegate : NSObject <NSWindowDelegate>
@property (nonatomic, assign) BOOL closed;
@property (nonatomic, assign) uint32_t width;
@property (nonatomic, assign) uint32_t height;
@property (nonatomic, assign) CocoaWindow* owner;
@end

@implementation CetusWindowDelegate
- (BOOL)windowShouldClose:(NSNotification*)notification {
    self.closed = YES;
    if (self.owner) self.owner->pushClose();
    return YES;
}
- (void)windowDidEnterFullScreen:(NSNotification*)notification {
    NSWindow* w = [notification object];
    NSSize s = [[w contentView] frame].size;
    self.width = (uint32_t)s.width;
    self.height = (uint32_t)s.height;
    if (self.owner) self.owner->pushResize(self.width, self.height);
}
- (void)windowDidExitFullScreen:(NSNotification*)notification {
    NSWindow* w = [notification object];
    NSSize s = [[w contentView] frame].size;
    self.width = (uint32_t)s.width;
    self.height = (uint32_t)s.height;
    if (self.owner) self.owner->pushResize(self.width, self.height);
}
- (void)windowDidResize:(NSNotification*)notification {
    NSWindow* w = [notification object];
    NSSize s = [[w contentView] frame].size;
    self.width = (uint32_t)s.width;
    self.height = (uint32_t)s.height;
    if (self.owner) self.owner->pushResize(self.width, self.height);
}
@end

class CocoaWindow final : public IWindow {
public:
    CocoaWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags) {
        NSRect frame = NSMakeRect(0, 0, width, height);
        NSUInteger style = (flags & CT_WINDOW_FRAMELESS)
            ? NSWindowStyleMaskBorderless
            : (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
               NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable);
        window_ = [[NSWindow alloc] initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
        if (!window_) { setLastError("NSWindow creation failed"); return; }
        delegate_ = [[CetusWindowDelegate alloc] init];
        delegate_.width = width;
        delegate_.height = height;
        delegate_.owner = this;
        [window_ setDelegate:delegate_];
        [window_ setTitle:[NSString stringWithUTF8String:title ? title : "Cetus"]];
        [window_ center];
        [window_ setCollectionBehavior:NSWindowCollectionBehaviorFullScreenPrimary];
        [window_ makeKeyAndOrderFront:nil];
        if (flags & CT_WINDOW_FULLSCREEN) setFullscreen(true);
    }

    ~CocoaWindow() override {
        [window_ release];
        [delegate_ release];
    }

    void* nativeHandle() const override { return reinterpret_cast<void*>(window_); }
    uint32_t width() const override { return delegate_.width; }
    uint32_t height() const override { return delegate_.height; }

    void pushClose() {
        events_.push_back(WindowEvent{ WindowEventType::Close, 0.f, 0.f, 0, 0, 0 });
    }

    void pushResize(uint32_t w, uint32_t h) {
        events_.push_back(WindowEvent{ WindowEventType::Resize, 0.f, 0.f, 0, w, h });
    }

    void pollEvents() override {
        @autoreleasepool {
            NSEvent* event = nil;
            while ((event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                               untilDate:[NSDate distantPast]
                                                  inMode:NSDefaultRunLoopMode
                                                 dequeue:YES]) != nil) {
                const NSPoint point = [event locationInWindow];
                const float px = static_cast<float>(point.x);
                const float py = static_cast<float>(delegate_.height) - static_cast<float>(point.y);
                switch ([event type]) {
                case NSEventTypeLeftMouseDown:
                    events_.push_back(WindowEvent{ WindowEventType::MouseDown, px, py, 0, 0, 0 });
                    break;
                case NSEventTypeLeftMouseUp:
                    events_.push_back(WindowEvent{ WindowEventType::MouseUp, px, py, 0, 0, 0 });
                    break;
                case NSEventTypeMouseMoved:
                case NSEventTypeLeftMouseDragged:
                    events_.push_back(WindowEvent{ WindowEventType::MouseMove, px, py, 0, 0, 0 });
                    break;
                case NSEventTypeKeyDown:
                    events_.push_back(WindowEvent{ WindowEventType::KeyDown, 0.f, 0.f,
                                                   static_cast<uint32_t>([event keyCode]), 0, 0 });
                    break;
                case NSEventTypeKeyUp:
                    events_.push_back(WindowEvent{ WindowEventType::KeyUp, 0.f, 0.f,
                                                   static_cast<uint32_t>([event keyCode]), 0, 0 });
                    break;
                default:
                    break;
                }
                [NSApp sendEvent:event];
            }
        }
    }

    bool popEvent(WindowEvent& out) override {
        if (events_.empty()) return false;
        out = events_.front();
        events_.pop_front();
        return true;
    }

    bool shouldClose() const override { return delegate_.closed == YES; }

    void setFrameless(bool frameless) override {
        NSUInteger style = frameless
            ? NSWindowStyleMaskBorderless
            : (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
               NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable);
        [window_ setStyleMask:style];
    }
    bool frameless() const override {
        return ([window_ styleMask] & NSWindowStyleMaskBorderless) != 0 ||
               ([window_ styleMask] & NSWindowStyleMaskTitled) == 0;
    }
    void setFullscreen(bool fullscreen) override {
        if (fullscreen() == fullscreen) return;
        [window_ toggleFullScreen:nil];
    }
    bool fullscreen() const override {
        return ([window_ styleMask] & NSWindowStyleMaskFullScreen) != 0;
    }

private:
    NSWindow* window_ = nil;
    CetusWindowDelegate* delegate_ = nil;
    std::deque<WindowEvent> events_;
};

} // namespace

IWindow* createPlatformWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags) {
    @autoreleasepool {
        if (![NSApp isRunning]) {
            [NSApplication sharedApplication];
            [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
            [NSApp finishLaunching];
        }
    }
    auto* w = new CocoaWindow(width, height, title, flags);
    if (!w->nativeHandle()) { delete w; return nullptr; }
    return w;
}

void destroyPlatformWindow(IWindow* window) { delete window; }

} // namespace cetus
