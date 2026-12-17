#include "../AppleTV.h"
#include "../AppleTVInput.h"
#include "../DisplayRoute.h"
#include "IOS/IOSAppDelegate.h"
#include "IOS/IOSView.h"
#include <mutex>
#include "IOS/IOSPlatformFramePacer.h"
void BWSetFrameRate(int fps){
    if(FIOSPlatformRHIFramePacer::SupportsFramePace(fps))
        FIOSPlatformRHIFramePacer::SetFramePace(fps);
}

// UE 5.9 keeps the Metal backing layer on FIOSView. Reparent just that view
// on the main queue. The phone's scene, IOSController (which owns the scene
// accessory), and the running game/Slate viewport all stay alive.
namespace {
struct Feedback {
    bw::Stick left{.17,.72},right{.83,.72};
    double radius=.14;
    bool replay=false,walking=false,exitCar=false,enterCar=false;
    int portrait=-1,mph=0;
    bool sliding=false,driftReady=false,panning=false;
    bool steal=false,talk=false,running=false;
    unsigned heldActions=0;
    bool canRace=false,racing=false;
    bool operator==(const Feedback& rhs) const {
        auto same=[](const bw::Stick& a,const bw::Stick& b){
            return a.active==b.active && a.x==b.x && a.y==b.y &&
                   a.thumbX==b.thumbX && a.thumbY==b.thumbY;
        };
        return canRace==rhs.canRace && racing==rhs.racing && replay==rhs.replay && walking==rhs.walking && portrait==rhs.portrait &&
            exitCar==rhs.exitCar && enterCar==rhs.enterCar && mph==rhs.mph &&
            sliding==rhs.sliding && driftReady==rhs.driftReady && panning==rhs.panning &&
            steal==rhs.steal && talk==rhs.talk &&
            running==rhs.running && heldActions==rhs.heldActions &&
            radius==rhs.radius && same(left,rhs.left) && same(right,rhs.right);
    }
};
std::mutex inputLock;
bw::tv::Controller input;
Feedback feedback;
bool paintQueued=false;
bool clearOnReturn=false;

// Only UIKit's main queue reads or updates these values.
CGSize activePixels{},offeredPixels{};
void returnToPhone();
UIScreenMode* bestMode(UIScreen* panel){
    UIScreenMode* best=panel.currentMode;
    auto score=[](UIScreenMode* mode){
        return mode ? bw::tv::modeScore(mode.size.width,mode.size.height,mode.pixelAspectRatio) : 0.;
    };
    for(UIScreenMode* mode in panel.availableModes)if(score(mode)>score(best))best=mode;
    return best;
}
CGFloat externalScale(UIWindow* window){
    UIScreen* screen=window.windowScene.screen;
    CGSize points=window.bounds.size;
    CGSize mode=screen.currentMode.size;
    return bw::tv::backingScale(points.width,points.height,mode.width,mode.height,screen.nativeScale);
}
}

@interface BWPad : UIView
@end

