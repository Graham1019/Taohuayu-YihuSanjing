// Opt-in test build. Dispatch AppKit events directly to this process's Cocoa
// content view. No system-wide event injection or accessibility privileges.
#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <cstdlib>
#include <algorithm>
#include <cmath>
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
// Dispatch an ordered sequence of window-local events. The real desktop
// cursor stays put. Coordinates are fractions from the top left.
void clickItem(NSWindow* w,double u,double v) {
    auto size=w.contentView.bounds.size;
    double x=u*size.width,y=(1.-v)*size.height;
    [w.contentView mouseMoved:pointer(w,NSEventTypeMouseMoved,x-1,y)];
    [w.contentView mouseMoved:pointer(w,NSEventTypeMouseMoved,x,y)];
    [w.contentView mouseDown:pointer(w,NSEventTypeLeftMouseDown,x,y)];
    [w.contentView mouseUp:pointer(w,NSEventTypeLeftMouseUp,x,y)];
}
void sweep(NSView* view, int dx) {
    auto cg=CGEventCreateMouseEvent(nullptr,kCGEventRightMouseDragged,CGPointMake(280,180),kCGMouseButtonRight);
    CGEventSetIntegerValueField(cg,kCGMouseEventDeltaX,dx);
    CGEventSetIntegerValueField(cg,kCGMouseEventDeltaY,0);
    [view rightMouseDragged:[NSEvent eventWithCGEvent:cg]];CFRelease(cg);
}

void functionKey(NSWindow* w,unsigned short code,unichar symbol) {
    tap(w,code,[NSString stringWithCharacters:&symbol length:1]);
}
struct Cues {
    double start,previous=-1;
    NSPoint anchor{};
    int wheel=0,travel=0;
    bool gust=false;
};

