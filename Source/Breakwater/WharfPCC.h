#pragma once
#include "Frontages.h"
#include "WharfType.h"
#include "WharfCraft.h"

namespace bw {
// Muni 1040, the 1952 single-ended PCC. Published envelope 46'5" × 9' × 10'3".
// https://www.streetcar.org/streetcars/1040-1040-muni/
// Dimensions in metres relative to track centre, +X toward the headlamp.
// The contact shoe rides the 5.7 m wire. Bodywork is original lofted geometry.
// A second car at the platform uses 1059's Boston tribute colours,
// approximated on the same single-end shell. No schedule is implied.
inline void wharfPCC(Mesh& solid,Mesh& glow,Mesh& panes,bool boston=false,Mesh* signs=nullptr,Mesh* clear=nullptr){
    const auto firstCoat=solid.data.size();
    // The restored cars do not share a stripe layout. Boston has black rub
    // rails, tangerine skirts, cream sash, and an aluminium roof.
    // https://www.streetcar.org/streetcars/1059-1059-Boston-Elevated-Railway/
    const RGB enamel=boston?0xda6629:0x266346, bone=boston?0xf6e7b9:0xf6e5ac;
    constexpr RGB iron=0x313633, rubber=0x161d1c,
                  trim=0xa1a79f, sill=0x656b63, lamp=0xffdd93, sky=0x4b6267;
    const RGB roof=boston?0xbab7ae:enamel, apron=boston?enamel:bone,
              waist=boston?0x2c201d:bone, sash=boston?bone:enamel;
    constexpr double end=6.38, half=1.37;
    // Each section runs through both end caps and the long straight sides.
    struct Section {double z,w,nose,tail;RGB front,rear;};
    const Section rings[]={
        {.33,1.311,.54,.56,apron,enamel},{.61,1.36,.61,.61,apron,enamel},
        {.68,half,.64,.64,apron,enamel},{1.19,half,.67,.66,apron,enamel},
        {1.36,half,.67,.66,waist,waist},{1.46,half,.66,.65,sash,sash},
        {2.30,half,.455,.64,sash,sash},{2.39,1.363,.45,.634,sash,sash},
        {2.56,1.326,.425,.61,roof,roof},{2.64,1.292,.395,.57,roof,roof},
        {2.76,1.206,.35,.52,roof,roof},{2.88,1.053,.288,.449,roof,roof},
        {2.974,.801,.22,.35,roof,roof},{3.034,.456,.141,.224,roof,roof},
        {3.06,.193,.058,.083,roof,roof}};
    auto cap=[](Section r,int s,double t,double extra=0.){
        const double h=r.z<.4 && s>0?.162*std::pow(std::cos(t),6.):0.;
        return V(s*(end+(s>0?r.nose:r.tail)*std::cos(t)+extra),s*r.w*std::sin(t),r.z+h);
    };
    auto flank=[&](Mesh& m,int s,double a,double b,double y0,double y1,double z0,double z1,RGB c){
        const double l=s>0?a:b,r=s>0?b:a;
        // Split long panels for broad variation in wear and reflections.
        const int n=std::max(1,int(std::ceil(std::abs(b-a)/.794)));
        for(int i=0;i<n;i++){
            const double p=l+(r-l)*(double(i)/n),q=l+(r-l)*(double(i+1)/n);
            m.quad({p,s*y0,z0},{p,s*y1,z1},{q,s*y1,z1},{q,s*y0,z0},c);
        }
    };
    // Wheel openings use a recessed pocket, above a detailed pair of trucks.
    for(int s:{-1,1}){
        for(int k=0;k<14;k++){
            const Section a=rings[k],b=rings[k+1];
            for(int j=-12;j<12;j++){
                if(clear && k==5 && j>=-9 && j<9)continue;
                const double u=j*pi/24.,v=(j+1)*pi/24.;
                // Normals on a formed panel turn continuously across its
                // width. Keep hard joins where the paint bands turn under.
                const RGB coat=k==3 && !boston?enamel:s>0?a.front:a.rear;
                auto corner=[&](Section section,double theta){
                    V tangent(-s*(s>0?section.nose:section.tail)*std::sin(theta),s*section.w*std::cos(theta),0);
                    V slope=cap(b,s,theta)-cap(a,s,theta);
                    if(k>=7){
                        const int i=k+(section.z==b.z);
                        if(i==14)slope=cap(section,s,theta)-cap(rings[13],s,theta);
                        else slope=cap(rings[i+1],s,theta)-cap(rings[i-1],s,theta);
                    }
                    return Vertex{cap(section,s,theta),tangent.cross(slope).unit(),coat};
                };
                const auto l=corner(a,u),r=corner(a,v),t=corner(b,v),q=corner(b,u);
                solid.data.insert(solid.data.end(),{l,r,t,l,t,q});
            }
            if(k==5 && clear){
                // Continuous sill, header and mullions. Keep the double
                // doors opaque, directly backed by their folding leaves.
                flank(solid,s,-end,end,half,half,1.46,1.552,sash);
                flank(solid,s,-end,end,half,half,2.146,2.30,sash);
                double start=-end;
                for(int j=0;j<16;j++){
                    if(s==1 && (j==6 || j==7 || j>13))continue;
                    const double x=-5.94+j*.789;
                    flank(solid,s,start,x-.373,half,half,1.552,2.146,sash);
                    start=x+.373;
                }
                flank(solid,s,start,end,half,half,1.552,2.146,sash);
            }else if(k<2){
                for(auto x:{-end,-2.84,5.94}){
                    const double right=x==-end?-5.94:x<0?2.84:end;
                    flank(solid,s,x,right,a.w,b.w,a.z,b.z,x>0?apron:enamel);
                }
            }else if(k==2 || k==3){
                flank(solid,s,-end,3.55,half,half,a.z,b.z,enamel);
                flank(solid,s,3.55,end,half,half,a.z,b.z,apron);
            }else{
                const auto first=solid.data.size();
                flank(solid,s,-end,end,a.w,b.w,a.z,b.z,(k==6 || k==7)?bone:a.rear);
                if(k>=7)for(size_t j=first;j<solid.data.size();j++){
                    auto& v=solid.data[j];
                    const int row=k+(v.pos.z==float(b.z));
                    const auto prev=rings[row-1],next=rings[std::min(14,row+1)];
                    v.n=craft::normal({0,s*(next.z-prev.z),prev.w-next.w});
                }
            }
        }
        for(int i=-12;i<12;i++)solid.tri({end*s,0,3.06},cap(rings[14],s,i*pi/24.),cap(rings[14],s,(i+1)*pi/24.),roof);
        // Pressed steel bumper and rolled edges follow the cap. The
        // returns close the gap below the rub strip when seen looking up.
        for(int j=-12;j<12;j++){
            auto rail=[&](int k,double h,double reach){
                const double a=k*pi/24.;
                return V(s*(end+reach*std::cos(a)),s*(half+(reach-.639)*.39)*std::sin(a),h);
            };
            auto strip=[&](double z0,double z1,double r0,double r1,RGB finish){
                solid.quad(rail(j,z0,r0),rail(j+1,z0,r0),rail(j+1,z1,r1),rail(j,z1,r1),finish);
            };
            strip(.503,.532,.563,.714,iron);
            strip(.532,.573,.714,.737,boston?rubber:sill);
            strip(.573,.618,.737,.737,boston?0x221f1e:trim);
            strip(.618,.634,.737,.741,boston?0x322d2a:0x736e64);
            strip(.634,.677,.741,.737,boston?0x231e1b:0xb3b2a5);
            strip(.677,.701,.737,.713,boston?iron:0xc7c7b8);
            strip(.701,.712,.713,.617,boston?rubber:sill);
        }
        if(boston)flank(solid,s,-end,end,1.379,1.379,.571,.648,0x231d1a);
        for(double z:{1.357,1.453,2.292})
            solid.box({0,s*1.372,z},12.76,.025,.018,z<2.?boston?0x291e1b:trim:iron);
        if(!boston)for(double z:{.74,.816,.892,.968,1.044})
            flank(solid,s,-6.32,3.44,1.371,1.373,z,z+.009,0x23583e);
        // The three tapered cream bars continue into the front apron.
        if(!boston)for(int j=0;j<3;j++){
            const double x=1.002+j*.693,z=1.192-j*.188;
            flank(solid,s,x,3.61,1.376,1.376,z,z+.073,bone);
        }
        // Steel tires touch the rail head at z=0 on the .754 m running
        // centre. The inner lip drops into the flangeway. Keep the lower
        // quarter of each wheel clear behind the outboard spring planks.
        for(auto x:{-4.39,4.39}){
            const V outward(0,s,0);
            solid.box({x,s*.982,.435},2.59,.241,.253,iron);
            solid.box({x,s*1.119,.289},1.77,.074,.067,0x534d42);
            solid.box({x,s*.766,.122},1.084,.142,.089,0x392e24);
            for(int j:{-1,1}){
                const double axle=x+j*.914;
                const V hub(axle,0,.317);
                craft::turn(solid,hub,outward,16,{{.676,0,iron},{.676,.332,sill},{.705,.332,sill},
                            {.718,.317,0x817467},{.788,.317,iron},{.788,.261,0x594c41},
                            {.795,.232,0x282724},{.803,.158,iron},{1.155,.119,sill},
                            {1.174,.111,0x675f52},{1.174,0}});
                craft::nut(solid,hub+outward*1.17,outward,.061,0x4b443c,6);
                solid.box({x+j*.426,s*1.142,.416},.293,.082,.273,rubber);
                for(int n=0;n<4;n++)solid.box({x+j*.426,s*1.19,.328+.059*n},.29,.033,.031,0x635b4d);
                craft::rod(solid,{x+j*.284,s*1.165,.561},{x+j*.284,s*.776,.155},.024,sill,5);
            }
        }
    }
    solid.box({0,0,.699},12.85,2.52,.16,rubber);
    solid.box({0,0,.415},5.59,2.43,.303,iron);
    solid.box({0,0,3.04},12.76,.388,.04,roof);
    // Stepped surrounds, softly rounded corners, split sash and upper oval
    // standee windows. Flat panes use a slightly different tint per bay.
    auto sidePane=[&](Mesh& m,int s,double x,double z,double y,double w,double h,double radius,RGB c){
        auto edge=[&](int i){
            const double t=(i/3)*turn+(i%3)*turn*.5;
            return V(x+((i<3 || i>=9)?1:-1)*(w/2-radius)+radius*std::cos(t),s*y,
                     z+(i<6?1:-1)*(h/2-radius)+radius*std::sin(t));
        };
        for(int j=0;j<12;j++)m.tri({x,s*y,z},edge(s>0?(j+1)%12:j),edge(s>0?j:(j+1)%12),c);
    };
    if(clear){
        #include "WharfPCCSaloon.inl"
    }
    const V verticalPCC(0,0,1);
    auto word=[&](Mesh& m,V centre,V axis,const char* text,double size,RGB color){
        int count=0;
        while(text[count])++count;
        for(int j=0;j<count;j++)
            port_arch::letter(m,centre+axis*((j-.5*(count-1))*.876*size),axis,size,text[j],color);
    };
    auto number=[&](V start,V axis,double h,RGB color){
        // A short stencil for the fleet number, including the open-top 4.
        for(int i=0;i<4;i++){
            const char* path=boston && i==2?"690905556443511000":boston && i==3?"646958180706155664601000":i==0?"173930 0060":i==2?"490363 4940":"100108195968615010";
            V last;
            bool lifted=true;
            for(const char* p=path;*p;){
                if(*p==' '){lifted=true;++p;continue;}
                V q=start+axis*((i-1.5)*.89*h+(p[0]-'3')*h/9.)+V(0,0,(p[1]-'0'-4.5)*h/9.);
                if(!lifted)solid.pole(last,q,h*.066,color,4);
                last=q;lifted=false;p+=2;
            }
        }
    };
    for(int s:{-1,1}){
        for(int j=0;j<16;j++){
            const double x=-5.94+j*.789;
            if(s==1 && (j==6 || j==7 || j>13))continue;
            if(clear){
                // Inner gasket and outer radius of the pressed aluminium sash.
                for(int k=0;k<12;k++){
                    auto edge=[&](int idx,int layer){
                        idx%=12;
                        const double a=(idx/3)*turn+(idx%3)*turn*.5;
                        const double h=layer==0?.297:layer==1?.276:.252;
                        const double w=layer==0?.373:layer==1?.35:.335;
                        const double r=layer==0?.004:layer==1?.049:.041;
                        return V(x+((idx<3 || idx>=9)?1:-1)*(w-r)+r*std::cos(a),
                                 s*(1.369+layer*.011),
                                 1.849+(idx<6?1:-1)*(h-r)+r*std::sin(a));
                    };
                    for(int layer=0;layer<2;layer++)
                        if(s>0)solid.quad(edge(k+1,layer),edge(k,layer),edge(k,layer+1),edge(k+1,layer+1),layer?trim:rubber);
                        else solid.quad(edge(k,layer),edge(k+1,layer),edge(k+1,layer+1),edge(k,layer+1),layer?trim:rubber);
                }
                sidePane(*clear,s,x,1.849,1.391,.672,.506,.041,sky);
            }else{
                sidePane(solid,s,x,1.849,1.378,.746,.594,.069,rubber);
                sidePane(solid,s,x,1.849,1.383,.702,.545,.055,trim);
                sidePane(panes,s,x,1.849,1.389,.67,.505,.04,j%3==0?0x374f51:sky);
            }
            solid.box({x,s*1.396,1.849},.689,.018,.034,sill);
            solid.box({x,s*1.398,1.584},.673,.031,.018,trim);
            for(int k:{-1,1})solid.box({x+k*.371,s*1.382,1.857},.013,.018,.684,boston?0xc6ad77:0x0e5237);
            sidePane(solid,s,x,2.411,1.365,.714,.152,.071,rubber);
            if((j==12 || j==13) && signs){
                wharf::print::text(*signs,{x,s*1.376,2.411},{double(s),0,0},
                    j==13?"F  MARKET":boston?"FISHERMAN'S WHARF":"CASTRO",.583,j==13?.079:.064,
                    0xe6dcca,false,wharf::print::Gothic,.071);
            }
            else sidePane(panes,s,x,2.411,1.37,.655,.12,.054,0x374d51);
        }
        #include "WharfPCCFlank.inl"
    }
    // Right-hand double folding front and centre doors. Recessed handles,
    // lower safety glass and worn threshold strips sit on separate planes.
    for(double x:{-.8115,5.5005}){
        solid.box({x,1.374,1.302},1.571,.047,1.977,rubber);
        for(int j=0;j<4;j++){
            const double at=x+(j-1.5)*.39;
            solid.box({at,1.394,1.303},.357,.037,1.918,sash);
            solid.box({at,1.418,.859},.357,.011,1.016,x<0?enamel:apron);
            solid.box({at,1.42,1.401},.361,.023,.097,waist);
            for(int k=0;k<3;k++){
                const double z=k==0?.683:k==1?1.034:1.803,h=k==2?.561:.281;
                solid.box({at,1.423,z},.263,.017,h,rubber);
                panes.box({at,1.433,z},.227,.01,h-.045,k==0?0x2d3b39:0x3b5250);
            }
        }
        solid.box({x,1.396,.323},1.598,.129,.056,trim);
    }
    // Wrap split windshield and rear glass along the cap. Each break is
    // aligned to the underlying loft to keep the glass in front of the paint.
    for(int s:{-1,1}){
        for(int i=-9;i<9;i++){
            const double a=i*pi/24.,b=(i+1)*pi/24.;
            if(!clear)solid.quad(cap(rings[5],s,a,.014),cap(rings[5],s,b,.014),
                       cap(rings[6],s,b,.014),cap(rings[6],s,a,.014),rubber);
            auto pane=[&](double angle,double fraction){
                return cap(rings[5],s,angle,.025)*(1.-fraction)+cap(rings[6],s,angle,.025)*fraction;
            };
            const double db=(std::abs(i+.5)>8?.13:.055);
            if(clear){
                for(double f:{0.,1.}){
                    double g=f==0.?db:1.-db;
                    solid.quad(cap(rings[f==0.?5:6],s,a),cap(rings[f==0.?5:6],s,b),pane(b,g),pane(a,g),rubber);
                }
                if(i==-9 || i==8){
                    double th=i==-9?a:b;
                    solid.quad(cap(rings[5],s,th),pane(th,db),pane(th,1-db),cap(rings[6],s,th),iron);
                }
            }
            // Shed reflections smoothly around the wrap and seal each
            // corner return where the gasket steps in at the A-pillar.
            auto surface=[&](double r,double v){
                const double depth=s>0?.66-.205*v:.65-.01*v;
                const V tangent(-s*depth*std::sin(r),s*half*std::cos(r),0);
                return Vertex{pane(r,v),tangent.cross(pane(r,1.)-pane(r,0.)).unit(),sky};
            };
            auto& screen=(clear?*clear:panes).data;
            auto p=surface(a,db),q=surface(b,db),r=surface(b,1-db),t=surface(a,1-db);
            screen.insert(screen.end(),{p,q,r,p,r,t});
            if(i==0 || i==-9 || (s<0 && (i==-6 || i==6)))
                solid.pole(pane(a,.03),pane(a,.97),i==0?.027:.014,iron,5);
            if(i==8)solid.pole(pane(b,.03),pane(b,.97),.014,iron,5);
            for(double level:{.047,.954}){
                V run=pane(b,level)-pane(a,level);
                craft::turn(solid,pane(a,level),run,5,{{0,.012,s>0?rubber:trim},{std::sqrt(craft::dot(run,run)),.012}});
            }
        }
        const V lens(-7.012,s*.68,1.064);
        craft::turn(solid,lens,{-1,0,0},12,{{-.119,.097,iron},{-.034,.119,trim},
                    {-.022,.118,sill},{-.008,.089,rubber},{.002,.079,0x7c221f},{.012,0}});
        if(signs)wharf::print::text(*signs,lens+V(-.019,0,0),{0,1,0},"STOP",.143,.034,
                                    0xffb04e,true,wharf::print::Grotesk,.044);
        glow.pole({-6.837,s*.823,2.491},{-6.908,s*.823,2.491},.031,0xb83525,8);
    }
    #include "WharfPCCNose.inl"
    #include "WharfPCCFrame.inl"
    // Recessed guard under the front skirt. Carry it on two hangers,
    // with a low rounded leading edge and dark perforated grille.
    for(int s:{-1,1}){
        solid.box({6.644,s*.392,.318},.088,.092,.417,rubber);
        solid.box({6.743,s*.392,.144},.218,.092,.071,iron);
        solid.box({s*5.89,0,.545},1.636,1.54,.296,rubber);
        solid.box({6.721,s*.563,.271},.218,.042,.242,iron);
    }
    craft::shell(solid,{6.836,0,.301},across,vertical,1.234,.367,.134,
                 {{-.158,.021,rubber},{-.007,0,iron},{.017,.031,rubber},{-.004,.045,0x15191b}},3);
    for(int j=-2;j<=2;j++){
        const double span=1.127-.064*std::abs(j);
        solid.box({6.844,0,.305+.057*j},.029,span,.023,iron);
    }
    // The rear apron rolls underneath the bumper. A sill and dark
    // underframe mask daylight through the bogies at grazing angles.
    solid.box({0,0,.289},11.86,1.911,.246,0x242527);
    for(double offsetSign:{-1.,1.}){
        solid.box({-6.121,.442*offsetSign,.321},1.136,.206,.218,rubber);
        solid.box({-6.579,.442*offsetSign,.343},.229,.236,.229,iron);
        solid.pole({-6.44,1.23*offsetSign,.287},{-5.141,1.23*offsetSign,.289},.041,trim,6);
    }
    for(int j=-11;j<11;j++){
        auto lower=[&](int k,double z,double bias){
            const double a=k*pi/24.;
            return V(-end-(.606+bias)*std::cos(a),(1.307+bias)*std::sin(a),z);
        };
        auto band=[&](double z,double high,double bias,RGB tone){
            solid.quad(lower(j+1,z,bias),lower(j,z,bias),lower(j,high,bias),lower(j+1,high,bias),tone);
        };
        band(.258,.324,-.023,iron);
        band(.316,.439,.056,boston?0x322b28:trim);
        band(.352,.401,.061,boston?0x261f1e:sill);
        solid.quad(lower(j+1,.439,.056),lower(j,.439,.056),lower(j,.447,-.064),lower(j+1,.447,-.064),rubber);
    }
    // Streamlined vent fairing, isolators, spring cradle and retriever rope.
    solid.box({-2.197,0,3.101},2.329,.623,.176,roof);
    for(int j=0;j<7;j++)solid.box({-1.28-.101*j,0,3.118},.064,.631,.102,iron);
    for(int s:{-1,1}){
        solid.box({1.956,s*.151,3.106},1.012,.092,.161,sill);
        solid.pole({1.66,s*.146,3.117},{2.287,s*.052,3.301},.047,rubber,8);
    }
    solid.pole({2.145,0,3.193},{2.145,0,3.347},.113,sill,8);
    solid.pole({2.145,0,3.313},{-3.603,0,5.654},.033,iron,7);
    solid.box({-3.603,0,5.661},.235,.088,.078,0x684839);
    solid.pole({-3.603,0,5.62},{-7.25,0,3.114},.012,iron,5);
    solid.pole({-7.25,0,3.114},{-7.174,0,1.123},.012,iron,5);
    solid.pole({-6.948,0,1.107},{-7.118,0,1.107},.171,iron,14);
    #include "WharfPCCFinish.inl"
}
}