@implementation BWPad
- (void)playHere:(UIButton*)sender {
    // Finish delivery of this touch before removing the controller.
    dispatch_async(dispatch_get_main_queue(),^{
        if(sender.superview==self && self.window)returnToPhone();
    });
}
- (void)layoutSubviews {
    [super layoutSubviews];
    const CGSize size=self.bounds.size;
    std::lock_guard<std::mutex> lock(inputLock);
    input.aspect=size.height>0 ? size.width/size.height : 0;
}
- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    const CGSize s=self.bounds.size;
    if(s.width<=0 || s.height<=0)return;
    for(UITouch* t in touches){
        const CGPoint p=[t locationInView:self];
        std::lock_guard<std::mutex> lock(inputLock);
        input.begin((uintptr_t)t,p.x/s.width,p.y/s.height);
    }
}
- (void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    const CGSize s=self.bounds.size;
    if(s.width<=0 || s.height<=0)return;
    for(UITouch* t in touches){
        const CGPoint p=[t locationInView:self];
        std::lock_guard<std::mutex> lock(inputLock);
        input.move((uintptr_t)t,p.x/s.width,p.y/s.height);
    }
}
- (void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    std::lock_guard<std::mutex> lock(inputLock);
    for(UITouch* t in touches)input.end((uintptr_t)t,false);
}
- (void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    std::lock_guard<std::mutex> lock(inputLock);
    for(UITouch* t in touches)input.end((uintptr_t)t,true);
}
- (void)drawRect:(CGRect)rect {
    Feedback state;
    {
        std::lock_guard<std::mutex> lock(inputLock);
        state=feedback;
    }
    const CGFloat w=self.bounds.size.width,h=self.bounds.size.height,k=MIN(w/820.,h/385.);
    UIColor* white=UIColor.whiteColor;
    UIColor* dim=[UIColor colorWithRed:.65 green:.72 blue:.78 alpha:1];
    UIColor* accent=[UIColor colorWithRed:1 green:.56 blue:.26 alpha:1];
    UIColor* surface=[UIColor colorWithRed:.10 green:.15 blue:.20 alpha:1];
    auto text=[&](NSString* label,CGFloat x,CGFloat y,CGFloat size,UIColor* ink){
        UIFont* font=[UIFont monospacedDigitSystemFontOfSize:size*k weight:UIFontWeightSemibold];
        NSDictionary* attrs=@{NSFontAttributeName:font,NSForegroundColorAttributeName:ink};
        const CGSize s=[label sizeWithAttributes:attrs];
        [label drawAtPoint:CGPointMake(x-s.width*.5,y-s.height*.5) withAttributes:attrs];
    };
    if(w<=0 || h<=0)return;
    using Menu=bw::MenuLayout;
    const Menu menu(w/h);
    auto button=[&](CGFloat fraction,NSString* label,NSString* symbol){
        const CGFloat x=fraction*w,y=h*Menu::y,bw=menu.width*w,bh=menu.height*h;
        UIBezierPath* pill=[UIBezierPath bezierPathWithRoundedRect:CGRectMake(x-bw*.5,y-bh*.5,bw,bh)
                                                     cornerRadius:bh*.5];
        [surface setFill];
        [pill fill];
        [[white colorWithAlphaComponent:.26] setStroke];
        pill.lineWidth=k;
        [pill stroke];
        UIImageSymbolConfiguration* config=[UIImageSymbolConfiguration configurationWithPointSize:14*k
            weight:UIImageSymbolWeightSemibold];
        UIImage* image=[[UIImage systemImageNamed:symbol withConfiguration:config]
            imageWithTintColor:accent renderingMode:UIImageRenderingModeAlwaysOriginal];
        const CGFloat gap=image?6*k:0;
        const CGFloat width=[label sizeWithAttributes:@{NSFontAttributeName:
            [UIFont monospacedDigitSystemFontOfSize:12*k weight:UIFontWeightSemibold]}].width;
        [image drawAtPoint:CGPointMake(x-(width+gap+image.size.width)*.5,y-image.size.height*.5)];
        text(label,x+(image.size.width+gap)*.5,y,12,white);
    };
    if(!state.replay){
        if(state.portrait>=0){
            button(Menu::reset,@"Drive",@"steeringwheel");
            if(state.portrait==7)button(Menu::street,@"Drive",@"steeringwheel");
            else button(Menu::street,@"Next",@"forward.end");
        }else{
            if(state.canRace)button(Menu::race,@"Race",@"flag.checkered");
            button(Menu::reset,state.racing?@"Retry":@"Reset",@"arrow.counterclockwise");
            if(!state.walking && state.exitCar){
                button(Menu::street,@"Street",@"camera");
                button(Menu::exit,@"Exit car",@"rectangle.portrait.and.arrow.right");
            }
        }
    }
    if(state.replay || state.racing)button(Menu::replay,@"Drive",@"steeringwheel");
    else button(Menu::replay,@"Replay",@"play.fill");
    // Report the drawable the engine actually allocated, independent of
    // the television's marketing resolution or AirPlay transport quality.
    CAMetalLayer* layer=(CAMetalLayer*)[IOSAppDelegate GetDelegate].IOSView.layer;
    CGSize pixels=layer.drawableSize;
    auto dims=[](CGSize s)->NSString*{
        return s.width && s.height ? [NSString stringWithFormat:@"%.0f × %.0f",s.width,s.height] : @"…";
    };
    text([NSString stringWithFormat:@"GAME   %@",dims(pixels)],w*.5,h*.26,14,accent);
    text([NSString stringWithFormat:@"iOS MODE   %@     /     MAX   %@",dims(activePixels),dims(offeredPixels)],
         w*.5,h*.33,12,dim);
    NSString* caption=state.replay ? @"Replay" : state.portrait>=0 ? @"Street" : state.walking ? @"On foot" :
        [NSString stringWithFormat:@"%d mph",state.mph];
    text(caption,w*.5,h*.465,30,white);
    if(state.replay || state.portrait>=0)return;
    auto circle=[](double cx,double cy,double radius){
        return [UIBezierPath bezierPathWithOvalInRect:CGRectMake(cx-radius,cy-radius,2*radius,2*radius)];
    };
    auto stick=[&](const bw::Stick& s,bool left){
        const double r=state.radius*h,x=s.x*w,y=s.y*h;
        [surface setFill];
        UIBezierPath* rim=circle(x,y,r);
        [rim fill];
        rim.lineWidth=2*k;
        [(s.active ? accent : dim) setStroke];
        [rim stroke];
        if(state.running)[circle(x,y,r*1.08) stroke];
        UIBezierPath* axes=[UIBezierPath bezierPath];
        if(state.walking || left){
            [axes moveToPoint:CGPointMake(x-.8*r,y)];
            [axes addLineToPoint:CGPointMake(x+.8*r,y)];
        }
        if(state.walking || !left){
            [axes moveToPoint:CGPointMake(x,y-.8*r)];
            [axes addLineToPoint:CGPointMake(x,y+.8*r)];
        }
        [axes stroke];
        [(s.active ? accent : dim) setFill];
        [circle(s.thumbX*w,s.thumbY*h,.36*r) fill];
        text(state.walking ? (state.running ? @"SPRINT" : @"MOVE") : (left ? @"STEER" : @"GAS"),x,y-r-15*k,13,white);
        if(state.walking && !s.active)text(@"OUTER EDGE TO RUN",x,y+r+14*k,10,dim);
        if(!state.walking && !left){
            NSString* label=state.sliding?@"DRIFT":state.driftReady?@"BRAKE TO DRIFT":@"BRAKE / R";
            text(label,x,y+r+14*k,11,state.sliding || state.driftReady?accent:dim);
        }
    };
    stick(state.left,true);
    if(state.walking && w>0 && h>0){
        const bw::WalkLayout layout(w/h);
        for(const auto& key:layout.buttons){
            const bool talk=key.key==bw::WalkKey::Talk;
            const bool available=talk?state.talk:state.enterCar;
            const bool pressed=(state.heldActions&unsigned(key.key))!=0;
            NSString* label=talk?@"TALK":state.steal?@"STEAL":@"ENTER";
            const double x=w*key.x,y=h*key.y,r=h*key.radius;
            UIBezierPath* rim=circle(x,y,r);
            [(pressed?accent:surface) setFill];
            [rim fill];
            [(pressed?white:available?accent:dim) setStroke];
            rim.lineWidth=(available?2.5:1.25)*k;
            [rim stroke];
            if(pressed)[circle(x,y,r+4*k) stroke];
            UIColor* ink=pressed?surface:available?white:dim;
            [ink setStroke];
            UIBezierPath* icon=[UIBezierPath bezierPath];
            icon.lineCapStyle=kCGLineCapRound;
            icon.lineWidth=2*k;
            key.icon([&](double ax,double ay,double bx,double by){
                [icon moveToPoint:CGPointMake(x+ax*r,y+ay*r)];
                [icon addLineToPoint:CGPointMake(x+bx*r,y+by*r)];
            });
            [icon stroke];
            text(label,x,y+.43*r,10,ink);
        }
    }else stick(state.right,false);
    text(@"DRAG TO LOOK",w*.5,h*.73,12,state.panning?accent:dim);
}
@end

