#import <Cocoa/Cocoa.h>
#include "platform.h"
#ifdef ORBIT
#include "orbit.h"
#endif

@interface Screen : NSView <NSWindowDelegate>
@property BOOL runningChild;
@property(strong) NSTimer *ticker;
@property NSTimeInterval lastTime;
@property double carry, scroll;
@end
@implementation Screen
- (BOOL)acceptsFirstResponder {
    return YES;
}
- (void)drawRect:(NSRect)dirty {
    if (self.runningChild)
        return;
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGDataProviderRef data = CGDataProviderCreateWithData(NULL, app_pixels(), W * H * 4, NULL);
    CGImageRef pic = CGImageCreate(W, H, 8, 32, W * 4, space,
                                   kCGImageAlphaNoneSkipLast | kCGBitmapByteOrder32Big, data, NULL,
                                   false, kCGRenderingIntentDefault);
    CGContextRef ctx = NSGraphicsContext.currentContext.CGContext;
    double ratio = [self convertSizeToBacking:self.bounds.size].width / W;
    CGContextSetInterpolationQuality(ctx, fabs(ratio - round(ratio)) < .001 ? kCGInterpolationNone
                                                                            : kCGInterpolationLow);
    CGContextDrawImage(ctx, NSRectToCGRect(self.bounds), pic);
    CGImageRelease(pic);
    CGDataProviderRelease(data);
    CGColorSpaceRelease(space);
}
- (void)syncAnimation {
    if (!app_animating() || self.runningChild) {
        [self.ticker invalidate];
        self.ticker = nil;
        self.carry = self.lastTime = 0;
    } else if (!self.ticker) {
        self.lastTime = NSProcessInfo.processInfo.systemUptime;
        self.ticker = [NSTimer scheduledTimerWithTimeInterval:1. / 60
                                                       target:self
                                                     selector:@selector(frameTick:)
                                                     userInfo:nil
                                                      repeats:YES];
    }
}
- (void)frameTick:(NSTimer *)timer {
    NSTimeInterval now = NSProcessInfo.processInfo.systemUptime;
    double elapsed = now - self.lastTime;
    if (elapsed > .2) {
        app_event((Event){BLUR, 0, 0});
        elapsed = 0;
    }
    self.carry += MIN(.065, elapsed) * 120;
    self.lastTime = now;
    while (self.carry >= 1) {
        app_step();
        self.carry--;
    }
    self.needsDisplay = YES;
    [self syncAnimation];
}
- (void)send:(Key)k x:(int)x y:(int)y {
    if (self.runningChild || close_requested)
        return;
#ifdef ORBIT
    if (k == MOTION && state() != PLAY)
        return;
#else
    if (k == MOTION)
        return;
#endif
    app_event((Event){k, x, y});
    if (close_requested) {
        [NSApp terminate:nil];
        return;
    }
    if (pending >= 0) {
        int child = pending;
        self.runningChild = YES;
        [self.window orderOut:nil];
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
          int result = run_selected(child, false);
          dispatch_async(dispatch_get_main_queue(), ^{
            if (result)
                fprintf(stderr, "App exit status %d\n", result);
            session_reset();
            self.runningChild = NO;
            [self.window makeKeyAndOrderFront:nil];
            [self.window makeFirstResponder:self];
            [NSApp activateIgnoringOtherApps:YES];
            [self setNeedsDisplay:YES];
          });
        });
    } else if (!app_animating() || !self.ticker)
        self.needsDisplay = YES;
    [self syncAnimation];
}
- (void)windowDidResignKey:(NSNotification *)note {
    [self send:BLUR x:0 y:0];
}
- (void)windowWillClose:(NSNotification *)note {
    [NSApp terminate:nil];
}
- (void)control:(NSEvent *)e down:(int)down {
    if (e.isARepeat)
        return;
    switch (e.keyCode) {
    case 123:
    case 0:
        [self send:PREV x:down y:0];
        break;
    case 124:
    case 2:
        [self send:NEXT x:down y:0];
        break;
    case 126:
    case 125:
        if (down)
#ifdef LAUNCHER
            [self send:TURN x:0 y:(e.keyCode == 125 ? 1 : -1)];
#else
            [self send:TURN x:(e.keyCode == 125 ? 1 : -1) y:0];
#endif
        break;
    case 36:
    case 76:
        [self send:SELECT x:down y:0];
        break;
    case 15:
        if (down)
            [self send:RESET x:1 y:0];
        break;
    case 49:
        [self send:PLAY_KEY x:down y:0];
        break;
    case 53:
    case 51:
        [self send:BACK x:down y:0];
        break;
    default:
        break;
    }
}
- (void)keyDown:(NSEvent *)e {
    [self control:e down:1];
}
- (void)keyUp:(NSEvent *)e {
    [self control:e down:0];
}
- (void)scrollWheel:(NSEvent *)e {
    double dy = e.scrollingDeltaY, dx = e.scrollingDeltaX;
    double value = fabs(dx) > fabs(dy) ? dx : -dy;
    if (e.momentumPhase != NSEventPhaseNone)
        return;
    self.scroll += e.hasPreciseScrollingDeltas ? value / 22.0 : value;
    if (fabs(self.scroll) >= 1) {
        int n = MAX(-4, MIN(4, (int)self.scroll));
        self.scroll -= n;
        if (fabs(self.scroll) > 1)
            self.scroll = 0;
        [self send:TURN x:n y:0];
    }
}
- (void)pointer:(NSEvent *)e type:(Key)k {
    NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
    [self send:k x:p.x * W / self.bounds.size.width y:H - p.y * H / self.bounds.size.height];
}
- (void)mouseDown:(NSEvent *)e {
    [self pointer:e type:TAP];
}
- (void)mouseMoved:(NSEvent *)e {
    [self pointer:e type:MOTION];
}
- (void)mouseDragged:(NSEvent *)e {
    [self pointer:e type:MOTION];
}
@end

