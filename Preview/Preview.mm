// Lightweight viewport for checking the same mesh buffers and fixed-step simulation
// while the full Unreal toolchain is offline. No third-party dependencies.
#import <TargetConditionals.h>
#if TARGET_OS_OSX
#import <Cocoa/Cocoa.h>
#define Color NSColor
#else
#import <UIKit/UIKit.h>
#define Color UIColor
#endif
#import <SceneKit/SceneKit.h>
#include "Chase.h"
#include "../Source/Breakwater/Street.h"

static SCNNode *geometry(const bw::Mesh& mesh){
    struct P {float x,y,z,nx,ny,nz,r,g,b,a;};
    std::vector<P> vertices;
    vertices.reserve(mesh.data.size());
    // Map Unreal's Z-up scene into SceneKit's right-handed Y-up world.
    for(size_t i=0;i<mesh.data.size();i+=3)for(int k:{0,2,1}){
        auto v=mesh.data[i+k];
        auto linear=[](unsigned x){return std::pow((x&255)/255.f,2.2f);};
        vertices.push_back({v.pos.x,v.pos.z,v.pos.y,v.n.x,v.n.z,v.n.y,
            linear(v.rgb>>16),linear(v.rgb>>8),linear(v.rgb),1});
    }
    NSData *bytes=[NSData dataWithBytes:vertices.data() length:vertices.size()*sizeof(P)];
    auto src=[&](SCNGeometrySourceSemantic channel,int width,int off){
        return [SCNGeometrySource geometrySourceWithData:bytes semantic:channel vectorCount:vertices.size()
            floatComponents:YES componentsPerVector:width bytesPerComponent:4 dataOffset:off dataStride:sizeof(P)];
    };
    std::vector<uint32_t> order(vertices.size());
    for(size_t i=0;i<vertices.size();i++) order[i]=uint32_t(i);
    NSData *indexData=[NSData dataWithBytes:order.data() length:order.size()*4];
    SCNGeometryElement *element=[SCNGeometryElement geometryElementWithData:indexData primitiveType:SCNGeometryPrimitiveTypeTriangles
        primitiveCount:vertices.size()/3 bytesPerIndex:4];
    SCNGeometry *g=[SCNGeometry geometryWithSources:@[src(SCNGeometrySourceSemanticVertex,3,0),
        src(SCNGeometrySourceSemanticNormal,3,12),src(SCNGeometrySourceSemanticColor,4,24)] elements:@[element]];
    SCNMaterial *mat=[SCNMaterial material];
    mat.lightingModelName=SCNLightingModelBlinn;
    mat.diffuse.contents=Color.whiteColor;
    mat.specular.contents=[Color colorWithWhite:0.17 alpha:1];
    mat.shininess=.36;
    g.materials=@[mat];
    return [SCNNode nodeWithGeometry:g];
}

static void place(SCNNode *node,bw::Pose p){
    node.position=SCNVector3Make(p.x,0,p.y);
    node.eulerAngles=SCNVector3Make(0,-p.yaw,0);
}
@interface RoadView: SCNView {
    bw::Drive sim;
    bw::Clock fixed;
    bw::Timing stats;
    SCNNode *player,*camera,*traffic[6],*walkers[2];
    CFTimeInterval last;
    BOOL left,right,gas,brake;
    CATextLayer *status,*hint,*buttons[6];
#if !TARGET_OS_OSX
    NSMutableSet<UITouch*> *fingers;
#endif
}
-(void)start;
@end