@interface BWExternalScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic,retain) UIWindow* window;
@end

namespace {
BWPad* pad=nil;
BWExternalScene* display=nil;
bool ready=false;
bw::tv::DisplayRoute route;
void reconcile();
bool visibleExternal(){
    UIWindowScene* scene=display.window.windowScene;
    if(!scene || ![UIApplication.sharedApplication.connectedScenes containsObject:scene])return false;
    const auto state=scene.activationState;
    // A noninteractive display can be visible without receiving events.
    return (state==UISceneActivationStateForegroundActive || state==UISceneActivationStateForegroundInactive)
        && scene.screen && scene.screen!=[IOSAppDelegate GetDelegate].RootView.window.windowScene.screen;
}
struct PhoneScale {
    float factor=0;
    int requestedX=0,requestedY=0;
} phone;

void cancelPad(){
    std::lock_guard<std::mutex> lock(inputLock);
    for(auto& c:input.contacts)c={};
}

void moveView(UIWindow* window,UIView* parent,bool external){
    IOSAppDelegate* app=[IOSAppDelegate GetDelegate];
    FIOSView* view=app.IOSView;
    [view removeFromSuperview];
    app.Window=window;
    if(external){
        // Preserve the phone profile across external screen changes.
        phone={app.MobileContentScaleFactor,app.RequestedResX,app.RequestedResY};
        app.MobileContentScaleFactor=0;
        app.RequestedResX=0;
        app.RequestedResY=0;
    }else{
        app.MobileContentScaleFactor=phone.factor;
        app.RequestedResX=phone.requestedX;
        app.RequestedResY=phone.requestedY;
    }
    [app CacheScreenProperties];
    view.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    view.frame=parent.bounds;
    if(external)app.MobileContentScaleFactor=externalScale(window);
    view.contentScaleFactor=app.MobileContentScaleFactor>0 ? app.MobileContentScaleFactor : app.NativeScale;
    [parent addSubview:view];
    [view setNeedsLayout];
    [view layoutIfNeeded];
    [app SyncToSceneGeometry];
    [view forceLayoutSubviews];
    NSLog(@"Breakwater %@ target %.0fx%.0f",external ? @"TV" : @"phone",
        view.bounds.size.width*view.contentScaleFactor,view.bounds.size.height*view.contentScaleFactor);
}

void detach(){
    if(!pad)return;
    IOSAppDelegate* app=[IOSAppDelegate GetDelegate];
    {
        std::lock_guard<std::mutex> lock(inputLock);
        input={};
        clearOnReturn=true;
    }
    BWPad* previous=pad;
    pad=nil;
    [previous removeFromSuperview];
    // Control Center can suspend UE. Both geometry sync and forced layout
    // are no-ops while suspended, even with a valid phone window.
    route.restorePending=true;
    if(app.RootView.window && app.IOSView && !CGRectIsEmpty(app.RootView.bounds)){
        moveView(app.RootView.window,app.RootView,false);
        route.restorePending=app.bIsSuspended || !app.bPlatformInit;
    }
    NSLog(@"Breakwater returning to phone pending=%d",int(route.restorePending));
    // A phone scene can reconnect while the external scene remains alive.
    // Retain the TV window until its own sceneDidDisconnect callback.
    display.window.hidden=YES;
}

void returnToPhone(){
    route.playHere();
    detach();
}

// The mode list can arrive after the scene connects. A bounded retry on
// activation and a read-only response to mode changes prevent retry loops
// when a receiver declines the requested mode.
void refreshDisplay(bool request){
    UIWindow* tv=display.window;
    if(!tv || !pad)return;
    if(!visibleExternal()){detach();return;}
    UIScreen* screen=tv.windowScene.screen;
    UIScreenMode* best=bestMode(screen);
    if(request && best && best!=screen.currentMode)screen.currentMode=best;
    activePixels=screen.currentMode.size;
    offeredPixels=best.size;
    [pad setNeedsDisplay];
    if(CGRectIsEmpty(tv.bounds))return;
    IOSAppDelegate* app=[IOSAppDelegate GetDelegate];
    FIOSView* view=app.IOSView;
    if(view.window!=tv)return;
    const CGFloat scale=externalScale(tv);
    const bool resize=!CGSizeEqualToSize(view.bounds.size,tv.bounds.size) ||
        std::abs(view.contentScaleFactor-scale)>.0001 || std::abs(app.MobileContentScaleFactor-scale)>.0001;
    NSLog(@"Breakwater iOS mode %.0fx%.0f max %.0fx%.0f scale %.3f",
          activePixels.width,activePixels.height,offeredPixels.width,offeredPixels.height,scale);
    if(!resize)return;
    [app CacheScreenProperties];
    app.MobileContentScaleFactor=scale;
    tv.rootViewController.view.frame=tv.bounds;
    view.contentScaleFactor=scale;
    view.frame=tv.rootViewController.view.bounds;
    [app SyncToSceneGeometry];
    [view forceLayoutSubviews];
    NSLog(@"Breakwater TV target %.0fx%.0f",view.bounds.size.width*scale,view.bounds.size.height*scale);
}
void checkAfterConnect(){
    UIWindow* tv=display.window;
    if(!tv || !pad)return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if(tv==display.window)refreshDisplay(true);
    });
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,3*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if(tv==display.window)refreshDisplay(false);
    });
}