int main(int argc, char **argv) {
    @autoreleasepool {
        int result = cli(argc, argv);
        if (result >= 0)
            return result;
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSMenu *bar = [NSMenu new];
        NSMenuItem *head = [NSMenuItem new];
        [bar addItem:head];
        NSMenu *menu = [NSMenu new];
        head.submenu = menu;
        [menu addItemWithTitle:@"Quit" action:@selector(terminate:) keyEquivalent:@"q"];
        NSApp.mainMenu = bar;
        app_init();
        CGFloat scale = MIN(2.0, (NSScreen.mainScreen.visibleFrame.size.height - 90) / H);
        NSRect frame = NSMakeRect(0, 0, W * scale, H * scale);
        NSWindow *win = [[NSWindow alloc]
            initWithContentRect:frame
                      styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                        backing:NSBackingStoreBuffered
                          defer:NO];
        win.title = [NSString stringWithUTF8String:app_title];
        win.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
#ifndef LAUNCHER
        NSString *iconPath =
            [NSProcessInfo.processInfo.arguments.firstObject.stringByDeletingLastPathComponent
                stringByAppendingPathComponent:@".DirIcon"];
        NSApp.applicationIconImage = [[NSImage alloc] initWithContentsOfFile:iconPath];
#endif
        win.contentAspectRatio = NSMakeSize(W, H);
        win.contentMinSize = NSMakeSize(W, H);
        win.releasedWhenClosed = NO;
#ifdef ORBIT
        win.acceptsMouseMovedEvents = YES;
#endif
        Screen *screen = [[Screen alloc] initWithFrame:frame];
        win.contentView = screen;
        win.delegate = screen;
        [win center];
        [win makeKeyAndOrderFront:nil];
        [win makeFirstResponder:screen];
#ifdef UI_CHECK
#include "../tests/mac_ui.inc"
#endif
        dispatch_async(dispatch_get_main_queue(), ^{
          [NSApp activateIgnoringOtherApps:YES];
        });
        [NSApp run];
    }
    return 0;
}