@implementation RoadView
-(CATextLayer*)label:(CGFloat)sz {
    CATextLayer* text=[CATextLayer layer];
    text.alignmentMode=kCAAlignmentCenter;
    text.foregroundColor=Color.whiteColor.CGColor;
    text.backgroundColor=[Color colorWithRed:.025 green:.065 blue:.10 alpha:.78].CGColor;
    text.cornerRadius=8;
    text.contentsScale=3;
    text.fontSize=sz;
    [self.layer addSublayer:text];
    return text;
}
-(void)start {
    SCNScene* scene=[SCNScene scene];
    self.scene=scene;
    scene.background.contents=[Color colorWithRed:.55 green:.75 blue:.88 alpha:1];
    scene.fogColor=[Color colorWithRed:.96 green:.84 blue:.72 alpha:1];
    scene.fogStartDistance=55;scene.fogEndDistance=345;
    auto add=[&](SCNNode *n){[scene.rootNode addChildNode:n];return n;};
    add(geometry(bw::street()));
    player=add(geometry(bw::coupe()));
    unsigned colors[]={0x348a96,0xe5dec8,0x274154,0xd9a044,0x993a2f,0x86a5ab};
    for(int i=0;i<6;i++)traffic[i]=add(geometry(bw::coupe(colors[i])));
    for(int i=0;i<2;i++)walkers[i]=add(geometry(bw::pedestrian()));
    SCNNode *sun=add([SCNNode node]);
    sun.light=[SCNLight light];sun.light.type=SCNLightTypeDirectional;
    sun.light.color=[Color colorWithRed:1 green:.865 blue:.695 alpha:1];
    sun.light.intensity=1300;sun.light.castsShadow=YES;
    sun.light.shadowMapSize=CGSizeMake(2048,2048);
    sun.light.maximumShadowDistance=55;
    sun.light.automaticallyAdjustsShadowProjection=YES;
    sun.light.shadowSampleCount=6;sun.light.shadowRadius=3;
    sun.position=SCNVector3Make(15,16,23);[sun lookAt:SCNVector3Zero];
    SCNNode *fill=add([SCNNode node]);fill.light=[SCNLight light];
    fill.light.type=SCNLightTypeAmbient;
    fill.light.color=[Color colorWithRed:.71 green:.84 blue:1 alpha:1];fill.light.intensity=660;
    camera=add([SCNNode node]);camera.camera=[SCNCamera camera];
    camera.camera.projectionDirection=SCNCameraProjectionDirectionHorizontal;
    camera.camera.fieldOfView=78;camera.camera.zNear=.1;camera.camera.zFar=600;
    self.pointOfView=camera;
    self.antialiasingMode=SCNAntialiasingModeMultisampling2X;
    self.preferredFramesPerSecond=60;
    self.playing=YES;
#if TARGET_OS_OSX
    self.wantsLayer=YES;
#else
    self.multipleTouchEnabled=YES;
    fingers=[NSMutableSet set];
#endif
    status=[self label:15];hint=[self label:14];
#if !TARGET_OS_OSX
    NSArray *titles=@[@"◀",@"▶",@"RESET",@"REPLAY",@"BRAKE",@"GAS"];
    for(int i=0;i<6;i++){buttons[i]=[self label:15]; buttons[i].string=titles[i];}
#endif
    [self frameUpdate];
    [NSTimer scheduledTimerWithTimeInterval:1./60 target:self selector:@selector(frameUpdate) userInfo:nil repeats:YES];
}
-(void)restart:(BOOL)replay{
    sim.reset(replay);fixed={};stats={};last=0;
}
-(void)frameUpdate {
    CFTimeInterval now=CACurrentMediaTime();
    double dt=last?now-last:0;last=now;
    fixed.advance(sim,{double(right-left),double(gas-brake)},dt);
    stats.add(dt);
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    place(player,sim.car);
    for(int i=0;i<6;i++)place(traffic[i],bw::traffic(i,sim.time));
    for(int i=0;i<2;i++){
        place(walkers[i],sim.personPose(i));
        walkers[i].position=SCNVector3Make(walkers[i].position.x,.045*std::abs(std::sin(sim.time*5+i)),walkers[i].position.z);
    }
    aimChaseCamera(camera,sim.car);
    camera.camera.fieldOfView=78+.4*std::abs(sim.speed);
    [SCNTransaction commit];
    CGFloat w=self.bounds.size.width,h=self.bounds.size.height;
    [CATransaction begin];[CATransaction setDisableActions:YES];
#if TARGET_OS_OSX
    status.frame=CGRectMake(w*.25,h-58,w*.5,28);
    hint.frame=CGRectMake(w*.16,26,w*.68,28);
    hint.string=@"WASD    Drive         R    Reset         B    Toggle replay";
#else
    status.frame=CGRectMake(w*.18,16,w*.64,26);
    double edges[]={.056,.18,.34,.5,.66,.82,.944};
    for(int i=0;i<6;i++)buttons[i].frame=CGRectMake(w*edges[i]+3,h-74,w*(edges[i+1]-edges[i])-6,37);
    buttons[3].string=sim.demo?@"DRIVE":@"REPLAY";
#endif
    status.string=[NSString stringWithFormat:@"BREAKWATER     /     %@     ·     %02d MPH     ·     %02d:%02d",
        sim.demo?@"REPLAY":@"HARBOR",int(std::abs(sim.speed)*2.237),int(sim.time)/60,int(sim.time)%60];
    [CATransaction commit];
}
#if TARGET_OS_OSX
-(BOOL)acceptsFirstResponder{return YES;}
-(void)setKey:(NSEvent*)e pressed:(BOOL)b {
    switch(e.keyCode){
        case 0:case 123:left=b;break;case 2:case 124:right=b;break;
        case 13:case 126:gas=b;break;case 1:case 125:brake=b;break;
        case 15:if(b&&!e.isARepeat)[self restart:NO];break;
        case 11:if(b&&!e.isARepeat)[self restart:!sim.demo];break;
    }
}
-(void)keyDown:(NSEvent*)e{[self setKey:e pressed:YES];}
-(void)keyUp:(NSEvent*)e{[self setKey:e pressed:NO];}
#else
-(void)refreshInput{
    left=right=gas=brake=NO;
    for(UITouch *touch in fingers){
        CGPoint p=[touch locationInView:self];CGFloat x=p.x/self.bounds.size.width;
        if(x<.18)left=YES;else if(x<.34)right=YES;
        else if(x>=.66&&x<.82)brake=YES;else if(x>=.82)gas=YES;
    }
}
-(void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{
    for(UITouch *touch in touches){
        CGPoint p=[touch locationInView:self];CGFloat x=p.x/self.bounds.size.width;
        if(x>=.34&&x<.66&&p.y>self.bounds.size.height*.52)[self restart:x>.5&&!sim.demo];
        else [fingers addObject:touch];
    }
    [self refreshInput];
}
-(void)touchesMoved:(NSSet*)touches withEvent:(UIEvent*)e{[self refreshInput];}
-(void)touchesEnded:(NSSet*)touches withEvent:(UIEvent*)e{[fingers minusSet:touches];[self refreshInput];}
-(void)touchesCancelled:(NSSet*)touches withEvent:(UIEvent*)e{[self touchesEnded:touches withEvent:e];}
#endif
@end
#if TARGET_OS_OSX
int main(){
    @autoreleasepool {
        NSApplication* app=NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSMenu *menu=[NSMenu new];
        NSMenu *applicationMenu=[NSMenu new];
        [applicationMenu addItemWithTitle:@"Quit Breakwater" action:@selector(terminate:) keyEquivalent:@"q"];
        [menu addItemWithTitle:@"" action:nil keyEquivalent:@""].submenu=applicationMenu;
        app.mainMenu=menu;
        NSRect frame=NSMakeRect(0,0,1120,630);
        NSWindow* win=[[NSWindow alloc] initWithContentRect:frame styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
        win.title=@"Breakwater  /  Driving preview";
        RoadView *view=[[RoadView alloc]initWithFrame:frame options:nil];
        win.contentView=view;
        [win center];[win makeKeyAndOrderFront:nil];[win makeFirstResponder:view];
        [view start];[app activateIgnoringOtherApps:YES];
        [NSNotificationCenter.defaultCenter addObserverForName:NSWindowWillCloseNotification object:win queue:nil usingBlock:^(NSNotification *note){[NSApp terminate:nil];}];
        [app run];
    }
}
#else
@interface AppDelegate:UIResponder<UIApplicationDelegate>
@end
@implementation AppDelegate
@end
@interface HarborWindow:UIResponder<UIWindowSceneDelegate>
@property(strong,nonatomic) UIWindow *window;
@end
@implementation HarborWindow
-(void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options{
    self.window=[[UIWindow alloc]initWithWindowScene:(UIWindowScene*)scene];
    UIViewController* vc=[UIViewController new];
    RoadView* view=[[RoadView alloc]initWithFrame:self.window.bounds options:nil];
    vc.view=view;self.window.rootViewController=vc;
    [self.window makeKeyAndVisible];[view start];
}
@end
int main(int argc,char**argv){@autoreleasepool{return UIApplicationMain(argc,argv,nil,NSStringFromClass(AppDelegate.class));}}
#endif