void reconcile(){
    if(!ready)return;
    IOSAppDelegate* app=[IOSAppDelegate GetDelegate];
    const bool phoneReady=app.RootView.window && app.IOSView && app.bPlatformInit &&
        !app.bIsSuspended && !CGRectIsEmpty(app.RootView.bounds);
    using Action=bw::tv::DisplayRoute::Action;
    auto action=route.next(pad!=nil,phoneReady,visibleExternal());
    if(action==Action::Return){detach();return;}
    if(action==Action::Restore){
        route.restorePending=false;
        moveView(app.RootView.window,app.RootView,false);
        action=route.next(false,phoneReady,visibleExternal());
    }
    if(action!=Action::Attach)return;
    UIWindow* tv=display.window;
    if(!tv || CGRectIsEmpty(tv.bounds))return;
    tv.hidden=NO;
    UIView* host=tv.rootViewController.view;
    host.frame=tv.bounds;
    moveView(tv,host,true);
    BWPad* controls=[[BWPad alloc] initWithFrame:app.RootView.bounds];
    controls.multipleTouchEnabled=YES;
    controls.backgroundColor=[UIColor colorWithRed:.035 green:.057 blue:.082 alpha:1];
    controls.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    controls.contentMode=UIViewContentModeRedraw;
    UIButton* local=[UIButton buttonWithType:UIButtonTypeSystem];
    [local setTitle:@"PLAY HERE" forState:UIControlStateNormal];
    local.accessibilityLabel=@"Play on this iPhone";
    local.tintColor=[UIColor colorWithRed:1 green:.56 blue:.26 alpha:1];
    local.titleLabel.font=[UIFont systemFontOfSize:14 weight:UIFontWeightSemibold];
    local.frame=CGRectMake(CGRectGetMidX(controls.bounds)-64,controls.bounds.size.height*.59-22,128,44);
    local.autoresizingMask=UIViewAutoresizingFlexibleLeftMargin|UIViewAutoresizingFlexibleRightMargin|
        UIViewAutoresizingFlexibleTopMargin|UIViewAutoresizingFlexibleBottomMargin;
    [local addTarget:controls action:@selector(playHere:) forControlEvents:UIControlEventTouchUpInside];
    [controls addSubview:local];
    [app.RootView addSubview:controls];
    pad=controls;
    [controls release];
    refreshDisplay(false);
    checkAfterConnect();
    const CGSize size=pad.bounds.size;
    std::lock_guard<std::mutex> lock(inputLock);
    input={};
    input.active=true;
    input.aspect=size.height>0 ? size.width/size.height : 0;
}
}