// A single main-queue chain follows wall time. A missed tick consumes each
// key edge once and the next drag event covers the full intermediate motion.
// Frame capture runs on the normal render loop. This driver never sets a pose.
void showcaseTick(NSWindow* w,Cues cue) {
    const double t=NSProcessInfo.processInfo.systemUptime-cue.start;
    auto at=[&](double mark){return cue.previous<mark&&t>=mark;};
    auto ease=[&](double a,double b){
        double u=std::clamp((t-a)/(b-a),0.,1.);
        return u*u*(3.-2.*u);
    };
    NSView* view=w.contentView;
    NSSize size=view.bounds.size;
    auto drag=[&](double begin,double end,double yaw,double pitch){
        if(t<begin||cue.previous>=end)return;
        if(at(begin)){
            // GLFW reads the real window-relative origin on mouseDown. Use
            // it as the anchor without ever repositioning the system cursor.
            cue.anchor=w.mouseLocationOutsideOfEventStream;
            [view mouseDown:pointer(w,NSEventTypeLeftMouseDown,cue.anchor.x,cue.anchor.y)];
        }
        double x=cue.anchor.x+size.width*yaw/3.3;
        double y=cue.anchor.y+size.height*pitch/2.2;
        [view mouseDragged:pointer(w,NSEventTypeLeftMouseDragged,x,y)];
        if(at(end))[view mouseUp:pointer(w,NSEventTypeLeftMouseUp,x,y)];
    };

    // W takes over the tour, followed by a short high-resolution scroll.
    if(at(1.84))key(w,kVK_ANSI_W,@"w",true);
    if(at(2.19))key(w,kVK_ANSI_W,@"w",false);
    int wheel=int(std::lround(12.*ease(2.58,4.14)));
    if(wheel!=cue.wheel){
        auto cg=CGEventCreateScrollWheelEvent(nullptr,kCGScrollEventUnitPixel,1,wheel-cue.wheel);
        [view scrollWheel:[NSEvent eventWithCGEvent:cg]];CFRelease(cg);
        cue.wheel=wheel;
    }

    // Walk up the centre of the stair. Pause under the ceiling rosette,
    // turn to the lake, then take a small step back towards the seat.
    if(at(4.80))tap(w,kVK_ANSI_J,@"j");
    if(at(5.58))key(w,kVK_ANSI_W,@"w",true);
    if(at(11.06))key(w,kVK_ANSI_W,@"w",false);
    drag(9.35,16.08,3.0969*ease(11.57,16.06),
         1.168*ease(9.35,11.60)-1.65107*ease(12.30,16.08));
    if(at(15.82))key(w,kVK_ANSI_S,@"s",true);
    if(at(16.15))key(w,kVK_ANSI_S,@"s",false);
    if(at(16.36)||at(18.98))tap(w,kVK_ANSI_F,@"f");

    // Summer and autumn from the pavilion, winter in the grove. B returns
    // to spring and runs the ordinary staggered opening sequence.
    if(at(19.55))functionKey(w,kVK_F6,NSF6FunctionKey);
    drag(19.32,25.63,.924*ease(19.32,23.30)+.193*ease(23.82,25.63),
         -.24*ease(20.65,24.75));
    if(at(23.45))functionKey(w,kVK_F7,NSF7FunctionKey);
    if(at(23.52))key(w,kVK_ANSI_W,@"w",true);
    if(at(24.24))key(w,kVK_ANSI_W,@"w",false);
    if(at(27.08))tap(w,kVK_ANSI_2,@"2");
    if(at(27.66))functionKey(w,kVK_F8,NSF8FunctionKey);
    if(at(31.36))tap(w,kVK_ANSI_B,@"b");

    // Only an offscreen test window may request relative input here. In a
    // focused viewer GLFW would otherwise capture the user's desktop pointer.
    if(at(39.90)&&!w.isVisible&&!w.isKeyWindow){
        [view rightMouseDown:pointer(w,NSEventTypeRightMouseDown)];
        cue.gust=true;
    }
    if(cue.gust){
        int distance=int(std::lround(size.width*(.96*ease(39.95,41.56)-1.24*ease(41.60,43.54))));
        if(distance!=cue.travel)sweep(view,distance-cue.travel);
        cue.travel=distance;
        if(at(43.62)){
            [view rightMouseUp:pointer(w,NSEventTypeRightMouseUp)];
            cue.gust=false;
        }
    }
    if(t>=45.){[w performClose:nil];return;}
    cue.previous=t;
    later(1./120.,^{showcaseTick(w,cue);});
}
}
void startWindowTest(GLFWwindow* viewer,bool showcase) {
    NSWindow* w=glfwGetCocoaWindow(viewer);
    if(!w)throw std::runtime_error("No viewer window");
    if(showcase){
        // Have the tour ready on frame zero, then begin timing the rest of
        // the input on the first main-queue tick after recorder warm-up.
        functionKey(w,kVK_F4,NSF4FunctionKey);
        dispatch_async(dispatch_get_main_queue(),^{
            showcaseTick(w,{NSProcessInfo.processInfo.systemUptime});
        });
        return;
    }
    if(std::getenv("CG_CHECK_TEA")){
        // Real AppKit callbacks in a separate test build. Include a resize
        // during the cover and restore the display before viewing the album.
        later(.55,^{tap(w,kVK_ANSI_Y,@"y");});
        later(1.33,^{clickItem(w,.56,.50);clickItem(w,.56,.50);});
        later(1.72,^{[w setContentSize:NSMakeSize(880,495)];});
        later(4.58,^{clickItem(w,.817,.694);});
        later(5.50,^{tap(w,kVK_ANSI_U,@"u");});
        later(5.98,^{tap(w,kVK_ANSI_4,@"4");});
        later(6.30,^{tap(w,kVK_ANSI_I,@"i");});
        later(7.41,^{tap(w,kVK_ANSI_Z,@"z");});
        later(7.99,^{tap(w,kVK_ANSI_Z,@"z");});
        later(8.48,^{tap(w,kVK_ANSI_X,@"x");});
        later(9.30,^{functionKey(w,kVK_F3,NSF3FunctionKey);});
        later(10.67,^{tap(w,kVK_ANSI_1,@"1");});
        later(11.23,^{[w setContentSize:NSMakeSize(944,531)];});
        later(11.83,^{tap(w,kVK_ANSI_Y,@"y");});
        later(12.43,^{clickItem(w,.50,.50);});
        later(12.97,^{[w orderOut:nil];});
        later(13.61,^{[w makeKeyAndOrderFront:nil];});
        later(16.49,^{clickItem(w,.56,.50);});
        later(19.46,^{clickItem(w,.50,.50);});
        later(22.54,^{tap(w,kVK_ANSI_X,@"x");});
        later(23.47,^{[w performClose:nil];});
        return;
    }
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
    later(8.20,^{[w miniaturize:nil];});
    later(9.05,^{[w deminiaturize:nil];[w makeKeyAndOrderFront:nil];});
    later(9.56,^{tap(w,kVK_ANSI_K,@"k");});
    later(10.07,^{tap(w,kVK_ANSI_K,@"k");});
    later(10.39,^{tap(w,kVK_ANSI_1,@"1");tap(w,kVK_Space,@" ");});
    later(10.86,^{clickItem(w,.375,.50);clickItem(w,.375,.50);});
    later(11.25,^{[w orderOut:nil];});
    later(12.07,^{[w makeKeyAndOrderFront:nil];});
    later(12.27,^{[w setContentSize:NSMakeSize(944,531)];});
    later(14.40,^{clickItem(w,.281,.522);});
    later(15.04,^{[w miniaturize:nil];});
    later(16.18,^{[w deminiaturize:nil];[w makeKeyAndOrderFront:nil];});
    later(18.56,^{tap(w,kVK_ANSI_X,@"x");});
    later(19.0,^{clickItem(w,.375,.50);});
    later(19.5,^{tap(w,kVK_Escape,@"\033");});
    later(20.5,^{[w performClose:nil];});
}
}
