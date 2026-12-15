// Opt-in test build. Dispatch AppKit events directly to this process's Cocoa
// content view. No system-wide event injection or accessibility privileges.
#import <Cocoa/Cocoa.h>
#include <stdexcept>
namespace grove {
namespace {
void later(double delay,void (^event)()) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,int64_t(delay*NSEC_PER_SEC)),dispatch_get_main_queue(),event);
}
void key(NSWindow* w, unsigned short code,NSString* symbol,bool press) {
    auto event=[NSEvent keyEventWithType:press?NSEventTypeKeyDown:NSEventTypeKeyUp
        location:NSZeroPoint modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime
        windowNumber:w.windowNumber context:nil characters:symbol charactersIgnoringModifiers:symbol
        isARepeat:NO keyCode:code];
    if(press)[w.contentView keyDown:event];else [w.contentView keyUp:event];
}
void tap(NSWindow* w,unsigned short code,NSString* symbol) {
    key(w,code,symbol,true);key(w,code,symbol,false);
}
NSEvent* pointer(NSWindow* w,NSEventType kind,double x=250,double y=150) {
    return [NSEvent mouseEventWithType:kind location:NSMakePoint(x,y) modifierFlags:0
        timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:w.windowNumber context:nil
        eventNumber:0 clickCount:1 pressure:.45f];
}
void sweep(NSView* view, int dx) {
    auto cg=CGEventCreateMouseEvent(nullptr,kCGEventRightMouseDragged,CGPointMake(280,180),kCGMouseButtonRight);
    CGEventSetIntegerValueField(cg,kCGMouseEventDeltaX,dx);
    CGEventSetIntegerValueField(cg,kCGMouseEventDeltaY,0);
    [view rightMouseDragged:[NSEvent eventWithCGEvent:cg]];CFRelease(cg);
}
}
void startWindowTest() {
    NSWindow* w=nil;
    for(NSWindow* win in NSApp.windows)if([win.title containsString:@"Peach Blossom Spring"]){w=win;break;}
    if(!w)throw std::runtime_error("No viewer window");
    later(.11,^{tap(w,11,@"b");});
    later(.39,^{tap(w,11,@"b");});
    later(.58,^{tap(w,22,@"6");tap(w,35,@"p");});
    later(.87,^{tap(w,35,@"p");tap(w,20,@"3");tap(w,17,@"t");});
    later(1.33,^{tap(w,17,@"t");tap(w,19,@"2");key(w,13,@"w",true);});
    later(1.82,^{key(w,13,@"w",false);
        [w.contentView mouseDown:pointer(w,NSEventTypeLeftMouseDown)];
        [w.contentView mouseDragged:pointer(w,NSEventTypeLeftMouseDragged,300,160)];
        [w.contentView mouseUp:pointer(w,NSEventTypeLeftMouseUp)];});
    later(2.12,^{
        auto cg=CGEventCreateScrollWheelEvent(nullptr,kCGScrollEventUnitLine,1,1);
        [w.contentView scrollWheel:[NSEvent eventWithCGEvent:cg]];CFRelease(cg);
    });
    later(2.41,^{[w setContentSize:NSMakeSize(820,460)];});
    later(2.87,^{[w.contentView rightMouseDown:pointer(w,NSEventTypeRightMouseDown)];});
    for(int i=0;i<90;++i)later(3.+i/60.,^{sweep(w.contentView,i<45?10:-12);});
    later(4.59,^{key(w,13,@"w",true);[w orderOut:nil];});
    later(5.03,^{[w makeKeyAndOrderFront:nil];});
    later(5.40,^{tap(w,19,@"2");});
    later(5.7,^{[w.contentView rightMouseDown:pointer(w,NSEventTypeRightMouseDown)];});
    for(int i=0;i<129;++i)later(5.82+i/60.,^{sweep(w.contentView,14);});
    later(7.97,^{[w.contentView rightMouseUp:pointer(w,NSEventTypeRightMouseUp)];});
    later(8.73,^{[w performClose:nil];});
}
}