@implementation BWExternalScene
- (void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options {
    if(![scene isKindOfClass:UIWindowScene.class])return;
    if(display && visibleExternal())return;
    detach();
    route.connected();
    UIWindowScene* external=(UIWindowScene*)scene;
    UIScreen* panel=external.screen;
    UIScreenMode* best=bestMode(panel);
    if(best && best!=panel.currentMode)panel.currentMode=best;
    panel.overscanCompensation=UIScreenOverscanCompensationNone;
    self.window=[[[UIWindow alloc] initWithWindowScene:external] autorelease];
    self.window.rootViewController=[[[UIViewController alloc] init] autorelease];
    display=self;
    self.window.hidden=NO;
    // Wait for presentation. Merely creating a scene does not mean that
    // UIKit has put the game on a television.
    if(visibleExternal())route.foreground();
    dispatch_async(dispatch_get_main_queue(),^{reconcile();});
}
- (void)sceneWillEnterForeground:(UIScene*)scene {
    if(display!=self)return;
    route.foreground();
    dispatch_async(dispatch_get_main_queue(),^{reconcile();});
}
- (void)sceneDidBecomeActive:(UIScene*)scene {
    if(display!=self)return;
    route.foreground();
    if(!pad)reconcile();
    else checkAfterConnect();
}
- (void)sceneDidEnterBackground:(UIScene*)scene {
    if(display!=self)return;
    route.background();
    NSLog(@"Breakwater TV scene background");
    detach();
}
- (void)sceneDidDisconnect:(UIScene*)scene {
    if(display==self){
        route.background();
        detach();
        display=nil;
    }
    self.window=nil;
}
@end

namespace {
void checkAfterActivation(){
    // Run after the phone scene delegate has resumed Unreal, and check
    // again after UIKit has settled the set of connected scenes.
    dispatch_async(dispatch_get_main_queue(),^{reconcile();});
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,350*NSEC_PER_MSEC),dispatch_get_main_queue(),^{reconcile();});
}
void install(){
    ready=true;
    NSNotificationCenter* center=NSNotificationCenter.defaultCenter;
    [center addObserverForName:UIScreenModeDidChangeNotification object:nil queue:NSOperationQueue.mainQueue
                    usingBlock:^(NSNotification* note){
        if(note.object!=display.window.windowScene.screen)return;
        dispatch_async(dispatch_get_main_queue(),^{ refreshDisplay(false); });
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{
            [pad setNeedsDisplay];
        });
    }];
    // A receiver can drop before UIKit retires the accessory scene. Use
    // the screen event only as an early exit for that exact TV, never to
    // initiate routing or infer availability from the screen count.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    [center addObserverForName:UIScreenDidDisconnectNotification object:nil queue:NSOperationQueue.mainQueue
                    usingBlock:^(NSNotification* note){
        if(!display || note.object!=display.window.windowScene.screen)return;
        route.background();
        NSLog(@"Breakwater TV screen disconnected");
        detach();
    }];
