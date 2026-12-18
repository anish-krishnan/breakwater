#pragma once
#include "Frontages.h"
#include "WharfType.h"
#include "WharfCraft.h"

namespace bw {
// The 2013 rebuild retained the wooden grips and added aluminium,
// polycarbonate and LED lighting (GE Lighting, Apr 17 2014). The support
// geometry and estimated rim are fitted to USGS 3DEP. Ornamental metalwork,
// rope, plaque and crab relief are original interpretations.
// Only the narrow diffuser emits light. The lettering stays readable in sun.
inline void wharfWheel(Mesh& solid,Mesh& glow,Mesh& printLayer,double x,double y,double yaw){
    // Work in local space to keep turned grip facets and tiny serif strokes
    // stable at every orientation and distance from the district origin.
    const auto beginSolid=solid.data.size(),beginGlow=glow.data.size(),beginPrint=printLayer.data.size();
    const V right(1,0,0),out(0,1,0),up(0,0,1);
    const V ground(0,0,.14);
    const V hub=ground+up*wharfHelm::axle;
    constexpr RGB bronze=0x71553729, brass=0x64bc874e, oxide=0x72365256, edge=0x86667971;
    constexpr RGB darkWood=0x64332723, iron=0x3e3834;
    // A narrow dark reveal separates the capstone and plinth. Assemble
    // the shallow chamfer with four rings so the sun catches its edge.
    solid.box(ground+up*.042,1.694,1.694,.084,0x675d55);
    solid.box(ground+up*.361,1.668,1.668,.571,0x998e83);
    solid.box(ground+up*.658,1.65,1.65,.037,0x574e47);
    solid.box(ground+up*.739,1.777,1.777,.132,0xb2a598);
    solid.box(ground+up*.814,1.713,1.713,.022,0xc1b6a8);
    for(int j=0;j<4;j++){
        const double angle=j*pi*.5;
        const V u=right*std::cos(angle)+out*std::sin(angle),v=up.cross(u);
        auto corner=[&](double k,double w,double z){return ground+u*(k*w)+v*w+up*z;};
        solid.quad(corner(-1,.889,.803),corner(-1,.856,.825),
                   corner(1,.856,.825),corner(1,.889,.803),0xbebbb3);
        for(double k:{-.7,.7}){
            const V tie=corner(k,.846,.825);
            solid.pole(tie,tie+up*.013,.042,iron,8);
            solid.pole(tie+up*.012,tie+up*.041,.027,bronze,6);
        }
    }
    // Three observed intervals along the fitted tangent. The highest
    // lidar returns in each bin are 9.99, 11.87 and 10.94 m above paving.
    constexpr double heights[]={9.99,wharfHelm::top,10.94};
    constexpr RGB timber[]={0x5c4737,0x6b5542,0x725541,0x5a4437,0x7d5d43};
    for(int i=0;i<3;++i){
        const double h=heights[i];
        const V p=ground+right*((i-1)*.389)+out*(i==1?-.041:.032);
        // The end-grain cap and tapered, split cut ends are visible over
        // both faces of the sign. Randomness here must be bake-stable.
        auto point=[&](int j,double r,double z){
            const double t=j*pi/6.+.416*i;
            return p+(right*std::cos(t)+out*std::sin(t))*r+up*z;
        };
        for(int j=0;j<12;++j){
            auto tip=[&](int k){
                return point(k,.172+.004*((i+5*k)%4),h-.009*((7*k+3*i)%6));
            };
            const V a=point(j,.189,.821),b=point(j+1,.189,.821);
            const V c=tip(j+1),d=tip(j);
            // End checks and oxide-grey grain taper into the old cut faces.
            solid.quad(a,b,c,d,timber[(i+3*j)%5]);
            for(int n=0;n<6;n++){
                const double s=(n+.38+.131*std::cos(17*j+3*i+n))/6.;
                const double z=.077+.141*std::cos(n+j*2.71+i);
                const V delta=c-d;
                const V tipPoint=d+delta*s+V(d.x-p.x,d.y-p.y)*.013;
                const V foot=tipPoint-up*std::min(h-9.277,1.212+1.208*std::sin(7.3*i+j*2.341+n));
                const RGB tint=n%3==0?0x966e51:n%2?0x46392e:0x654332;
                craft::facet(solid,tipPoint-delta*.047-up*std::abs(z),foot,tipPoint+delta*.078-up*std::abs(z),tint);
            }
            solid.tri(d,c,p+up*h,0x926f50);
            const V middle=(c+d)*.5;
            const V offset=V(middle.x-p.x,middle.y-p.y).unit()*.009;
            V start=middle+offset-up*(.040+.029*((3*i+j)%5));
            solid.tri(start-(c-d)*.09,start-up*(.325+.158*((3*j+i)%4)),start+(c-d)*.066,0x4c372c);
        }
    }
    #include "WharfWheelMount.inl"
    // Uniformly fit only the wheel assembly to the measured rim. Do not
    // scale the foundation, printed plaque or the surveyed post heights.
    const auto faceSolid=solid.data.size(),faceGlow=glow.data.size(),facePrint=printLayer.data.size();
    for(int faceSign:{-1,1}){
        const V r=right*faceSign,f=out*faceSign;

        auto spoke=[&](double a){return r*std::sin(a)+up*std::cos(a);};
        auto tangent=[&](double a){return r*std::cos(a)-up*std::sin(a);};
        const V face=hub+f*.583;
        // The annular profile rolls forward from the open outer edge, then
        // back to the inner edge. The gap between rim and disk is see-through.
        auto ring=[&](Mesh& mesh,double r0,double d0,double r1,double d1,RGB col){
            for(int j=0;j<64;++j){
                V a=spoke(j*pi/32),b=spoke((j+1)*pi/32);
                mesh.quad(face+a*r0+f*d0,face+a*r1+f*d1,face+b*r1+f*d1,face+b*r0+f*d0,col);
            }
        };
        solid.pole(hub+f*.37,face,1.55,0xf4eada,64);
        ring(solid,1.55,0,1.577,-.028,0xc9bda8);
        ring(solid,1.577,-.028,1.577,-.208,0xc2b9a8);
        ring(solid,1.577,-.208,1.548,-.213,0xa19d91);
        ring(solid,.872,.004,.883,.029,brass);
        ring(solid,.883,.029,.911,.029,0x511c21);
        ring(solid,.911,.029,.923,.005,bronze);
        ring(solid,.923,.005,.929,.005,0x966d43);
        // A colder rim extrudes around the warm polycarbonate face.
        ring(solid,1.483,.006,1.496,.014,0xaaa79f);
        ring(solid,1.496,.014,1.55,.014,0xe8e8e6);
        ring(solid,1.55,.014,1.55,0,0x9b9a94);
        for(int sign:{-1,1}){
            const V a=face+f*.002+r*(1.485*sign);
            const V b=face+f*.002+r*(.453*sign);
            V shift=up*(sign*.003);
            solid.quad(a-shift,b-shift,b+shift,a+shift,0xc3baa8);
        }
        ring(solid,2.008,-.196,1.739,-.196,0x354b4a);
        ring(solid,2.008,.025,2.008,-.196,oxide);
        ring(solid,1.965,.062,2.008,.025,edge);
        ring(solid,1.806,.062,1.965,.062,oxide);
        ring(solid,1.942,.066,1.953,.066,0x886345);
        ring(solid,1.799,.057,1.808,.064,0x243436);
        ring(solid,1.964,.064,1.978,.057,0x243436);
        ring(solid,1.787,.043,1.806,.062,edge);
        ring(glow,1.739,.043,1.787,.043,0xcdc2a8);
        ring(solid,1.739,-.196,1.739,.043,0xada797);
        for(int i=0;i<12;++i){
            const double a=i*pi/6;
            const V dir=spoke(a),cross=tangent(a);
            solid.pole(face+dir*1.53-f*.09,face+dir*1.78-f*.09,.059,0x6545332e,7);
            const V stud=face+dir*1.879+f*.057;
            craft::turn(solid,stud,f,8,{{0,.043,0x57372c},{.023,.043,bronze},
                        {.033,.033,0xa67452},{.039,.027,0x91644d},{.042,0}});
            const V shadow=face+dir*1.875+f*.068;
            if(!(i%3)){
                const V a0=shadow-dir*.071,b0=shadow+dir*.094;
                solid.quad(a0,b0,b0+cross*.012,a0+cross*.012,0x283c3c);
            }
            // The recessed fasteners age in small fans below the stud.
            const V drip=shadow-up*.033;
            craft::facet(solid,drip-r*.016,drip+r*.023,drip-up*(.018+.035*std::abs(std::sin(i))),0x433d31);
            if(i>=4 && i<=8){
                const V clip=face+spoke(a+.172)*1.586-f*.056;
                const double roll=std::atan2(f.y,f.x);
                solid.box(clip,.071,.081,.049,0xc5c4bb,roll);
                craft::nut(solid,clip+f*.034,f,.014,0x766e60,5);
            }
            if(i%6==0)continue; // Pilings pass through the vertical axis.
            // Lathe-turned wooden handle with a brass ferrule.
            const V root=face+dir*1.99-f*.076;
            craft::turn(solid,root,dir,8,{{0,.062,bronze},{.042,.063,darkWood},
                  {.054,.072,bronze},{.078,.065,darkWood},{.094,.041,darkWood},
                  {.139,.035,0x67422c},{.199,.049,darkWood},{.298,.064,darkWood},
                  {.406,.057,darkWood},{.461,.039,0x563c30},{.477,0}});
        }
        // Fine deterrent wires across the upward-facing portion of the
        // sign. The tips sit just short of the outer diffuse reveal.
        for(int i=-14;i<=14;i++){
            const double angle=.031*i;
            const V root=face+spoke(angle)*1.574-f*.086;
            const V topPoint=root+spoke(angle)*(.098+(i%3)*.007)+f*.028;
            const V span=r*.004;
            craft::facet(solid,root+span,root-span,topPoint,0x818684);
            craft::facet(solid,root-span,root+span,topPoint,0x716e69);
        }
        #include "WharfWheelLegend.inl"
        #include "WharfWheelCrab.inl"
    }
    auto fit=[&](Mesh& mesh,size_t first){
        const double scale=wharfHelm::rim/2.008;
        for(size_t k=first;k<mesh.data.size();++k){
            V& p=mesh.data[k].pos;
            p=hub+(p-hub)*scale;
        }
    };
    fit(solid,faceSolid);
    fit(printLayer,facePrint);
    if(&solid!=&glow)fit(glow,faceGlow);
    const double ca=std::cos(yaw),sa=std::sin(yaw);
    auto rotate=[&](V p){return V(p.x*ca-p.y*sa,p.x*sa+p.y*ca,p.z);};
    auto place=[&](Mesh& mesh,size_t first){
        for(size_t i=first;i<mesh.data.size();++i){
            auto& vertex=mesh.data[i];
            vertex.pos=rotate(vertex.pos)+V(x,y,0);
            vertex.n=rotate(vertex.n);
        }
    };
    place(solid,beginSolid);
    place(printLayer,beginPrint);
    if(&solid!=&glow)place(glow,beginGlow);
}
} // namespace bw
