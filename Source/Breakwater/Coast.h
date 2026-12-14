#pragma once
#include "Street.h"
#include "WaterfrontLandmarks.h"

namespace bw {
// The opposite shores use local coordinates. +X runs along the sea wall,
// +Y towards the bay. Only water-facing elevations need fine detailing.
inline void coast(Mesh& solid,Mesh& glow,Mesh& panes){
    const V z(0,0,1);
    constexpr RGB limestone=0xddd4c1, silver=0xacb7b8, iron=0x4d6269, warm=0xffca89;
    constexpr RGB shell[]={0xe8dcca,0xafa8a5,0xbacdcf,0xc4b29e,0x959ba3,0xdad5c5};
    constexpr RGB tint[]={0x5b8493,0x52707b,0x658487,0x577185,0x64727c,0x667888};
    for(int district=0;district<4;district++){
        // The bridge opens onto the lower headland. The port, high-rise
        // financial district and residential strand each get their own profile.
        double yaw=(district+1)*turn;
        V tangent(std::cos(yaw),std::sin(yaw),0),inward(-tangent.y,tangent.x,0);
        double distance[]={290.,373.,305.,276.};
        V center=V(60,-50,0)-inward*distance[district];
        auto at=[&](double x,double y,double h){return center+tangent*x+inward*y+z*h;};
        auto box=[&](Mesh& mesh,double x,double y,double h,double w,double d,double height,RGB col){
            mesh.box(at(x,y,h),w,d,height,col,yaw);
        };
        auto beam=[&](V a,V b,double r,RGB color){solid.pole(a,b,r,color,4);};
        unsigned state=83107u+district*1601;
        auto random=[&](){state=state*1664525u+1013904223u;return double(state>>8)/16777216.;};
        // A separate sequence keeps the skyline silhouette deterministic as the
        // number of lit rooms changes. Uneven lighting follows whole offices.
        unsigned decor=5329+10183*district;
        auto noise=[&](){decor=1103515245u*decor+12345u;return (decor>>8)*(1./16777216.);};
        constexpr RGB lamps[]={0xb18553,0x956642,0xf4c686,0xd3be97,0x9ea89d,0x779baf,0xac8974};
        constexpr RGB reflection[]={0x365163,0x748c96,0x9aa6af,0x684e48,0x516774,
                                  0x64777e,0x9f867a,0x617980,0x386069,0x38495f};
        // Curtain glazing picks up a cool, dark city reflection on the
        // lower storeys and the brighter atmosphere above neighbouring roofs.
        // Apply this only to the pane vertices, retaining sharp slab edges.
        const auto firstPane=panes.data.size();
        // View-facing battens on distant trusses are cheaper than solid rods.
        auto brace=[&](V a,V b,double width,RGB rgb){
            V n=(b-a).cross(inward).unit()*(width*.5);
            solid.quad(a+n,b+n,b-n,a-n,rgb);
        };
        box(solid,0,-212,-2,940,424,7,0x817d73);
        // Deep blocks are a low-contrast second silhouette thousands of feet
        // across. Reduce exposed edge contrast as the hills recede into haze.
        for(int j=0;j<36;j++){
            double x=-451.+j*26+11*random();
            double y=-204.-147*random();
            double h=(26+random()*54)*(1+.45*std::cos(.021*x+district));
            if(district==1)h*=.5;
            const RGB masonry[]={0x85929c,0xb5a99e,0x9eaaa9,0x8e9499,0xa3a7a4};
            RGB distant=masonry[(j+district)%5];
            double w=23+18*random();
            box(solid,x,y,h/2,w,34,h,distant);
            const int dir=x>0?-1:1;
            double core=x+dir*.31*w;
            if(j%2)box(solid,core,y,h+1,w*.37,28,5,distant);
            if(h<18)continue;
            // Resolve the exposed flanks too. Front-only bands left bright
            // blank party walls visible from the opposite end of the drive.
            RGB shade=j%2?0x61717d:0x727e86;
            double spacing=3.79+.142*(j%4),glassHeight=spacing*(j%3?.62:.39);
            for(double v=3.5;v<h-glassHeight-.5;v+=spacing){
                V a=at(x+w*.469,y+17.19,v),b=a-tangent*(w*.938),up=z*glassHeight;
                solid.quad(a,b,b+up,a+up,shade);
                if(std::abs(x)>68.){
                    V c=at(x+dir*(w*.5+.175),y-16.3*dir,v),e=c+inward*(32.6*dir);
                    solid.quad(c,e,e+up,c+up,j%3?0x526473:0x667785);
                }
            }
            for(int k=-2;k<=2;k++){
                V a=at(x+w*.178*k,y+17.36,2.96),b=a+tangent*(k==1&&j%2?w*.154:.48);
                solid.quad(b,a,a+z*(h-3.),b+z*(h-3.),distant);
            }
            if(h>34 && j%3==1){
                box(solid,core,y+12,h+3,3.25,9,9,0x7c8a98);
                V a=at(core,y+13,h+7.);
                brace(a,a+z*(3.+j%8),.44,iron);
            }
        }
        // A flat sided tower uses a continuous glazed curtain, interrupted by
        // pale slab edges, vertical fins, recessed lit offices and roof plant.
        auto tower=[&](double x,double y,double w,double d,int floors,int style){
            double h=4+3.43*floors;
            RGB wall=shell[style%6],window=tint[(style+district)%6];
            double face=y+d*.5,edge=x+(x<0?1:-1)*w*.5;
            int sign=x<0?1:-1;
            box(panes,x,y,h*.5,w,d,h,window);
            auto strip=[&](Mesh& mesh,double u,double v,double width,double bottom,double height,RGB color){
                V a=at(x+u,face+v,bottom),b=a+tangent*width;
                mesh.quad(b,a,a+z*height,b+z*height,color);
            };
            // Some bays have blinds down. A continuous dark sill separates
            // glass from the projecting slab, even beyond shadow-map range.
            int bays=style%2?8:12;
            const double pitch=w/bays;
            const bool condo=(style==0 || style==3 || style==5) && floors>=5 && y>-120;
            const bool screen=style==1 && floors>6;
            const double aspect=x<0?1.:-1.;
            for(int f=0;f<floors;f++){
                double base=3.43*f+3;
                double thickness=(style%3==0?.38:style%3==1?.85:1.21);
                if(style%4==1 && f%4==3)thickness=1.62;
                if(f>0 && f%9==0 && floors>11)thickness=1.92;
                strip(solid,-w*.5,.12,w,base,thickness,wall);
                strip(solid,-w*.5,.117,w,base-.271,.266,0x263945);
                const int start=int(noise()*bays);
                for(int j=0;j<(f%3==0?3:2);j++){
                    int col=(start+j*(bays/3))%bays;
                    double width=(col+2<bays && noise()<.33?2:1)*pitch;
                    double high=3.12-thickness;
                    const bool lit=noise()<.134;
                    double low=base+thickness+.032;
                    strip(lit?glow:solid,-w*.5+pitch*col+.136,.091,width-.272,low,high,
                          lit?lamps[int(noise()*7)]:reflection[int(noise()*10)]);
                    if(lit && high>1.53)
                        strip(solid,-w*.5+pitch*col+.14,.098,width-.28,low+high*.69,high*.31,0x86755c);
                }
                if(std::abs(x)>45){
                    V a=at(edge+sign*.13,y-sign*d*.5,base),b=a+inward*(sign*d);
                    solid.quad(a,b,b+z*thickness,a+z*thickness,wall);
                    V c=a+inward*(sign*int(7*noise())*d/8.)+z*thickness+tangent*(sign*.032);
                    V e=c+inward*(sign*d*.113),up=z*(3.17-thickness);
                    bool lit=noise()<.12;
                    (lit?glow:solid).quad(c,e,e+up,c+up,lit?lamps[f%7]:reflection[(f+style)%10]);
                }
                // A folded balcony slab projects at one end and recedes at
                // the next. Upper levels rotate the fold along the street.
                // Two unrepeated strips form the fascia and shadowed soffit.
                if(condo){
                    double fold=w*.22*std::sin(f*.72+style);
                    V rear=at(x-w*.49,face+.191,base+.12);
                    V prev=rear+inward*(1.31+.48*std::sin(.57*f));
                    for(int j=0;j<2;j++){
                        double dx=j?w*.49:fold;
                        V next=at(x+dx,face+(j?1.37-.51*std::sin(f*.57):2.88+.21*std::cos(f*.98)),base+.12);
                        V back=at(x+dx,face+.191,base+.12);
                        solid.quad(rear,back,next,prev,0x514d47);
                        solid.quad(next,prev,prev+z*.49,next+z*.49,limestone);
                        panes.quad(next+z*.49,prev+z*.49,prev+z*1.28,next+z*1.28,
                            f%4?0x577277:0x719297);
                        solid.quad(next+z*1.28,prev+z*1.28,prev+z*1.433,next+z*1.433,silver);
                        rear=back;prev=next;
                    }
                    // Cover the sunward exposed return of the end apartment.
                    double overhang=aspect>0?1.37-.51*std::sin(f*.57):1.31+.48*std::sin(f*.57);
                    V tip=at(x+.49*aspect*w,face+overhang,base+.12);
                    V end=tip-inward*3.64+tangent*(.824*aspect);
                    solid.quad(tip,end,end+z*.49,tip+z*.49,limestone);
                    panes.quad(tip+z*.49,end+z*.49,end+z*1.38,tip+z*1.38,0x3d5e69);
                }else if(screen || style==4){
                    // Concrete hoods build up the shadow over a bank of windows.
                    double l=style==4?w*.31:w*.428;
                    V a=at(x-l,face+.25,base+.43),b=a+tangent*(l*2);
                    solid.quad(a,b,b+inward*1.06,a+inward*1.06,0x504b45);
                    V c=a+inward*1.06,e=b+inward*1.06;
                    solid.quad(e,c,c+z*.26,e+z*.26,wall);
                }
                // Keep the same skyline seed when the fenestration changes.
                if(random()<.43)random();
            }
            if(std::abs(x)>45){
                for(int k=1;k<8;k++){
                    V a=at(edge+sign*.19,y+sign*d*(k/8.-.5),2),b=a+inward*(sign*(k%4==0?.75:.27));
                    solid.quad(a,b,b+z*(h-2),a+z*(h-2),style%2?wall:iron);
                }
            }
            for(int j=0;j<=8;j++){
                double width=style%3==1?.68:.25;
                if(j==0||j==8)width=style%2?1.4:.61;
                if(style%4==0 && j%2)continue;
                strip(solid,(j-4)*(w-width)/8.-width*.5,.22,width,2,h-2,style%2?wall:iron);
            }
            if(screen){
                for(int j=0;j<=6;j++){
                    V a=at(x+(j-3)*.138*w,face+.28,3.1);
                    V b=a+inward*1.54+tangent*(.685*aspect);
                    solid.quad(a,b,b+z*(h-3.3),a+z*(h-3.3),j%3?wall:0x977563);
                    V c=b+tangent*(aspect*.31);
                    solid.quad(b,c,c+z*(h-3.3),b+z*(h-3.3),limestone);
                }
            }
            box(solid,x,y,h-.1,w+.9,d+.9,1.21,wall);
            if(floors>8 && style!=4 && style!=2){
                // Roof screen rises just above the air handlers. Offset the
                // mechanical wing so the penthouse does not form a single box.
                double h0=h+.67;
                for(int k=0;k<4;k++){
                    V a=at(x-w*.393,y+d*.351,h0+.56*k),b=a+tangent*(w*.561);
                    solid.quad(b,a,a+z*.277,b+z*.277,0x3f5157);
                }
                double u=x+w*.336;
                for(int k=0;k<2;k++){
                    V base=at(u+k*1.82,y+d*.263,h+.46);
                    brace(base,base+z*(3.8+.47*k),.94,iron);
                    brace(base+z*(3.68+.47*k),base+z*(4.23+.47*k),1.31,0x91908c);
                }
                if(style==3 || style==5){
                    V a=at(x-w*.39,y+d*.417,h+3.89),b=at(x+w*.171,y+d*.417,h+4.88);
                    brace(a,b,.497,silver);
                    for(int k=0;k<=5;k++){
                        V top=a+(b-a)*(k/5.);
                        brace(top,top-z*(1.67+.198*k),.207,iron);
                    }
                }
            }
            box(solid,x-w*.11,y,h+1.52,w*.57,d*.67,3.39,style%2?wall:silver);
            if(style==2 || style==4){
                // A service core with a staggered roof and sunshade fins.
                box(solid,x-sign*w*.398,y,h*.515,w*.18,d+1.04,h*1.03,wall);
                for(int j=-1;j<=1;j++)
                    strip(solid,-sign*w*.398+j*.973,.604,.535,2,h*1.03-2,iron);
                box(panes,x,y,h+3.512,w*.69,d*.766,5.86,window);
                box(solid,x,y,h+6.47,w*.761,d*.795,.626,wall);
            }else if(style==1 || style==5){
                box(solid,x+w*.295,y-4,h+2.23,w*.19,6.43,4.6,0x878077);
                for(int k=0;k<4;k++)
                    strip(solid,-w*.366,d*.01+.136,w*.733,h-2.682+.509*k,.257,0x223848);
                if(floors>9)box(solid,x-w*.192,y,h+3.68,w*.439,d*.59,1.11,0x666b6a);
            }
            if(style%3==0){
                box(solid,x+w*.32,y,h+1.1,w*.19,d*.38,2.38,iron);
                strip(glow,-w*.5,.26,w,h-1.93,.28,style%2?warm:0x8cdbd6);
            }
            if(floors>17){
                double top=h+9+10*random();
                beam(at(x-2,y,h+2),at(x-2,y,top),.182,iron);
                box(glow,x-2,y,top,.69,.69,.84,0xff4a28);
            }
        };
        // Curved hotel wings with a bowed glass facade, balcony ribbons,
        // shadows between levels and two communications masts on the crown.
        auto crescent=[&](double x,double y,int floors){
            double h=4+3.5*floors;
            auto curve=[&](int j,double level,double outset){
                double t=(j-4)*.222;
                return at(x+23*std::sin(t),y+19*std::cos(t)+outset,level);
            };
            box(solid,x,y-6,h*.5,35.6,34,h,limestone);
            for(int j=0;j<8;j++){
                auto panel=[&](Mesh& target,double base,double height,double depth,RGB color){
                    V a=curve(j,base,depth),b=curve(j+1,base,depth);
                    target.quad(b,a,a+z*height,b+z*height,color);
                };
                panel(panes,1,h-.7,0,tint[j/2]);
                for(int f=0;f<floors;f++){
                    double base=3.5*f+3;
                    panel(solid,base,.69,.21,limestone);
                    panel(solid,base-.294,.29,.187,0x314449);
                    if(noise()<.084)panel(glow,base+.9,1.72,.09,lamps[(f+j)%7]);
                    else if(noise()<.52)panel(solid,base+.78,2.261,.076,reflection[int(noise()*10)]);
                    if(f%6==5)panel(solid,base+.72,.51,.24,iron);
                }
                panel(solid,h-.5,1.6,.25,limestone);
                panel(glow,h-.55,.31,.33,0xffffc6);
                beam(curve(j,2,.26),curve(j,h,.26),.117,silver);
                V low=(curve(j,2,.27)+curve(j+1,2,.27))*.5;
                brace(low,low+z*(h-2),.206,0x415661);
            }
            box(panes,x,y,h+2.63,26,17,5.34,0x476075);
            box(solid,x,y,h+5.63,27,18,1,limestone);
            for(int i:{-1,1})beam(at(x+i*7,y,h+6),at(x+i*7,y,h+12),.16,silver);
        };
        // Stepped narrow tower. The stepped spine and split parapet cut into
        // the skyline at the end of the long avenue.
        auto needle=[&](double x,double y,double h){
            box(panes,x,y,h*.5,31,30,h,0x436577);
            for(int i=-3;i<=3;i++){
                double top=h+9-std::abs(i-1)*3;
                box(solid,x+4.8*i,y+15.4,top*.5,.82,1.18,top,silver);
                if(i==1||i==-2)box(glow,x+i*4.8,y+16.06,top-10,.47,.22,20,0xffd797);
            }
            for(int i=1;i<=3;i++){
                double level=h+i*6.;
                box(panes,x+1.42*i,y,level-3.,28-5*i,27-4*i,6,0x607883);
                box(solid,x+1.42*i,y,level,29-5*i,28-4*i,.85,silver);
            }
            for(double level=5;level<h;level+=3.6){
                V a=at(x+15.6,y+15.2,level),b=at(x-15.6,y+15.2,level);
                solid.quad(a,b,b+z*.42,a+z*.42,0x91a8b0);
                if(random()<.45){
                    V q=a-tangent*(2+4.8*int(random()*6));
                    q=q+inward*.084+z*.461;
                    glow.quad(q,q-tangent*3.62,q-tangent*3.62+z*1.53,q+z*1.53,warm);
                }
            }
            // Muted reflected patches, amber corridors and split crown glazing.
            for(int f=0;f<int((h-5)/3.6);f++){
                double base=5+3.6*f;
                for(int j=-3;j<3;j++){
                    if(noise()>.74)continue;
                    double u=x+4.8*j+.466;
                    V a=at(u,y+15.104,base+.49),b=a+tangent*3.875;
                    V top=z*(f%5==0?1.864:2.653);
                    bool lit=noise()<.138;
                    (lit?glow:solid).quad(b,a,a+top,b+top,lit?lamps[(f+3+j)%7]:reflection[int(noise()*10)]);
                    V c=a+tangent*1.83+inward*.122,d=c+tangent*.16;
                    solid.quad(d,c,c+top,d+top,0x263945);
                }
                if(f%5==0){
                    V a=at(x+15.6,y+15.23,base-.611),b=a-tangent*31.2;
                    solid.quad(a,b,b+z*.59,a+z*.59,0x23364a);
                }
            }
            for(int j=1;j<=3;j++){
                double r=(28-j*5)*.5;
                for(int k=-2;k<=2;k++){
                    V a=at(x+1.42*j+r*k*.399,y+13.63-2*j,h+6*(j-1)),b=a+tangent*.44;
                    solid.quad(b,a,a+z*6,b+z*6,limestone);
                }
                V v=at(x+1.42*j+r,y+13.73-2*j,h+6*j-1.136),q=v-tangent*(r*2);
                glow.quad(v,q,q+z*.364,v+z*.364,0x9cbdc5);
            }
            beam(at(x+4,y,h+18),at(x+4,y,h+40),.34,silver);
            box(glow,x+4,y,h+40,.86,.86,1.2,0xff4c2e);
        };
        // A bevelled office tower. The corner columns lean into a pair of
        // offset raked crowns. A triangulated facade wraps the chamfered edges.
        auto sail=[&](double x,double y,int floors,int flip){
            const double h=3.75*floors;
            auto skin=[&](int j,double f,double out){
                constexpr double a[]={-22,-17,-8,1,10,17,22};
                constexpr double d[]={4,12,14,15,14,12,4};
                // f is a floor index, so the winter gardens and diagonals meet.
                double k=f/floors;
                return at(x+a[j]*(1-.287*k)+flip*6.83*k,y+d[j]*(1-.21*k)+out,f*3.75);
            };
            for(int j=0;j<6;j++){
                auto panel=[&](Mesh& target,double f,double df,double offset,RGB color){
                    target.quad(skin(j+1,f,offset),skin(j,f,offset),
                                skin(j,f+df,offset),skin(j+1,f+df,offset),color);
                };
                panel(panes,0,floors,0,j<3?0x415a65:0x426e78);
                for(int f=0;f<floors;f++){
                    panel(solid,f,f%7==0?.238:.102,.17,f%7==0?0x2d3840:0xa99f8a);
                    V a=skin(j,f+.262,.064),b=skin(j+1,f+.262,.064);
                    V c=skin(j,f+.888,.064),d=skin(j+1,f+.888,.064);
                    double left=noise()<.5?.036:.52,right=left+.428;
                    bool lit=noise()<.128;
                    (lit?glow:solid).quad(a+(b-a)*right,a+(b-a)*left,c+(d-c)*left,c+(d-c)*right,
                                         lit?lamps[(f+j)%7]:reflection[int(noise()*10)]);
                }
                double lo=floors+1.4+.859*(flip<0?6-j:j);
                double hi=lo+.859*flip;
                V a=skin(j,floors,0),b=skin(j+1,floors,0);
                V c=skin(j,lo,0),d=skin(j+1,hi,0);
                panes.quad(b,a,c,d,j<3?0x658394:0x425565);
                brace(c,d,1.129,limestone);
                brace(a,c,.537,silver);
                glow.quad(d+inward*.25,c+inward*.25,c+inward*.25+z*.36,d+inward*.25+z*.36,0x8fcad0);
                brace(skin(j,0,.228),skin(j,floors,.228),.291,0x49575e);
                brace((skin(j,0,.228)+skin(j+1,0,.228))*.5,(a+b)*.5+inward*.228,.249,iron);
            }
            for(int j=0;j<3;j++)for(int f=0;f<floors;f+=7){
                int k=j*2;
                int sideA=(j+f)%2?k:k+2,sideB=k*2+2-sideA;
                brace(skin(sideA,f,.56),skin(k+1,f+3.5,1.16),.789,limestone);
                brace(skin(k+1,f+3.5,1.16),skin(sideB,f+7,.56),.789,limestone);
            }
            for(int k:{0,6}){
                V base=skin(k,0,0),top=skin(k,floors,0);
                V a=base-inward*19,b=top-inward*16;
                if(k==0)panes.quad(base,a,b,top,0x2a4855);
                else panes.quad(a,base,top,b,0x2a4855);
                for(int j=1;j<=floors;j++){
                    double t=double(j)/floors;
                    V p=a+(b-a)*t,q=base+(top-base)*t;
                    if(k==0)solid.quad(q,p,p+z*.38,q+z*.38,iron);
                    else solid.quad(p,q,q+z*.38,p+z*.38,iron);
                }
                brace(base+inward*.3,top+inward*.3,.986,bw::cream);
            }
            box(solid,x+flip*6.83,y-3,h+1.43,19,16,3.43,0x576668);
            V peak=skin(flip>0?6:0,floors+6.554,0);
            glow.box(peak,.82,.82,.75,0xff4f35);
        };
        // A partly glazed concrete frame with formwork, perimeter netting,
        // temporary work lights and a counterweighted tower crane.
        auto site=[&](double x,double y,int floors,int direction){
            double roof=3.55*floors;
            constexpr RGB cement=0xb2a393,night=0x414143,net=0x497473,orange=0xcf7032;
            box(solid,x-2,y,roof*.5+3.35,9,11,roof+6.7,cement);
            for(int k=-2;k<=2;k++)for(int sign:{-1,1})
                box(solid,x+6*k,y+9*sign,roof*.5,.77,.92,roof,cement);
            box(panes,x,y,(roof-17.75)*.5,25,19.22,roof-17.75,0x415661);
            for(int k=1;k<=floors;k++){
                double v=k*3.55;
                box(solid,x,y,v,26.5,20.8,.476,cement);
                V a=at(x-13.21,y+10.29,v),b=a+tangent*26.42;
                solid.quad(b-z*.75,a-z*.75,a-z*.236,b-z*.236,k>floors-3?orange:night);
                if(k==floors || k==floors-1){
                    solid.quad(b,a,a+z*1.873,b+z*1.873,net);
                    for(int j=0;j<7;j++){
                        V c=a+tangent*(j*4.37)+inward*.075;
                        brace(c,c+z*2.619,.159,iron);
                    }
                }
                if(k%3==0||k==floors-1)for(int j=-2;j<=2;j++)
                    box(glow,x+j*5.42,y+9.77,v-1.243,1.624,.512,.279,0xf1b05d);
            }
            const double top=roof+26.23;
            auto p=[&](double a,double h){return at(x+direction*(15.65+a),y+6-.088*a,h);};
            auto truss=[&](V a,V b,double r){brace(a,b,r,orange);};
            for(int k:{-1,1})truss(p(k*1.25,1.),p(k*1.25,top+1.),.558);
            for(int k=0;k<int(top/3.1);k++){
                int sign=k%2?1:-1;
                truss(p(sign*1.25,k*3.1),p(-sign*1.25,(k+1)*3.1),.272);
                truss(p(-1.25,k*3.1),p(1.25,k*3.1),.241);
            }
            truss(p(-51,top),p(18,top),.534);
            truss(p(-51,top+2.),p(18,top+2.),.428);
            for(int k=0;k<23;k++)
                truss(p(-51+3*k,top+2*(k%2)),p(-48+3*k,top+2*((k+1)%2)),.269);
            for(int k:{-1,1}){
                truss(p(k*2.51,top),p(0,top+11.373),.525);
                brace(p(0,top+11.373),p(k>0?16:-47,top+2),.173,iron);
            }
            brace(p(0,top+11.373),p(-23,top+2),.155,iron);
            solid.box(p(14.55,top-.5),7.5,3.19,3.21,0x848a84,yaw);
            panes.box(p(-2.317,top-1.375),2.279,3.35,2.628,0x325667,yaw);
            for(int k:{-1,1})brace(p(-25+k*.51,top),p(-25+k*.51,roof+10.),.132,iron);
            solid.box(p(-25,roof+9.5),1.87,1.28,1.786,orange,yaw);
            glow.box(p(0,top+11.43),.91,.9,.97,0xff4838);
            glow.box(p(-51,top+2.),.85,.85,.89,0xff4931);
        };
        if(district==0){
            sail(188,-108,35,-1);
            site(111,-38,13,1);
        }else if(district==2){
            site(98,-42,10,1);
        }else if(district==3){
            sail(4,-113,28,1);
        }
        // A pair of circular apartment blocks on the western waterfront,
        // joined above the service road by an enclosed pedestrian bridge.
        auto drum=[&](double x,double y,int levels,double r){
            const double roof=levels*3.442+2.516;
            auto point=[&](int j,double height,double extension){
                double angle=pi*(j-5)/10.;
                return at(x+(r+extension)*std::sin(angle),y+(r+extension)*std::cos(angle),height);
            };
            for(int j=-2;j<12;j++){
                auto band=[&](Mesh& dest,double base,double height,double over,RGB color){
                    V a=point(j,base,over),b=point(j+1,base,over);
                    dest.quad(b,a,a+z*height,b+z*height,color);
                };
                band(panes,1.18,roof-1.,0,reflection[(j+12)%10]);
                band(solid,roof-.55,1.24,1.039,limestone);
                for(int f=0;f<levels;f++){
                    double base=2.315+f*3.442;
                    band(solid,base,f%4==3?.716:.412,1.176,f%4==3?0xc49468:limestone);
                    band(solid,base-.433,.428,.475,0x354246);
                    double occupancy=noise();
                    if(occupancy<.088)band(glow,base+.721,1.43,.104,lamps[(j+f+levels)%7]);
                    else if(occupancy<.5)band(solid,base+.798,1.897,.121,reflection[int(noise()*10)]);
                }
                brace(point(j,1,.5),point(j,roof,.5),.334,0x63584a);
            }
            box(solid,x,y,roof*.5,1.219*r,1.223*r,roof+3.98,0xa3a49c);
            box(panes,x,y,roof+2.554,1.167*r,1.174*r,3.578,0x52687d);
            box(solid,x,y,roof+4.652,1.212*r,1.258*r,.813,limestone);
            beam(at(x+2,y,roof+4),at(x+2,y,roof+10.983),.179,silver);
            box(glow,x+2,y,roof+11,.83,.83,1.06,0xff5e33);
        };
        // Broad stepped bays on the hotel facing the avenue. Recessing each
        // third floor leaves room for planted end terraces below the eaves.
        auto steps=[&](double x,double y,int levels){
            for(int j=0;j<levels;j++){
                int tier=j/3;
                double w=44.-5.84*tier,v=y+12.-.96*tier,u=x+tier*.986,base=1.4+j*3.752;
                box(panes,u,v-10.,base+1.872,w,20.,3.763,0x30505d);
                box(solid,u,v-8.701,base,w+1.3,23.12,.413,0xe1d0ad);
                V a=at(u-w*.5,v+.54,base+.217),b=a+tangent*w;
                solid.quad(b,a,a+z*.865,b+z*.865,0x657a80);
                V c=at(u-w*.5,v+.55,base+.989),d=c+tangent*w;
                solid.quad(d,c,c+z*.149,d+z*.149,limestone);
                int rooms=10-tier;
                for(int k=0;k<rooms;k++){
                    double cell=w/rooms;
                    V low=at(u-w*.5+cell*k,v+.137,base+1.082),high=low+z*2.43;
                    brace(low,high,k%3?.197:.448,limestone);
                    if(noise()<.42){
                        V e=low+tangent*.229,f=e+tangent*(cell-.458);
                        V top=z*(noise()<.5?1.71:2.33);
                        bool occupied=noise()<.37;
                        (occupied?glow:solid).quad(f,e,e+top,f+top,occupied?lamps[(k+j)%7]:reflection[(k+j)%10]);
                    }
                }
                if(j%3==0 && j>0){
                    for(int sign:{-1,1}){
                        double a0=u+sign*(w*.5+1.467);
                        box(solid,a0,v-5.,base,2.973,15.069,.716,limestone);
                        box(solid,a0,v+.683,base+.62,2.44,2.54,.66,0x975434);
                        for(int k=0;k<7;k++){
                            double t=k*2.4;
                            V root=at(a0,v+.684,base+.757);
                            V tip=root+tangent*(2*std::sin(t))+inward*(1.38*std::cos(t))+z*(1.056+noise());
                            solid.tri(root-tangent*.66,tip,root+tangent*.66,k%2?0x516345:0x618058);
                        }
                    }
                }
            }
            double h=1.4+3.752*levels;
            box(solid,x+3,y,h,26.632,23.411,.598,limestone);
            box(solid,x,y,h+1.56,11,9,3.43,0x687272);
            box(glow,x+3,y+11.73,h,25.67,.091,.227,0xffaf57);
        };
        // The terminal canopy rises over outboard steel arches. Dark glazing,
        // a shaded soffit and a line of lights separate it from the skyline.
        auto terminal=[&](double x,double y){
            box(solid,x,y,1.26,82.,22.,2.74,0x715b50);
            box(panes,x,y,6.65,76.,18.43,8.39,0x385669);
            box(solid,x,y,10.72,78.,19.39,.48,0xb49065);
            auto wave=[&](int i,double depth){
                const double a=i/28.;
                double peak=std::sin(pi*a);
                return at(x-40.+80*a,y+depth,10.95+(10.41+.16*depth)*peak*peak+.116*depth);
            };
            for(int j=0;j<28;j++){
                V a=wave(j,12),b=wave(j+1,12),c=wave(j+1,-9.1),d=wave(j,-9.1);
                solid.quad(d,c,b,a,j%2?0x8f9392:0xb8aea1);
                solid.quad(a,b,c,d,0x4d4b4a);
                brace(a,b,.919,limestone);
                V e=a-z*2.011,f=b-z*2.011;
                brace(e,f,.28,silver);
                brace(j%2?a:e,j%2?f:b,.273,limestone);
                if(j%2){
                    V foot=at(x-40.+80.*(j+.5)/28.,y+10.37,2.44);
                    brace(foot,a,.431,silver);
                    brace(foot,b,.431,silver);
                    V u=foot-tangent*1.237+z*5.83,v=u+tangent*2.03;
                    glow.quad(v,u,u+z*.281,v+z*.281,0xe0af80);
                }
            }
            for(int j=0;j<=24;j++){
                V base=at(x-37.8+3.15*j,y+9.389,2.43);
                brace(base,base+z*8.207,.163,0xa09182);
                if(j%4==0){
                    V a=base+z*.71,b=a+tangent*2.43;
                    solid.quad(b,a,a+z*3.75,b+z*3.75,0x273840);
                }
            }
        };
        if(district==0){
            steps(41,-47,11);
            terminal(42,-1);
            waterfront::clockHouse(solid,glow,panes,at(8,-1,0),yaw);
        }else if(district==2){
            steps(-9,-38,8);
        }else if(district==1){
            terminal(14,-1);
            waterfront::terraces(solid,glow,panes,at(-32,-106,0),yaw);
        }
        if(district==0){
            needle(30,-132,102);
            crescent(88,-85,24);
            tower(-21,-84,30,29,20,1);
        }else if(district==1){
            crescent(-103,-66,14);
        }else if(district==2){
            drum(11,-89,23,18.96);
            drum(58,-96,31,17.14);
            box(panes,34.5,-92,59.039,43.91,9.954,5.139,0x57737e);
            for(int k:{-1,1})box(solid,34.5,-92,59.039+k*2.51,43.94,10.473,.697,limestone);
            for(int k=0;k<6;k++)box(solid,26.82+k*3.428,-86.948,59.039,.313,.314,5.15,0x9c8f7d);
            tower(123,-93,31,27,16,2);
        }else{
            needle(-92,-106,109);
            crescent(64,-89,22);
        }
        for(int row=0;row<2;row++)for(int j=0;j<17;j++){
            double x=-349+j*43.+random()*10;
            double y=-48.-row*105-random()*18;
            const double hill=.5+.5*std::sin(.031*x+district*3.25);
            if(row==1 && hill<.25)continue;
            if(district==1 && (j<3||j>12||std::abs(x+103)<44))continue;
            if(district==0 && x>-65 && x<131)continue;
            if(district==2 && x>-51 && x<155)continue;
            if(district==3 && (std::abs(x+92)<39||std::abs(x-64)<39))continue;
            int floors=4+int((6+random()*11.+row*14.)*(.26+hill*.74));
            if(district==1)floors/=2;
            double w=20+16*random();
            tower(x,y,w,22.+15*random(),floors,(j+3*row+district)%6);
        }
        // Smaller waterfront blocks leave irregular channels to the towers.
        for(int i=0;i<19;i++){
            double x=(i-9)*36.+4*random(),d=8+random()*11;
            if(i%5==2 || (district==0 && std::abs(x-42.)<59) ||
                 (district==1 && std::abs(x-14.)<59) ||
                 (district==2 && std::abs(x-120.)<74) ||
                 (district==3 && std::abs(x+128.)<74))continue;
            box(solid,x,d*.5,.1,34,d,3.1,0x817e79);
            if((i+district)%4){
                double h=4+9*random(),w=21+random()*9;
                box(solid,x,-4,h*.5,w,20,h,shell[(i+district)%6]);
                box(solid,x,-4,h,w+.8,21,.61,iron);
                box(panes,x,6.2,.61*h,w-.85,.48,.37*h,tint[i%6]);
                for(int j=-2;j<=2;j++)
                    box(solid,x+j*w*.185,6.55,h*.57,.55,.68,.67*h,silver);
                // Open ends of the pier sheds have deep reveals below a clerestory.
                // Alternate opaque loading bays and the covered passenger terrace.
                constexpr RGB canvas[]={0x93523f,0xb39664,0x436965,0x4a5863};
                const int variant=(district*7+i)%4;
                for(int k:{-1,1}){
                    V a=at(x+k*(w*.5+.094),-4-k*8.47,2.02);
                    V b=a+inward*(k*16.94),up=z*(h-2.52);
                    panes.quad(a,b,b+up,a+up,0x344d5a);
                    for(int j=0;j<=4;j++){
                        V low=a+inward*(k*4.133*j)+tangent*(k*.083);
                        V c=low+inward*(k*.41);
                        solid.quad(low,c,c+up,low+up,limestone);
                    }
                    V mid=a+tangent*(k*.16)+up*.68,edge=mid+(b-a);
                    solid.quad(mid,edge,edge+z*.31,mid+z*.31,silver);
                }
                box(solid,x,6.29,2.16,w-.74,.76,1.33,0x474941);
                if(variant%2){
                    V prev=at(x-w*.48,5.96,h-.11);
                    for(int j=0;j<4;j++){
                        V next=prev+tangent*(w*.24);
                        V peak=(next+prev)*.5+z*(1.47+.51*variant);
                        solid.tri(next,prev,peak,shell[(i+district)%6]);
                        V back=inward*(-18.59);
                        solid.quad(peak,prev,prev+back,peak+back,0x73665a);
                        solid.quad(next,peak,peak+back,next+back,0x705e52);
                        brace(prev,peak,.193,limestone);brace(peak,next,.193,limestone);
                        prev=next;
                    }
                }else{
                    double overhang=std::min(3.42,d-6.16);
                    for(int j=-2;j<=2;j++){
                        V a=at(x+(j-.49)*w*.189,6.964,h*.78);
                        V b=a+tangent*(w*.185),off=inward*overhang-z*.86;
                        solid.quad(b,a,a+off,b+off,canvas[variant]);
                        solid.quad(b+off,a+off,a+off-z*.27,b+off-z*.27,0xefe9cf);
                        brace(a+off,a+off-z*(h*.78-2.46),.18,iron);
                    }
                    box(solid,x-w*.211,-3.32,h+1.072,w*.43,6.39,1.93,0x826f65);
                    box(solid,x-w*.211,-3.32,h+2.03,w*.48,6.81,.216,limestone);
                }
                for(int k=-3;k<=3;k++){
                    V a=at(x+4.86*k,d+.138,-1.6);
                    brace(a,a+z*3.27,.753,0x4d4741);
                    if(k%2==0)brace(a+z*1.41,a+z*2.66,.805,0x222c32);
                }
            }
            for(int j=-1;j<=1;j++){
                double xx=x+j*10;
                beam(at(xx,d-1.6,1.5),at(xx,d-1.6,5.4),.095,iron);
                box(glow,xx,d-1.6,5.45,.93,.57,.47,warm);
            }
        }
        // A backlit commuter viaduct, piers and silver tram. The bridge and
        // shipping cranes sit in front of it, outside its right of way.
        if(district==0 || district==2){
            double start=district==0?-210.:45.;
            int spans=district==0?10:9;
            for(int k=0;k<spans;k++){
                double u=start+18*k;
                box(solid,u,-18.53,5.73,1.731,3.826,8.684,0x877868);
                for(int dir:{-1,1})brace(at(u,-16.568,6.2),at(u+dir*3.75,-16.568,9.77),1.13,0xb3aa95);
                box(solid,u+9,-18.53,10.337,18.,6.782,1.334,0xcbb99e);
                box(solid,u+9,-15.098,10.037,18,.149,.564,0x514d48);
                brace(at(u,-15.42,10.82),at(u,-15.42,11.89),.273,iron);
                brace(at(u,-15.42,11.89),at(u+18,-15.42,11.89),.184,iron);
            }
            double train=start+(district==0?91.:83.);
            for(int k=-1;k<=1;k++){
                double a=train+19.19*k;
                box(solid,a,-18.74,12.933,18.971,3.76,3.394,silver);
                box(solid,a,-18.73,14.76,14.68,2.747,.496,0x988d7d);
                box(solid,a,-16.83,12.014,18.88,.099,.288,0xa94832);
                box(panes,a,-16.81,13.476,18.89,.116,1.48,0x1c3b4a);
                for(int j=-5;j<=5;j++){
                    double u=a+j*1.577;
                    V c=at(u-.67,-16.69,12.969),d=c+tangent*1.337;
                    glow.quad(d,c,c+z*1.055,d+z*1.055,j%3?0xccac86:0x897964);
                }
            }
        }
        // A coping, pilings and a few groups of lit capstans break up the
        // waterline. The lower band is stained by the high tide.
        for(int j=0;j<25;j++){
            double x=(j-12)*21.;
            box(solid,x,1.556,-.655,21,3.712,4.292,0x75695d);
            box(solid,x,3.462,-.686,21,.271,1.761,0x423e39);
            box(solid,x,3.151,1.539,21,1.086,.257,0xbab2a5);
            if(j%2){
                box(solid,x,3.778,.114,.941,.723,3.585,iron);
                box(glow,x,3.778,2.014,.563,.414,.411,0xffbe74);
            }
        }
        // Project a planted quay from the sea wall. The old palm groups
        // could sit over open water or inside the glazed ferry concourse.
        // Keep these out of the industrial jetties and the approach spans.
        for(int clump=0;clump<11;clump++){
            const double x=(clump-5)*46+18*random()-5;
            if((district==2 && std::abs(x-120)<76) || (district==3 && std::abs(x+128)<76) ||
               ((district==0 || district==2) && std::abs(x-(district==0?173:-173))<21))continue;
            const double front=16.4+3.2*random(),w=17.+9.*random();
            box(solid,x,(front+2)*.5,-.35,w,front-2,4.28,0x776a5c);
            box(solid,x,front,-.98,w+.18,.39,1.56,0x393d3b);
            box(solid,x,front,1.72,w+.56,.76,.32,0xbfb7a5);
            box(solid,x,front-2.6,1.84,w-1.1,3.74,.32,0x514837);
            for(int edgeSign:{-1,1})box(solid,x+edgeSign*(w*.5-1),front+.26,.15,.72,.69,3.83,iron);
            // Low, wind-sheared shrubs with smooth normals and shaded roots.
            // Use overlapping lobes so the hedge breaks up against the sky.
            for(int b=0;b<7;++b){
                const double r=1.15+1.18*random();
                const V root=at(x+(b-3)*(w-5)/7.,front-1.67-random(),1.82);
                const Vertex peak{root+z*(r*(.71+.6*random()))+tangent*.41,z,0x809154};
                Vertex low[6],edge[6];
                for(int i=0;i<6;++i){
                    const double a=i*pi/3.+b;
                    const V d(std::cos(a),std::sin(a),0);
                    low[i]={root+d*(r*.73),d,0x2e493e};
                    edge[i]={root+d*(r*(.72+.21*random()))+z*(r*(.32+.29*random())),
                             (d+z*.42).unit(),i%2?0x52683fu:0x5a7551u};
                }
                for(int i=0;i<6;++i){
                    const int next=(i+1)%6;
                    solid.data.insert(solid.data.end(),{low[i],low[next],edge[next],
                        low[i],edge[next],edge[i],edge[i],edge[next],peak});
                }
            }
            const int trees=2+int(3*random());
            for(int tree=0;tree<trees;tree++){
                const V base=at(x+(tree-(trees-1)*.5)*(w-5)/trees,front-2.6+random(),1.82);
                const V crown=base+z*(5.3+6.9*random())+tangent*(2.9*random()-1.45);
                const V elbow=(base+crown)*.5+tangent*(.8*random()-.4);
                beam(base,elbow,.245,0x655347);
                beam(elbow,crown,.184,0x756453);
                const double phase=random()*2*pi,spread=.79+.32*random();
                for(int j=0;j<13;j++){
                    const double a=j*2.39996+phase,age=j/12.;
                    const V leaf(std::cos(a),std::sin(a),0),rim(-leaf.y,leaf.x,0);
                    const V fold=crown+(leaf*(1.06+age)+z*(2.1-age*2.71))*spread;
                    const V tip=fold+(leaf*(1.14+.71*random())-z*(.34+1.55*age+random()))*spread;
                    const V wide=rim*(.43+.38*random()),rib=fold+z*.296;
                    const RGB green=j<4?0x839450:j<10?0x48684d:0x666d39;
                    const RGB shade=flora::tint(green,.83);
                    solid.tri(crown,fold-wide,rib,shade);
                    solid.tri(crown,rib,fold+wide,green);
                    solid.tri(fold-wide,tip-wide*.18,rib,green);
                    solid.tri(rib,tip+wide*.18+z*.14,fold+wide,shade);
                }
            }
        }
        // Passenger ferries. A chamfered bow and sheer stripe above the
        // waterline keep these distinct from the pleasure boats in the marina.
        auto ferry=[&](double x,double y,double scale){
            auto pt=[&](double a,double b,double h){return at(x+a*scale,y+b*scale,h*scale-1.525);};
            auto part=[&](Mesh& mesh,double a,double b,double h,double w,double d,double depth,RGB color){
                mesh.box(pt(a,b,h),w*scale,d*scale,depth*scale,color,yaw);
            };
            part(solid,-2,0,1.54,45,11,3.84,iron);
            for(int k:{-1,1}){
                V tip=pt(29,0,4.24),keel=pt(26,0,-.5);
                V a=pt(20.5,5.5*k,3.46),b=pt(20.5,5.5*k,-.5);
                if(k>0)solid.quad(a,tip,keel,b,iron);
                else solid.quad(b,keel,tip,a,iron);
                solid.tri(pt(20.5,0,3.46),a,tip,limestone);
            }
            part(solid,-2,0,2.43,45.2,11.2,.64,0xc3643d);
            for(int deck=0;deck<2;deck++){
                double floor=3.53+deck*3.37;
                part(solid,-1.+deck*2,0,floor+1.64,40-6*deck,10.51,3.43,limestone);
                part(panes,-1.+deck*2,0,floor+2.12,39.4-6*deck,10.68,1.58,0x294b60);
                part(solid,-1.+deck*2,0,floor+3.4,41-6*deck,11.57,.36,silver);
                for(int i=-9+deck*3;i<9;i++){
                    part(solid,i*2.09,5.39,floor+2.1,.22,.29,1.7,limestone);
                    if(i%3==0)part(glow,i*2.09+.91,5.36,floor+2.1,1.45,.21,1.25,warm);
                }
            }
            part(panes,10,0,11.65,9,10.12,2.83,tint[0]);
            part(solid,10,0,13.21,10.34,10.76,.34,limestone);
            part(solid,-10,0,11.89,4.36,6.8,3.42,0xa34431);
            part(solid,-10,0,13.8,4.43,6.94,.65,iron);
            beam(pt(8,0,13),pt(8,0,18.59),.17,silver);
            part(glow,8,0,18.63,.61,.61,.51,warm);
        };
        if(district==0)ferry(87,53,.69);
        if(district==3)ferry(17,78,.88);
        // Stays, jib and hoist of the harbour container cranes.
        auto crane=[&](double x,double y,double scale){
            auto p=[&](double a,double b,double h){return at(x+a*scale,y+b*scale,h*scale);};
            constexpr RGB oxide=0xb96645;
            for(int k:{-1,1}){
                for(int l:{-1,1})beam(p(6*k,7*l,1),p(k*3,0,23),.93,oxide);
                beam(p(3*k,0,23),p(2*k,-1,36),.53,oxide);
                beam(p(2*k,-1,36),p(2*k,28,23.5),.18,iron);
                beam(p(2*k,-1,36),p(2*k,-15,23.5),.18,iron);
                beam(p(2*k,-16,23),p(2*k,34,23),.63,oxide);
            }
            for(int j=0;j<=10;j++)beam(p(-2,-16+j*5,23),p(2,-16+j*5,23),.34,oxide);
            for(int k:{-1,1}){
                beam(p(k*2,-15,24.879),p(k*2,34,24.879),.28,oxide);
                for(int j=0;j<14;j++){
                    V a=p(k*2,-15+3.5*j,23+1.88*(j%2));
                    V b=p(k*2,-11.5+3.5*j,23+1.88*((j+1)%2));
                    brace(a,b,.263,oxide);
                }
                beam(p(k*3,0,23),p(k*4,3,13),.282,iron);
            }
            glow.box(p(0,0,36),1.12,1.12,1.03,0xff4a3b);
            beam(p(-2,0,36),p(2,0,36),.24,oxide);
            beam(p(0,17,23),p(0,17,11),.132,iron);
            solid.box(p(0,17,11),7*scale,3*scale,1.5*scale,iron,yaw);
            solid.box(p(0,1,23),8*scale,7*scale,5*scale,limestone,yaw);
            glow.box(p(0,34,23),1,1,1,0xff4e28);
        };
        if(district==2 || district==3){
            double x=district==2?120:-128;
            box(solid,x,28,-.42,118,57,3.94,iron);
            // Stacked intermodal boxes; the light and dark locking strips
            // make the individual containers readable across the channel.
            constexpr RGB cargo[]={0xbd6537,0x215578,0x823726,0x468679,0xbbaa91,0x3f525c,0x6f7966};
            for(int j=0;j<10;j++){
                int n=1+int(3*noise());
                for(int k=0;k<n;k++){
                    double u=x+10.56*j-47.25,v=3.12+2.928*k;
                    RGB paint=cargo[(k*3+district+j)%7];
                    box(solid,u,12.7,v,10.404,3.62,2.84,paint);
                    V a=at(u-5.012,14.59,v-1.38),b=a+tangent*10.044;
                    solid.quad(b,a,a+z*.288,b+z*.288,0x3d4347);
                    for(int c=0;c<5;c++)
                        brace(a+tangent*(.15+c*2.414),a+tangent*(.15+c*2.414)+z*2.65,.146,0x555050);
                    V p=a+tangent*2.65+z*.97,q=p+tangent*4.625;
                    solid.quad(q,p,p+z*.713,q+z*.713,0xd9d5bc);
                }
            }
            // Light masts beyond the travelled legs. Flood lamps are batched
            // emissive faces, avoiding additional mobile light sources.
            for(int j:{-1,1}){
                double u=x+53.41*j;
                beam(at(u,48,1.53),at(u,48,23.5),.313,0x757677);
                box(solid,u,48,23.33,4.172,.52,2.306,0x444647);
                for(int c=-2;c<=2;c++)
                    box(glow,u+c*.78,48.34,23.411,.473,.21,1.54,0xe3ebd6);
            }
            // Add a pair of freight tractors under the raised booms.
            for(int k:{-1,1}){
                double u=x+k*21.4;
                box(solid,u,51,2.678,16.74,3.2,.654,iron);
                box(solid,u+1.61,51,4.634,12.81,3.087,3.317,cargo[district+2+k]);
                box(solid,u-6.65,51,4.149,3.341,3.24,3.281,0xe1d9bd);
                box(panes,u-7.021,51,4.876,2.712,3.325,1.149,0x1d3442);
                for(double dx:{-6.77,-3.01,-1.579,5.114,6.514})
                    solid.pole(at(u+dx,52.314,2.229),at(u+dx,52.773,2.229),.738,0x22272b,6);
            }
            for(int i=0;i<3;i++)crane(x-38+i*38,39,1.+.15*(i%2));
            for(int j=-6;j<=6;j++)for(int k=0;k<=((j+15)%3);k++)
                box(solid,x+j*8.,25,3.+2.8*k,7.8,3.1,2.78,k==1?0x995338:tint[(j+6)%6]);
        }
        for(size_t n=firstPane;n<panes.data.size();++n){
            auto& v=panes.data[n];
            double sky=limit((v.pos.z-1.45)/65.,0.,1.);
            const double slope=.657+.465*sky;
            auto channel=[&](int shift,double ambient){
                return RGB(limit(((v.rgb>>shift)&255)*slope+ambient*sky,0.,255.));
            };
            v.rgb=(channel(16,8)<<16)|(channel(8,12)<<8)|channel(0,19);
        }
    }
}
}