#pragma clang diagnostic pop
    [center addObserverForName:UISceneDidDisconnectNotification object:nil queue:NSOperationQueue.mainQueue
                    usingBlock:^(NSNotification* note){
        UIScene* scene=note.object;
        if(scene==display.window.windowScene){
            route.background();
            detach();
        }else if([scene.session.role isEqualToString:UIWindowSceneSessionRoleApplication])detach();
    }];
    [center addObserverForName:UISceneDidActivateNotification object:nil queue:NSOperationQueue.mainQueue
                    usingBlock:^(NSNotification* note){ checkAfterActivation(); }];
    [center addObserverForName:UISceneWillDeactivateNotification object:nil queue:NSOperationQueue.mainQueue
                    usingBlock:^(NSNotification* note){ cancelPad(); }];
    [center addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue
                    usingBlock:^(NSNotification* note){ cancelPad(); }];
    [center addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue
                    usingBlock:^(NSNotification* note){ checkAfterActivation(); }];
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 270000
    if(@available(iOS 27.0,*)){
        UISceneConfiguration* config=[UISceneConfiguration configurationWithName:@"Breakwater Display"
            sessionRole:UIWindowSceneSessionRoleExternalDisplayNonInteractive];
        config.delegateClass=BWExternalScene.class;
        UISceneAccessory* accessory=[UISceneAccessory externalNonInteractiveSceneAccessoryWithConfiguration:config];
        static UISceneAccessoryRegistration* registration=nil;
        registration=[[[IOSAppDelegate GetDelegate].IOSController registerSceneAccessory:accessory] retain];
    }
#endif
    reconcile();
}
}

namespace bw::tv {
bool connected(){
    std::lock_guard<std::mutex> lock(inputLock);
    return input.active;
}
bool read(Finger (&fingers)[5],double& aspect){
    static dispatch_once_t token;
    dispatch_once(&token,^{dispatch_async(dispatch_get_main_queue(),^{install();});});
    std::lock_guard<std::mutex> lock(inputLock);
    if(!input.active && !clearOnReturn)return false;
    input.poll(fingers);
    clearOnReturn=false;
    if(input.active)aspect=input.aspect;
    return input.active;
}
void show(const TouchDrive& pads,bool replay,int portrait,bool onFoot,bool canExit,bool canEnter,int mph,
          bool canSteal,bool canTalk,bool canRace,bool racing){
    // Acknowledge each new action once, on the phone, including when the
    // game view is on the external screen. Never vibrate on a held contact.
    if(pads.tapped)dispatch_async(dispatch_get_main_queue(),^{
        static UIImpactFeedbackGenerator* press=[[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];
        [press impactOccurred];
    });
    std::lock_guard<std::mutex> lock(inputLock);
    if(!input.active)return;
    const Feedback next{pads.left,pads.right,pads.radius,replay,onFoot,canExit,canEnter,portrait,mph,
                        pads.sliding,pads.driftReady,pads.panning,canSteal,canTalk,pads.running,pads.heldActions,canRace,racing};
    if(feedback==next)return;
    feedback=next;
    if(paintQueued)return;
    paintQueued=true;
    dispatch_async(dispatch_get_main_queue(),^{
        {
            std::lock_guard<std::mutex> guard(inputLock);
            paintQueued=false;
        }
        [pad setNeedsDisplay];
    });
}
}
