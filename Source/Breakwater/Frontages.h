#pragma once
#include "Street.h"
#include "Interiors.h"
#include "AzurePlan.h"

namespace bw {
namespace port_arch {
// Stroke coordinates in a six-by-nine signwriter's grid. A space lifts the pen.
inline const char* strokes(char ch) {
    switch(ch){
        case 'A':return "003960 1454";
        case 'B':return "00094968575404 5462614000";
        case 'C':return "6859190801105061";
        case 'D':return "00093967623000";
        case 'E':return "69090060 0454";
        case 'F':return "000969 0454";
        case 'G':return "68591908011050616434";
        case 'H':return "0009 6069 0464";
        case 'I':return "1050 3039 1959";
        case 'J':return "02506069";
        case 'K':return "0009 0269 2460";
        case 'L':return "090060";
        case 'M':return "0009336960";
        case 'N':return "00096069";
        case 'O':return "105061685919080110";
        case 'P':return "00095968655404";
        case 'Q':return "105061685919080110 3360";
        case 'R':return "00095968655404 3460";
        case 'S':return "685919080715546361501001";
        case 'T':return "0969 3930";
        case 'U':return "090110506169";
        case 'V':return "093069";
        case 'W':return "0910355069";
        case 'X':return "0960 0069";
        case 'Y':return "093469 3430";
        case 'Z':return "09690060";
        default:return "";
    }
}
inline void letter(Mesh& dest, V center, V axis, double size, char ch, RGB col){
    V up(0,0,1), normal=up.cross(axis), last;
    bool start=true;
    for(const char* c=strokes(ch);*c;){
        if(*c==' '){ start=true; ++c;continue; }
        V p=center+axis*((c[0]-'3')*size/9.)+up*((c[1]-'0'-4.5)*size/9.);
        if(!start){
            V end=(p-last).unit()*(.056*size), side=normal.cross(end);
            dest.quad(last-end-side,p+end-side,p+end+side,last-end+side,col);
        }
        last=p;start=false;c+=2;
    }
}
#include "AzureLobby.inl"

enum Style { Shop, Deco, Loft, Resort };
struct Lot {
    const char* name;
    Style style;
    int levels;
    RGB stucco, trim, light;
    bool blade;
};
inline void block(Mesh& m,Mesh& glow,Mesh& panes,int row,int i,const Lot* lots,Mesh* roomGlass){
    const Lot& lot=lots[i];
    // +u points along traffic, +v out to the sidewalk on both streets.
    const double s=row?-1.:1., x=i==6?69.93:-21.+14.7*i, y=row?-90.:-10.;
    const double span=i==6?9.35:14.58, edge=span/2., floor=3.17, base=4.12;
    const int seed=13*row+i;
    const bool deco=lot.style==Deco, resort=lot.style==Resort, shop=lot.style==Shop;
    const bool cinema=seed==4, tackle=seed==3 || seed==22;
    const bool produce=seed==0 || seed==6 || seed==15;
    const RGB paint=lot.stucco, accent=lot.trim, tube=lot.light;
    constexpr RGB bone=0xf5e7d1, steel=0x333a3c, wood=0x905641, shade=0x322729;
    const double height=base+floor*lot.levels;
    const V axis(s,0,0), forward(0,s,0);
    auto p=[&](double u,double v,double z){return V(x+s*u,y+s*v,z);};
    auto box=[&](double u,double v,double z,double w,double d,double h,RGB rgb){
        m.box(p(u,v,z),w,d,h,rgb);
    };
    // The flat strips are actually flush with the adjoining masonry or glass.
    auto rect=[&](Mesh& mesh,double u,double v,double z,double w,double h,RGB rgb){
        mesh.quad(p(u-w*.5,v,z-h*.5),p(u-w*.5,v,z+h*.5),
                  p(u+w*.5,v,z+h*.5),p(u+w*.5,v,z-h*.5),rgb);
    };
    auto word=[&](Mesh& mesh,double u,double v,double z,double size,RGB rgb){
        int n=0; while(lot.name[n]) ++n;
        for(int j=0;j<n;j++)
            letter(mesh,p(u+(j-.5*(n-1))*size,v,z),axis,size,lot.name[j],rgb);
    };

    // A thin laminated panel with its face angled to the approaching driver.
    auto returnPanel=[&](Mesh& part,double u,double v,double z,double w,double h,RGB tint){
        V center=p(u,v,z), up(0,0,h*.5), half=forward*(w*.5);
        part.quad(center-half-up,center-half+up,center+half+up,center+half-up,tint);
    };
    // A backlit panel with falloff from a concealed strip. Keep the luminance
    // in vertex colours on the existing emissive mesh, including on mobile.
    auto wash=[&](double u,double v,double z,double w,double h,RGB bottom,RGB top){
        const size_t start=glow.data.size();
        rect(glow,u,v,z,w,h,bottom);
        for(size_t j=start;j<glow.data.size();++j)
            if(glow.data[j].pos.z>z)glow.data[j].rgb=top;
    };
    auto fern=[&](double u,double v,double z,double size,int serial){
        V root=p(u,v,z),up(0,0,size);
        // Planted ceramic pot with a rolled lip and folded palm leaves.
        for(int k=0;k<8;k++){
            auto rim=[&](int j,double r,double d){
                double a=j*pi/4;
                return root+(axis*std::cos(a)+forward*std::sin(a))*(r*size)+up*d;
            };
            V a=rim(k,.22,.45),b=rim(k+1,.22,.45);
            m.quad(rim(k,.145,0),rim(k+1,.145,0),b,a,serial%2?0xb76641:bone);
            m.quad(a,b,rim(k+1,.216,.49),rim(k,.216,.49),0x744e3e);
            m.tri(rim(k,.216,.49),rim(k+1,.216,.49),root+up*.47,shade);
        }
        if((serial+seed*5)%3==1 || serial==seed){
            strelitzia(m,root+up*.466,size*.776,serial*11+seed);
            return;
        }
        const RGB leaf[]={0x47713a,0x798c41,0x2a5b43,0x405c2f,0x538247};
        for(int k=0;k<14;k++){
            double a=k*2.39996+serial, h=.564+.044*k;
            V dir=axis*std::cos(a)+forward*std::sin(a);
            V across=(forward*std::cos(a)-axis*std::sin(a))*(size*(.056+.017*(k%3)));
            V stalk=root+up*.466;
            V mid=stalk+dir*(size*(.294-.017*k))+up*(.724*h);
            V tip=stalk+dir*(size*(.583-.033*k))+up*(h-.42*(1.-k/14.));
            V crest=mid+up*.049;
            m.tri(stalk,mid+across,crest,leaf[k%5]);
            m.tri(mid+across,tip,crest,leaf[k%5]);
            m.tri(stalk,crest,mid-across,leaf[(k+2)%5]);
            m.tri(crest,tip,mid-across,leaf[(k+2)%5]);
        }
    };
    // Convert each local shop frame to a world pose. The store floor is
    // 13.3 cm high and the pavement is 11.75 cm high in the display recess.
    auto guest=[&](double u,double v,double angle,int serial){
        const V loc=p(u,v,v<=.06?.133:.1175);
        addPatron(loc.x,loc.y,loc.z,angle+(row?pi:0.),serial%8);
    };
    // Linen display forms are merchandise. Only they retain a sculpted profile.
    auto mannequin=[&](double u,double v,double z,double angle,int serial){
        const RGB shirts[]={0xf7dbb3,0xcc6145,0x478d7a,0xe2b45b,0x618aad};
        RGB skin=0xd4c8ae, shirt=shirts[serial%5],hair=skin;
        V front=axis*std::cos(angle)+forward*std::sin(angle);
        V right=forward*std::cos(angle)-axis*std::sin(angle);
        auto q=[&](double a,double b,double c){return p(u,v,z)+front*a+right*b+V(0,0,c);};
        struct Ring{double z,rx,ry,x;RGB col;};
        Ring profile[]={{0,.129,.17,0,shirt},{.34,.145,.188,.02,shirt},{.514,.122,.219,.035,shirt},
          {.593,.076,.085,.049,skin},{.663,.068,.073,.059,skin},{.708,.096,.088,.076,skin},
          {.827,.108,.093,.066,skin},{.884,.112,.102,.066,hair},{.957,.071,.062,.055,hair}};
        auto ring=[&](int j,int k){
            auto r=profile[j];
            double a=k*pi/3;
            return q(r.x+r.rx*std::cos(a),r.ry*std::sin(a),r.z);
        };
        for(int k=0;k<6;k++){
            for(int j=0;j<8;j++)
                m.quad(ring(j,k),ring(j,k+1),ring(j+1,k+1),ring(j+1,k),j==6&&k>=2&&k<=3?hair:profile[j+1].col);
            m.tri(ring(8,k),ring(8,k+1),q(.064,0,.978),hair);
        }
        for(int dir:{-1,1}){
            V elbow=q(.018,dir*.244,.24),wrist=q(.095,dir*.211,-.029);
            m.pole(q(.038,dir*.184,.464),elbow,.064,shirt,5);
            m.pole(elbow,wrist,.048,skin,5);
        }
    };
    // Recessed side walls carry illuminated prints. The long axis of the
    // camera sees these long before the lettering across the front reads.
    auto print=[&](double u,double v,double z,RGB tint,int k){
        box(u,v,z,.077,1.02,1.58,steel);
        if(resort || tackle){
            // Two-colour travel lithograph. The unlit mountains silhouette
            // against the paper, a narrow break revealing the sunlit bay.
            returnPanel(glow,u-.047,v,z,.932,1.489,tackle?0x957147:0x577a89);
            auto sheet=[&](double a,double b,double d){return p(u-d,v+a,z+b);};
            for(int j=0;j<16;j++){
                auto rim=[&](int n){return sheet(.121+.23*std::cos(n*pi/8),.19+.23*std::sin(n*pi/8),.052);};
                glow.tri(sheet(.121,.19,.052),rim(j+1),rim(j),0xffad66);
            }
            m.tri(sheet(-.466,.22,.058),sheet(.24,-.142,.058),sheet(-.466,-.142,.058),0x2c4d58);
            m.tri(sheet(.466,.041,.061),sheet(.466,-.142,.061),sheet(-.163,-.142,.061),0x426d73);
            for(int j=0;j<4;j++)
                returnPanel(glow,u-.059,v+.121,z-.196-.061*j,.34-.066*j,.019,0xe7ad78);
            returnPanel(m,u-.055,v,z-.579,.932,.331,accent);
            int n=0;while(lot.name[n])++n;
            for(int j=0;j<n;j++)
                letter(glow,p(u-.065,v+(j-.5*(n-1))*.143,z-.573),forward,.113,lot.name[j],bone);
            return;
        }
        returnPanel(glow,u-.047,v,z,.932,1.489,tint);
        returnPanel(m,u-.055,v,z+.163,.772,.905,k%2?accent:0x294042);
        const char* title=deco?"JAZZ":(seed==5||seed==16)?"DINE":seed==2?"FORM":
                          seed==3?"FISH":seed==0?"ZEST":seed==6?"PIER":shop?"CAFE":"LIVE";
        for(int j=0;j<4;j++)
            letter(glow,p(u-.066,v+(j-1.5)*.179,z+.371),forward,.14,title[j],0xffd592);
        for(int j=-4;j<=4;j++){
            double h=.137+.104*(1.+std::cos(.92*j+seed));
            returnPanel(glow,u-.065,v+.074*j,z-.218+h*.5,.039,h,j%2?0xf6a456:tube);
        }
        for(int j=0;j<3;j++)
            returnPanel(m,u-.063,v,z-.397-.078*j,.71-.077*j,.039,steel);
    };
    const bool boutique=seed==2 || seed==21;
    const bool dining=seed==5 || seed==16;
    auto ticketOffice=[&](double u,int b){
        // Lightbox between the ticket windows and the velvet-lined lobby.
        // Brass grilles stand proud of recessed glass and a marble counter.
        if(b==0 || b==4) {
            wash(u,-1.81,1.368,2.658,2.46,0x2b1218,0xbb6929);
            for(int k=-7;k<=7;k++){
                V a=p(u+.175*k,-1.756,2.59);
                V end=a+V(0,0,-2.454);
                m.quad(a,a+axis*.116+forward*.077,end+axis*.116+forward*.077,end,0x81252f);
            }
            print(u+1.176,-.703,1.446,0xe9c08b,b);
            return;
        }
        box(u,-.484,.582,2.65,.637,.902,0x733029);
        for(int j=-7;j<=7;j++)rect(m,u+j*.157,-.156,.58,.034,.89,0xc3915a);
        box(u,-.469,1.055,2.747,.89,.079,bone);
        rect(panes,u,-.592,1.826,2.618,1.457,0x305054);
        for(int j=-4;j<=4;j++)box(u+j*.282,-.543,1.823,.031,.044,1.466,0xc39b60);
        box(u,-.48,2.326,2.721,.139,.428,steel);
        for(int j=0;j<7;j++)
            letter(glow,p(u+(j-3)*.283,-.399,2.332),axis,.205,"TICKETS"[j],0xfdd88b);
        rect(m,u,-.502,1.53,.498,.572,0xc7ab80);
        for(int k=-2;k<=2;k++)rect(m,u,-.498,1.53+.082*k,.367,.032,steel);
    };
    auto market=[&](double u,int b){
        // Tilt two open produce bins towards the pavement. Split each row
        // into overlapping lobes so the edges break silhouette on approach.
        const RGB fruit[]={0xeeb246,0xb93e29,0x8fae45,0xe4722f,0x934942};
        for(int j=0;j<2;++j){
            const double v=-.241-j*.432,z=.903+.216*j;
            box(u,v,z-.159,2.385,.444,.292,0x906447);
            for(int k=-1;k<=1;k++){
                const double a=u+k*.781;
                box(a-.382,v,z,.048,.426,.177,0xb67c52);
                const RGB tint=fruit[(k+1+2*j+seed+b)%5];
                for(int q=-2;q<=2;++q){
                    const V root=p(a+q*.146,v+.047,z+.013);
                    const V apex=root+V(.017,0,.109+.034*std::cos((b+j+q)*4.2));
                    const V front=root+forward*.115,side=axis*.085;
                    m.tri(root-side,apex,front,tint);
                    m.tri(front,apex,root+side,tint);
                    m.tri(root-side,root-forward*.214,apex,tint);
                    m.tri(apex,root-forward*.214,root+side,tint);
                }
                rect(m,a,v+.232,z-.082,.201,.126,cream);
                rect(m,a,v+.239,z-.078,.111,.039,shade);
            }
        }
        box(u,-.442,.42,2.252,.77,.569,wood);
    };
    auto display=[&](double u,int b){
        // A clothing concession with a recessed lightbox, clothes rail and
        // plinths stacked with folded knitwear and wrapped boxes.
        const RGB clothes[]={0x426176,0xd4b688,0xb14435,0xe8bb5b,0xe6e0cd,0x2f5756};
        wash(u,-2.63,1.354,2.74,2.452,0x3a2924,0xa58058);
        if(b==0 || b==3)rect(panes,u,-2.594,1.422,2.566,2.263,0x594544);
        if(b==4)print(u+1.263,-.819,1.537,0xc1ab89,b);
        if(b==0 || b==3){
            // Linen shop mannequins, posed on terrazzo risers.
            box(u,-.502,.261,2.179,.753,.257,0xc7b094);
            rect(glow,u,-.113,.319,2.026,.028,0xffdaa2);
            word(glow,u,-2.535,1.931,.346,0xa9aba5);
            for(int k:{-1,1}){
                double c=u+.53*k;
                box(c,-.568,.422,.473,.49,.068,steel);
                mannequin(c,-.568,1.257,2.237-.293*k,seed+b+(k>0?3:1));
                for(int dir:{-1,1}){
                    V knee=p(c+.118*dir,-.57+.064*dir,.861);
                    m.pole(p(c+.098*dir,-.57,1.31),knee,.095,0x34424c,6);
                    m.pole(knee,p(c+.137*dir,-.56+.094*dir,.513),.067,0x34424c,6);
                    m.box(p(c+.137*dir-.044,-.504+.094*dir,.49),.241,.117,.102,bone,-.873);
                }
            }
            return;
        }
        box(u,-1.454,2.12,2.18,.043,.036,0xc4936b);
        for(int sideSign:{-1,1})box(u+sideSign,-1.454,2.342,.035,.035,.49,steel);
        for(int j=0;j<7;j++){
            double a=u-.88+.292*j, v=-1.412+j*.043,h=1.14-.071*((j+seed)%4);
            RGB fabric=clothes[(j+b)%6];
            m.quad(p(a-.133,v-.21,h),p(a-.07,v-.197,1.944),
                   p(a+.082,v+.17,1.944),p(a+.099,v+.247,h),fabric);
            m.quad(p(a-.133,v-.21,h),p(a-.119,v-.226,1.919),
                   p(a-.07,v-.197,1.944),p(a-.06,v-.189,h),fabric);
            box(a,-1.454,2.028,.027,.027,.179,0xc4936b);
        }
        box(u,-.445,.341,2.194,.69,.433,wood);
        rect(glow,u,-.093,.212,2.022,.044,0xffc397);
        for(int j=-1;j<=1;j++){
            int n=2+(b+j+1)%3;
            for(int k=0;k<n;k++)
                box(u+j*.628,-.434,.614+k*.106,.487-.01*k,.368,.093,clothes[(k+j+b+1)%6]);
        }
        if(b==1)fern(u-.944,.203,.117,.809,seed+b);
    };
    // Reception replaces a repeated seating group in the second bay. Keep
    // the forecourt clear where the standing guest is already animated.
    auto reception=[&](double u){
        constexpr RGB brass=0xb99961, walnut=0x563b34;
        box(u,-2.64,1.517,2.52,.252,2.764,walnut);
        rect(m,u,-2.503,2.026,2.295,1.033,brass);
        rect(m,u,-2.491,2.026,2.212,.947,0x233536);
        word(glow,u,-2.464,2.111,.238,0xebc798);
        for(int k:{-1,1})rect(glow,u+k*.69,-2.464,1.823,.419,.014,0xe9ab6c);
        for(int k=0;k<5;k++)
            letter(m,p(u+.155*(k-2),-2.459,1.821),axis,.114,"HOTEL"[k],bone);
        box(u,-.942,.63,2.297,.747,.994,walnut);
        box(u,-.942,1.155,2.446,.817,.096,0xd1c8b3);
        for(int j=-11;j<=11;j++)rect(m,u+j*.096,-.563,.658,.069,.825,0x906447);
        for(double z:{.234,1.062})rect(m,u,-.556,z,2.305,.028,brass);
        rect(glow,u,-.548,1.095,2.303,.022,0xf0a955);
        // Enamel tray of folded rack cards beside the registration book.
        box(u-.889,-1.079,1.266,.316,.227,.126,brass);
        for(int k=0;k<4;k++){
            const double a=u-.891+.014*std::cos(k),v=-1.153+.048*k,z=1.55-.048*k;
            const V lo=p(a-.115,v,1.325),hi=p(a-.115,v-.033,z);
            m.quad(lo,hi,hi+axis*.23,lo+axis*.23,k%2?0xb97440:0x426c6a);
            rect(m,a,v-.019,z-.023,.144,.016,bone);
        }
        // Bound ledger, folded stationery and the front desk bell.
        box(u-.372,-.951,1.233,.56,.368,.06,0x78392b);
        box(u-.376,-.947,1.269,.507,.328,.016,bone);
        box(u-.378,-.947,1.28,.014,.33,.008,brass);
        V bell=p(u+.124,-.762,1.203),up(0,0,1);
        m.pole(bell,bell+up*.03,.092,steel,12);
        for(int j=0;j<12;j++){
            auto dome=[&](int k,double r,double h){
                return bell+V(r*std::cos(k*pi/6),r*std::sin(k*pi/6),h);
            };
            m.quad(dome(j,.081,.03),dome(j+1,.081,.03),dome(j+1,.065,.081),dome(j,.065,.081),brass);
            m.tri(dome(j,.065,.081),dome(j+1,.065,.081),bell+up*.112,brass);
        }
        m.pole(bell+up*.104,bell+up*.136,.021,brass,8);
        // Handblown green shade with an opal underside.
        V foot=p(u+.787,-.974,1.203);
        m.pole(foot,foot+up*.039,.151,brass,8);
        m.pole(foot,foot+up*.423,.024,brass,5);
        auto arc=[&](int j,int k){
            return foot+axis*(k*.237)+forward*(.149*std::cos(j*pi/8))+up*(.404+.149*std::sin(j*pi/8));
        };
        for(int j=0;j<8;j++){
            m.quad(arc(j,-1),arc(j+1,-1),arc(j+1,1),arc(j,1),0x326255);
            for(int k:{-1,1})m.tri(foot+axis*(k*.237)+up*.404,arc(j+(k<0),k),arc(j+(k>0),k),brass);
        }
        glow.quad(arc(0,-1),arc(0,1),arc(8,1),arc(8,-1),0xffd892);
        glow.quad(arc(0,-1),arc(0,-1)+up*.018,arc(0,1)+up*.018,arc(0,1),0xe09a52);
        for(int k:{-1,1})m.pole(arc(0,k),arc(8,k),.011,brass,5);
    };
    auto cafe=[&](double u,int b){
        // Stepped back-bar bottles and shelf lights, facing the dark timber bar.
        for(int j=0;j<3;j++){
            double z=1.06+j*.415;
            wash(u,-2.67,z+.207,2.688,.415,0x321914,0x8e4a26);
            box(u,-2.533,z,2.68,.256,.072,wood);
            rect(glow,u,-2.399,z-.024,2.68,.016,0xffc665);
            for(int k=-4;k<=4;k++){
                const int variant=k+5+j+b;
                const double a=u+.266*k+.022*std::sin(variant*7.),v=-2.544+.033*std::cos(variant*4.);
                const double h=.143+.021*(variant%5),r=.046+.009*(variant%3);
                constexpr RGB colors[]={0x6e3324,0x4e5733,0x284349,0x64461e,0x463331};
                const RGB tint=colors[(variant+seed)%5];
                // Three facets describe the visible half of each bottle.
                // Keep the neck and label in the same opaque batch.
                auto rim=[&](int n,double dz){
                    return p(a+r*std::cos(n*pi/3),v+r*std::sin(n*pi/3),z+.036+dz);
                };
                for(int n=0;n<3;n++){
                    m.quad(rim(n,0),rim(n+1,0),rim(n+1,h),rim(n,h),tint);
                    auto neck=[&](int t){
                        const V root=p(a,v,z+.036+h);
                        return root+(rim(t,h)-root)*.38+V(0,0,.039);
                    };
                    m.quad(rim(n,h),rim(n+1,h),neck(n+1),neck(n),tint);
                }
                rect(m,a,v+.017,z+.096+h,.043,.052,tint);
                rect(m,a,v+.024,z+.123+h,.051,.022,variant%2?0xa98156:0xad4331);
                rect(m,a,v+r,z+.113,r,.067,variant%2?bone:0xcd8738);
                rect(m,a,v+r+.006,z+.12,.031,.014,tint);
            }
        }
        box(u,-1.055,.665,2.719,.61,1.079,wood);
        box(u,-1.055,1.203,2.768,.782,.077,0xaf906d);
        rect(glow,u,-.741,1.114,2.713,.026,0xfab163);
        for(int k=-6;k<=6;k++)
            rect(m,u+.205*k,-.738,.674,.087,.792,0x563b34);
        if(b%2==0)guest(u+.115,-1.948,1.796,seed+b+2);
        for(int k:{-1,1}){
            double a=u+k*.584;
            if((b==0&&k==1)||(b==3&&k==-1)){
                // Leave the standing bay open all the way to the counter.
                guest(a,-.149,-1.67+.34*k,seed+b+1);
            }else{
                m.pole(p(a,-.243,.126),p(a,-.243,.855),.053,steel,6);
                m.pole(p(a,-.243,.133),p(a,-.243,.164),.198,steel,12);
                m.pole(p(a,-.243,.819),p(a,-.243,.848),.236,0xc59d69,12);
                m.pole(p(a,-.243,.848),p(a,-.243,.921),.231,textiles[(b+seed)%4],12);
            }
            m.pole(p(a,-.813,1.238),p(a,-.813,1.388),.055,bone,6);
        }
    };

    // Two and a half metres of open shop behind the street line. End returns
    // and a ceiling occlude the sun, without translucent layers on mobile.
    if(seed==1){
        box(0,-12.8,1.98,span,4.4,4.32,shade);
        for(int k:{-1,1})box(k*(edge-.86),-6.72,1.98,1.72,7.76,4.32,shade);
        azureLobby(m,glow,panes);
    }else box(0,-8.92,1.98,span,12.16,4.32,shade);
    // Stop the upper mass behind the occupied rooms. Close the roof,
    // party-wall ends and unlit bays separately, leaving real openings.
    const double middle=(height+base)*.5;
    if(shop)box(0,-7.5,middle,span,15,height-base,paint);
    else{
        box(0,-8.85,middle,span,12.3,height-base,paint);
        box(0,-1.35,height-.05,span,2.7,.10,paint);
        for(int k:{-1,1})box(k*(edge-.16),-1.35,middle,.32,2.7,height-base,paint);
    }
    // A gridded floor catches the local pools of light below each pendant.
    // The darker continuous slab shows through the narrow grout joints.
    box(0,-1.4,.039,span,2.92,.18,0x6c6256);
    const int columns=i==6?12:20;
    const double tile=(span-.56)/columns;
    for(int col=0;col<columns;col++)for(int r=0;r<4;r++){
        const double a=.28-edge+col*tile,v=.06-.714*r;
        const RGB marble=(col+r)%2?0xbdb3a0:(deco?0x927c68:0xbac0ba);
        m.quad(p(a,v-.708,.133),p(a+tile-.006,v-.708,.133),
               p(a+tile-.006,v,.133),p(a,v,.133),marble);
    }
    box(0,-1.34,3.77,span,3.22,.72,shop?accent:paint);
    const int bays=i==6?3:5;
    const double bayWidth=(span-.56)/bays;
    for(int sideSign:{-1,1}){
        box(sideSign*(edge-.14),-1.36,1.81,.28,3.12,3.62,paint);
        box(sideSign*(edge-.14),.21,.45,.28,.045,.62,steel);
    }
    if(seed==1){
        for(int k:{-1,1})rect(m,k*4.055,-2.797,1.64,5.91,3.27,0x563b34);
    }else rect(m,0,-2.80,1.64,span-.56,3.27,shop?0x815739:0x563b34);
    if(i<10){
        // The exposed end walls face the chase camera. Reeded veneer and
        // a wall-mounted menu give them a secondary scale at oblique angles.
        const double c=edge-.28;
        returnPanel(m,c-.009,-1.316,1.413,2.611,2.508,0x563b34);
        for(int k=0;k<18;k++)
            returnPanel(m,c-.021,-.111-.142*k,1.417,.096,2.481,0x906447);
        returnPanel(m,c-.031,-1.037,1.57,1.187,1.319,0xc29e62);
        returnPanel(m,c-.039,-1.037,1.57,1.129,1.264,steel);
        int n=0;while(lot.name[n])++n;
        for(int j=0;j<n;j++)
            letter(glow,p(c-.05,-1.037+(j-(n-1)*.5)*.149,1.985),forward,.134,lot.name[j],tube);
        for(int k=0;k<6;k++){
            const double w=.508+.142*std::sin(seed+1.855*k);
            returnPanel(m,c-.049,-1.472+w*.5,1.737-.112*k,w,.029,bone);
            returnPanel(m,c-.049,-.684,1.737-.112*k,.116,.034,0xe5bc78);
        }
        returnPanel(glow,c-.043,-1.253,2.431,2.29,.066,0xffca7a);
    }
    for(int b=0;b<bays;b++){
        const double u=(b-(bays-1)*.5)*bayWidth;
        bool entrance=b==bays/2;
        if(b){
            box(u-bayWidth*.5,-.03,1.72,.106,.22,3.44,steel);
            rect(m,u-bayWidth*.5,.084,1.74,.023,3.32,bone);
        }
        const bool crates=produce && (b==0 || b==3);
        if(!entrance && !boutique && !dining && !cinema && !crates && (b+seed)%3==0
           && !(b==1 && (deco || resort))){
            rect(panes,u,-.165,1.39,bayWidth,2.55,0x577077);
            rect(m,u,-.15,1.44,.055,2.55,steel);
            rect(m,u,-.145,.315,bayWidth,.37,steel);
            for(int k=0;k<3;k++)
                rect(m,u,-.124,1.11+.14*k,.85-.2*k,.033,bone);
        } else {
            if(!entrance && cinema){
                ticketOffice(u,b);
                if(b==1)guest(u-.436,.521,-1.052,seed+b);
            }else if(!entrance && boutique){
                display(u,b);
                if(b==3)guest(u+.313,.637,-1.981,seed+b);
            }else if(!entrance && dining){
                cafe(u,b);
            }else if(b==1 && !entrance && (deco || resort)){
                reception(u);
                if(seed<8 && (b+seed)%3!=0)guest(u-.436,.521,-1.052,seed+b);
            }else if(!entrance && (deco || resort)){
                // A hotel lobby with ribbed wood panels, brass sconces and sofas.
                wash(u,-2.75,1.408,2.611,2.493,0x271b16,seed%2?0x996a43:0x658589);
                for(int k=-6;k<=6;k++)
                    rect(m,u+.19*k,-2.72,1.35,.108,2.48,0x906447);
                rect(m,u,-2.69,1.759,1.48,.91,0xc7a56c);
                rect(m,u,-2.68,1.759,1.372,.81,0x432c2a);
                word(glow,u,-2.655,1.76,.157,tube);
                box(u,-1.814,.604,2.1,.272,.866,accent);
                for(int k:{-1,1}){
                    box(u+k*.935,-1.43,.469,.204,.86,.621,accent);
                    box(u+k*.422,-1.417,.472,.82,.66,.232,paint);
                    glow.box(p(u+k*.96,-2.68,1.84),.13,.134,.554,0xffc776);
                }
                box(u,-.73,.494,.83,.422,.077,0xc49c6d);
                box(u,-.73,.28,.182,.16,.382,steel);
                if(b==0 || b==3){
                    fern(u+1.046,-.282,.132,.912,seed+b);
                    print(u+1.219,-1.398,1.749,0xb27556,seed);
                }
            }else if(!entrance && (shop || (b+seed)%2)){
                if(crates)market(u,b);
                box(u,-1.33,.59,bayWidth-.27,.67,.92,shop?wood:accent);
                box(u,-1.33,1.06,bayWidth-.17,.81,.063,bone);
                rect(m,u,-.99,.27,bayWidth-.28,.18,shade);
                if(shop && (b==(bays==3?2:1))){
                    print(u+1.307,-1.234,1.477,0x99584b,seed);
                    guest(u-.32,-2.179,1.789,seed+b);
                    box(u+.43,-1.264,1.214,.464,.232,.276,steel);
                    rect(glow,u+.43,-1.139,1.215,.396,.18,0x647a81);
                }
                for(int k=0;k<3;k++){
                    double z=1.28+k*.41;
                    wash(u,-2.745,z+.205,bayWidth-.24,.41,0x2c201d,shop?0x9e683e:0x426672);
                    box(u,-2.581,z,bayWidth-.21,.301,.071,wood);
                    rect(glow,u,-2.424,z-.021,bayWidth-.21,.019,0xffb673);
                    // Stagger cartons along the shelf. Fold the coloured
                    // sidewalls back to give the labels real parallax.
                    constexpr RGB stock[]={0xa85c38,0xc09555,0x547877,0x733b31,0x51584c};
                    for(int q=-2;q<=2;q++){
                        int n=q+2+k+seed+b;
                        double h=.18+.059*(n%3),a=u+.403*q,v=-2.47-.019*(n%4);
                        double half=.084+.019*((n+2)%3),low=z+.036;
                        RGB tint=stock[(n+k)%5];
                        rect(m,a,v,low+h*.5,2*half,h,tint);
                        for(int dir:{-1,1}){
                            const V root=p(a+dir*half,v,low),back=root-forward*.156;
                            const V top(0,0,h);
                            if(dir>0)m.quad(root,root+top,back+top,back,tint);
                            else m.quad(back,back+top,root+top,root,tint);
                        }
                        m.quad(p(a-half,v,low+h),p(a-half,v-.156,low+h),
                               p(a+half,v-.156,low+h),p(a+half,v,low+h),tint);
                        rect(m,a,v+.006,low+h*.53,half*1.6,h*.39,n%2?bone:0xd7b475);
                        rect(m,a,v+.012,low+h*.57,half,.019,tint);
                    }
                }
            }else if(!entrance){
                // Rolled steel shutters on the closed bays.
                rect(m,u,-.134,1.37,bayWidth,2.58,0x585b5d);
                for(int k=0;k<23;k++)
                    rect(m,u,-.13,.195+.108*k,bayWidth,.071,0x858889);
                rect(m,u,-.117,.508,.27,.079,steel);
            }else{
                if(i<7){
                    if(!shop) fern(u+1.179,.317,.119,1.086,seed);
                    if(i%2==1)fern(u-1.138,.317,.119,.844,seed+1);
                    if(!deco)print(u+1.154,-.688,1.422,0xd09c79,seed);
                }
                // Shadowed entry portals reveal brass pulls and tenant boards.
                for(int k:{-1,1}){
                    const double v=-1.232;
                    const double side=u+k*(bayWidth*.5-.114);
                    box(side,v,1.37,.113,2.242,2.52,wood);
                    box(side-k*.081,v,1.54,.056,.645,.912,steel);
                    // Flush inlays on the inner face of the tenant board.
                    for(int r=0;r<5;r++)
                        returnPanel(m,side-k*.115,v+.05,1.75-r*.127,.377-.03*(r%3),.028,bone);
                }
                if(seed!=1){
                    rect(m,u,-2.74,1.31,1.76,2.42,black);
                    rect(panes,u,-2.72,1.34,1.52,2.22,0x374850);
                    for(int k:{-1,1})rect(m,u+k*.073,-2.69,1.29,.038,.51,0xeaaf70);
                }
            }
            if(entrance){
                // A recessed entrance mat, two brass nosings and a threshold
                // drain keep the fine detail visible from pavement height.
                const double w=bayWidth-.56;
                box(u,-.484,.144,w,.792,.02,0x252929);
                for(double v:{-.858,-.104})
                    box(u,v,.156,w,.032,.012,0xb39b68);
                for(int k=-6;k<=6;k++){
                    V a=p(u-w*.458,-.477+.051*k,.157);
                    V end=a+axis*(w*.916);
                    m.quad(a,end,end+forward*.023,a+forward*.023,0x3f4140);
                }
                if(seed!=1){
                    rect(m,u,-2.667,1.307,.056,2.334,0xa39581);
                    rect(m,u,-2.659,.376,1.49,.275,0x606468);
                }
                for(int k:{-1,1}){
                    double c=u+k*(bayWidth*.5-.114);
                    // Brushed kickplates and hinges wrap onto the return.
                    box(c,-.087,.387,.139,.081,.473,0x806d58);
                    for(int j=0;j<3;j++)box(c,-.061,.816+j*.71,.089,.046,.081,0xaf956b);
                }
            }
            // Low brass pendant lights and grazing lights on the display jambs.
            if(seed==1 && entrance){
                glow.box(p(0,-1.467,3.323),1.087,.542,.031,0xffdda2);
            }else if((boutique || dining || deco) && i<7){
                int lamps=(dining && !entrance)?2:1;
                for(int j=0;j<lamps;j++){
                    double c=u+(j-(lamps-1)*.5)*1.198;
                    double z=2.272+.082*((seed+b+j)%3),d=-.59;
                    m.pole(p(c,d,3.42),p(c,d,z+.209),.014,dark,3);
                    auto rim=[&](int t,double r,double h){
                        return p(c+std::cos(t*pi/7)*r,d+std::sin(t*pi/7)*r,z+h);
                    };
                    for(int t=0;t<14;t++){
                        m.quad(rim(t,.228,0),rim(t+1,.228,0),rim(t+1,.183,.146),rim(t,.183,.146),0xb78851);
                        m.quad(rim(t,.183,.146),rim(t+1,.183,.146),rim(t+1,.049,.222),rim(t,.049,.222),0xc49862);
                        m.quad(rim(t,.229,-.018),rim(t+1,.229,-.018),rim(t+1,.228,0),rim(t,.228,0),steel);
                        glow.quad(rim(t,.172,-.047),rim(t+1,.172,-.047),rim(t+1,.219,-.018),rim(t,.219,-.018),0xf2b865);
                        glow.tri(rim(t+1,.172,-.047),rim(t,.172,-.047),p(c,d,z-.06),0xffdc98);
                    }
                }
                rect(glow,u,-.067,2.552,bayWidth-.189,.028,0xffdcba);
            }else{
                m.pole(p(u,-.883,3.41),p(u,-.883,2.52),.016,dark,3);
                box(u,-.883,2.53,.39,.39,.12,steel);
                glow.box(p(u,-.883,2.43),.29,.29,.12,0xffd091);
            }
        }
        rect(panes,u,-.09,3.015,bayWidth,.66,0x39474b);
        rect(m,u,-.075,3.015,.047,.67,steel);
        if(deco || resort){
            // Angled intake slats behind the transom.
            for(int j=0;j<6;j++){
                V a=p(u-bayWidth*.467,-.044,2.749+j*.093);
                V end=a+axis*(bayWidth*.934);
                V lip=forward*.112+V(0,0,-.046);
                m.quad(a,end,end+lip,a+lip,0x756c5e);
            }
        }
    }
    box(0,.018,2.665,span-.38,.119,.11,steel);
    if(tackle){
        // Angler's shop. A salt-stained wooden rack carries boards and floats.
        double c=-edge+1.324;
        for(int j=0;j<3;j++){
            double d=c+.482*j, h=1.883+.195*std::cos(j*2.);
            V up(0,0,h*.5),center=p(d,.207,.17+h*.5);
            V side=axis*.288+forward*.151;
            auto ellipse=[&](int k,double r){
                double a=k*pi/8;
                return center+(up*std::cos(a)+side*std::sin(a))*r;
            };
            RGB board=j==0?0xc97738:j==1?0x297684:0xe0bf78;
            for(int k=0;k<16;k++){
                m.tri(center,ellipse(k,.947),ellipse(k+1,.947),board);
                m.quad(ellipse(k,.947),ellipse(k,1.),ellipse(k+1,1.),ellipse(k+1,.947),bone);
            }
            V line=forward*.016;
            m.quad(center-up*.927+line,center+up*.927+line,
                   center+up*.927+side*.083+line,center-up*.927+side*.083+line,bone);
        }
        box(c+.467,.167,.161,1.698,.609,.088,wood);
        box(c+.467,.443,.447,1.694,.066,.091,wood);
        for(int k:{-1,1})box(c+.467+k*.835,.441,.35,.061,.057,.47,wood);
        for(int j=0;j<5;j++){
            double a=edge-1.411+.207*j,z=1.741+.222*std::sin(j*2.);
            m.pole(p(a,.122,2.672),p(a,.122,z+.125),.014,wood,3);
            m.pole(p(a,.122,z-.143),p(a,.122,z+.143),.083,j%2?0xc34228:0xe59744,6);
            m.pole(p(a,.122,z-.026),p(a,.122,z+.048),.086,bone,6);
        }
    }
    if(dining || boutique){
        // Split return lighting and a scaled-down hours board under the canopy.
        for(int k=-2;k<=2;k++){
            double a=k*bayWidth;
            box(a,1.167,3.001,.284,.284,.072,steel);
            glow.box(p(a,1.167,2.955),.19,.19,.03,0xffdbaf);
        }
        const double c=-edge+.247;
        box(c,.682,2.453,.077,1.192,.558,steel);
        for(int k:{-1,1})box(c,.68+k*.457,2.78,.037,.034,.508,0xb48862);
        for(int j=0;j<4;j++)
            letter(glow,p(c-.059,.683+(j-1.5)*.256,2.453),forward,.209,"OPEN"[j],tube);
    }
    if(shop && !lot.blade && i!=6){
        // Painted enamel roundels on steel brackets, double-sided citrus design.
        const double c=4.42, z=4.84, v=1.54;
        box(c,1.018,z+.91,.077,2.046,.102,steel);
        for(int k:{-1,1})box(c,v+k*.312,z+.63,.034,.032,.48,steel);
        m.pole(p(c-.084,v,z),p(c+.084,v,z),.746,accent,24);
        m.pole(p(c-.088,v,z),p(c+.088,v,z),.672,bone,24);
        for(int k:{-1,1})for(int j=0;j<8;j++){
            auto circle=[&](double t,double r){return p(c+k*.109,v+r*std::cos(t),z+r*std::sin(t));};
            double a=pi/4*j;
            RGB ink=i==0?0xed7b29:accent;
            for(int seg=0;seg<3;seg++){
                V a0=circle(a+.3927,.08),a1=circle(a+.052+.225*seg,.577),
                  a2=circle(a+.052+.225*(seg+1),.577);
                if(k>0)m.tri(a0,a1,a2,ink);else m.tri(a0,a2,a1,ink);
            }
        }
    }
    if(shop) {
        // Three seams across the roll give the painted canvas a shallow
        // catenary between arms. Scallops follow the fabric along the valance.
        const int divisions=(i==6?15:seed%2?23:29);
        const double stepWidth=(span-.42)/divisions;
        const double depth=1.65;
        auto hem=[&](double u,int n){
            double sag=1.-(u*u)/((edge-.21)*(edge-.21));
            double a=n/3.;
            return p(u,depth*a,3.45-.59*a-.11*a*(1.-a)-.062*sag*a);
        };
        for(int j=0;j<divisions;j++){
            double a=-edge+.21+j*stepWidth,b=a+stepWidth;
            RGB cloth=j%2?bone:accent;
            for(int r=0;r<3;r++)
                m.quad(hem(a,r),hem(b,r),hem(b,r+1),hem(a,r+1),cloth);
            for(int k=0;k<4;k++){
                auto flap=[&](int q){
                    double t=q*.25;
                    return hem(a+stepWidth*t,3)+forward*(.012*std::sin(pi*t))-
                        V(0,0,.149+.092*std::sin(pi*t));
                };
                V lo=flap(k),hi=flap(k+1);
                m.quad(hem(a+k*stepWidth*.25,3),hem(a+(k+1)*stepWidth*.25,3),hi,lo,cloth);
                V hemOffset=V(0,0,-.016);
                m.quad(lo,hi,hi+hemOffset,lo+hemOffset,0xb29d7f);
            }
        }
        for(int k=-1;k<=1;k++){
            const double u=k*(edge-.298)*.62;
            V toe=hem(u,3)-V(0,0,.051);
            m.pole(p(u,.04,3.389),toe,.026,steel,4);
            m.pole(p(u,.04,2.356),toe,.023,steel,4);
        }
        for(int sideSign:{-1,1}){
            m.pole(p(sideSign*(edge-.245),1.64,2.86),p(sideSign*(edge-.245),0,2.345),.03,steel,4);
            m.pole(p(sideSign*(edge-.245),0,3.45),p(sideSign*(edge-.245),1.64,2.86),.03,steel,4);
        }
        word(m,0,.279,3.78,.48,bone);
    }else if(cinema){
        // A shallow, splayed marquee. Raised metal lettering casts small
        // shadows against the lightbox. The second line faces up the street.
        for(int dir:{-1,1}){
            const V start=p(dir*(edge-.18),.03,3.506);
            const V end=p(dir*4.162,2.223,3.506);
            const V along=(end-start).unit()*(-dir);
            const V out=V(0,0,1).cross(along),up(0,0,.571);
            glow.quad(start-up,start+up,end+up,end-up,0xf6cb88);
            for(int k:{-1,1}){
                const V offset=up*k;
                m.quad(start+offset,end+offset,end+offset+V(0,0,.137*k),
                       start+offset+V(0,0,.137*k),accent);
                for(int j=0;j<16;j++){
                    const V c=start+(end-start)*((j+.5)/16.)+offset*1.112+out*.034;
                    const V l=along*.034,h(0,0,.034);
                    glow.quad(c-l-h,c-l+h,c+l+h,c+l-h,0xffdb8c);
                }
            }
            auto title=[&](const char* text,int n,double dz,double h){
                for(int k=0;k<n;k++)
                    letter(m,(start+end)*.5+along*((k-.5*(n-1))*h*1.145)+out*.023+V(0,0,dz),
                           along,h,text[k],black);
            };
            title("LUNA",4,.193,.452);
            title("CINEMA",6,-.272,.217);
        }
        box(0,1.119,3.493,8.336,2.206,1.344,accent);
        rect(m,0,2.234,3.49,8.277,1.114,0x652636);
        word(glow,0,2.258,3.51,.749,tube);
        for(int k:{-1,1}){
            rect(glow,0,2.243,3.49+k*.51,8.28,.049,tube);
            for(int j=-1;j<=1;j++)rect(glow,k*(2.76+.136*std::abs(j)),2.246,
                    3.49+j*.183,1.627-.272*std::abs(j),.046,tube);
            const V corner=p(k*4.162,0,2.823);
            m.tri(corner,p(k*(edge-.18),0,2.823),corner+forward*2.223,wood);
        }
    }else{
        // Segmented valances break the long cornice at each party wall.
        const bool loft=lot.style==Loft;
        const double lip=loft?1.212:resort?2.077:1.83;
        const double depth=(lip-.142)/1.688;
        box(0,lip*.5-.058,3.135,span-.21,lip+.107,.22,loft?steel:bone);
        box(0,lip,3.14,span-.23,.053,.13,accent);
        if(deco)rect(glow,0,lip+.03,3.083,span-.26,.028,tube);
        if(resort){
            for(int k=-3;k<=3;++k)if(k){
                const double u=k*1.996;
                m.pole(p(u,.108,3.943),p(u,lip-.043,3.218),.024,steel,4);
                rect(m,u,lip+.034,3.14,.162,.172,0xbd955f);
            }
        }
        // Warm timber soffit, fascia clips and transverse joints are seen
        // in silhouette as one drives under the continuous band of canopies.
        for(int k=0;k<8;k++){
            V a=p(-edge+.147,.142+k*.201*depth,3.014);
            V b=a+axis*(span-.294);
            m.quad(a,a+forward*(.18*depth),b+forward*(.18*depth),b,k%2?0x906447:0x815739);
        }
        for(int k=-2;k<=2;k++){
            double u=2.82*k;
            box(u,lip*.5+.024,3.005,.054,lip-.131,.048,steel);
            rect(m,u,lip+.032,3.145,.062,.127,0x62605d);
        }
        if(!boutique && !dining)for(int k=-2;k<=2;k++){
            const double u=(k+.32)*2.756;
            auto disc=[&](Mesh& dest,double r,double d,RGB tint){
                V center=p(u,lip*.65,d);
                for(int j=0;j<8;j++){
                    auto rim=[&](int t){return center+(axis*std::cos(t*pi/4)+forward*std::sin(t*pi/4))*r;};
                    dest.tri(center,rim(j+1),rim(j),tint);
                }
            };
            disc(m,.155,2.993,steel);
            disc(glow,.109,2.985,0xf3b970);
        }
        if(resort || loft){
            // Hotels have individual brass letters above the door. The
            // warehouse conversions keep the sign offset on a brick fascia.
            const double a=loft?-3.17:0.;
            if(loft)box(a,.295,3.705,5.51,.085,.858,0x553931);
            word(m,a+.024,.347,3.681,.581,0x3e2823);
            word(glow,a,.389,3.713,.581,tube);
        }else{
            box(0,.295,3.705,span-.77,.085,.858,accent);
            word(glow,0,.35,3.7,.581,tube);
            for(int sideSign:{-1,1})for(double d:{-.1,.1})
                rect(glow,sideSign*(edge-1.66),.346,3.70+d,1.69,.032,tube);
        }
    }
    if(cinema || seed==10 || seed==14){
        // Enamel roundels stand clear of the wall on steel outriggers. A
        // crescent, a rolling swell and a broadcast motif replace three of
        // the vertical sign boxes along the two approaches.
        const double c=-edge+1.186,z=cinema?5.921:5.631,v=1.704;
        for(int k:{-1,1})box(c,.857,z+.571*k,.141,1.795,.086,steel);
        m.pole(p(c-.138,v,z),p(c+.138,v,z),1.327,accent,32);
        m.pole(p(c-.15,v,z),p(c+.15,v,z),1.254,0x30242e,32);
        for(int face:{-1,1}){
            auto q=[&](double a,double b){return p(c+.171*face,v-a*face,z+b);};
            for(int j=0;j<40;j++){
                auto rim=[&](int t,double r){return q(r*std::cos(t*pi/20),r*std::sin(t*pi/20));};
                glow.quad(rim(j,1.138),rim(j,1.198),rim(j+1,1.198),rim(j+1,1.138),tube);
            }
            for(int j=0;j<20;j++){
                if(cinema){
                    auto disk=[&](int n,bool inside){
                        // Both arcs meet at the same two tips.
                        const double x=inside?.036:.356,y=.474;
                        const double start=std::atan2(y,x);
                        const double t=start+(2*pi-2*start)*n/20.;
                        const double r=std::hypot(x,y);
                        return q(.1+(inside?.32:0.)+r*std::cos(t),.243+r*std::sin(t));
                    };
                    if(j>0)glow.tri(disk(j,false),disk(j,true),disk(j+1,true),tube);
                    if(j<19)glow.tri(disk(j,false),disk(j+1,true),disk(j+1,false),tube);
                }else if(seed==10){
                    for(int k=0;k<3;k++){
                        auto wave=[&](int n,double dz){
                            const double a=(n-10)*.073;
                            return q(a,.04+k*.238+.113*std::sin(a*5.)+dz);
                        };
                        glow.quad(wave(j,0),wave(j,.061),wave(j+1,.061),wave(j+1,0),tube);
                    }
                }else{
                    const double a=(j-9.5)*.074,h=.083+.224*(1.+std::sin(j*1.33))+.11*std::cos(j*.82);
                    glow.quad(q(a-.021,.288-h*.5),q(a-.021,.288+h*.5),
                              q(a+.021,.288+h*.5),q(a+.021,.288-h*.5),tube);
                }
            }
            int n=0;while(lot.name[n])++n;
            for(int j=0;j<n;j++)
                letter(glow,q((j-.5*(n-1))*.348,-.623),forward*(-face),.304,lot.name[j],bone);
        }
    }else if(lot.blade){
        // The far end of Azure frames the whole name from the starting grid.
        const bool azure=seed==1;
        const double u=shop?-1.75:azure?edge-.92:-edge+.92;
        const double v=(shop||resort)?1.984:1.52,w=1.42;
        int n=0;while(lot.name[n])++n;
        const double spacing=azure?.872:shop?.935:1., h=n*spacing+.52, z=3.94+h*.5;
        if(shop)box(u,-.09,z,.14,.14,h,steel);
        for(int k:{-1,1})box(u,v*.43,z+k*(h*.5-.48),.142,v,.12,steel);
        box(u,v,z,.375,w,h,accent);
        box(u,v,z,.406,w-.125,h-.13,0x30262e);
        for(int k:{-1,1}){
            glow.box(p(u,v+k*(w*.5-.105),z),.422,.036,h-.239,tube);
            for(int j=0;j<n;j++)
                letter(glow,p(u+k*.214,v,z+((n-1)*.5-j)*spacing),forward*(-k),.793*spacing,lot.name[j],tube);
        }
    }
    // Repeating balconies and eyebrows stop short of the adjacent parcel.
    // The half-round ends use a single sweep rather than intersecting tubes.
    auto ledge=[&](double z,double w,double d,double h,RGB finish,RGB stripe){
        const double r=d*.5, a=w*.5-r;
        V prev;
        for(int j=0;j<=14;j++){
            int sideSign=j<7 || j==14?1:-1;
            double t=(j%7)*pi/6.+(sideSign>0?0.:pi);
            V cur=p(sideSign*a+r*std::sin(t),r-r*std::cos(t),z);
            if(j>0){
                V up(0,0,h*.5);
                m.quad(prev-up,cur-up,cur+up,prev+up,finish);
                m.tri(p(0,r,z+h*.5),prev+up,cur+up,finish);
                m.tri(p(0,r,z-h*.5),cur-up,prev-up,0xa49783);
            }
            prev=cur;
        }
        rect(m,0,d+.012,z,2*a,.047,stripe);
    };
    const RGB windowColors[]={0x3d555d,0x49646d,0x293f4b,0x577780,0x4e696b};
    for(int level=0;level<lot.levels;level++){
        const double z=base+floor*(level+.5), sill=z-floor*.5;
        const int count=deco?5:(i==6?3:4);
        const double pitch=(span-.64)/count;
        if(resort){

            box(0,.66,sill,span-.05,1.47,.207,bone);
            rect(m,0,1.405,sill-.054,span-.08,.056,accent);
            rect(panes,0,1.252,sill+.54,span-.38,.78,0x476571);
            rect(m,0,1.264,sill+.96,span-.35,.057,bone);
            rect(m,0,1.264,sill+.166,span-.35,.046,steel);
            for(int k=0;k<=count;k++){
                const double u=(k-count*.5)*pitch;
                if(k%2==0)box(u,.655,z,.145,1.32,floor-.06,k%4?accent:bone);
                for(double dx:{0.,pitch*.5})
                    if(k<count || dx==0)rect(m,u+dx,1.271,sill+.56,.039,.87,steel);
            }
        }else if(deco){
            ledge(sill+.167,span-.13,.89,.206,bone,accent);
            rect(m,0,.006,sill+.445,span-.26,.072,accent);
        }else if(shop){
            rect(m,0,.012,z,span-.25,2.912,paint);
            for(int k=0;k<10;k++)
                rect(m,0,.019,z+1.33-.282*k,span-.26,.014,0x97725b);
        }
        for(int j=0;j<count;j++){
            const int style=(seed*17+j*7+level*13)%19;
            const double u=(j+.5-count*.5)*pitch;
            const bool spine=deco && j==2;
            const double w=pitch*(resort?.975:shop?.48:deco?.78:.65);
            const double h=resort?2.87:shop?1.61:2.056;
            const bool furnished=!shop && !spine &&
                (style==3 || style==11 || style==16 || (level<2 && (style==2 || style==6)));
            if(!shop){
                const double front=resort?.03:0;
                const RGB face=resort?steel:paint;
                if(furnished){
                    for(int k:{-1,1}){
                        rect(m,u,front,z+k*(floor+h)*.25,pitch,(floor-h)*.5,face);
                        rect(m,u+k*(pitch+w)*.25,front,z,(pitch-w)*.5,h,face);
                    }
                    room(m,glow,roomGlass,p(u,0,z),s,w,h,seed*31+level*7+j,
                         deco?accent:0x584740,resort?0xd9b793:0xc6b59f);
                }else rect(m,u,front,z,pitch,floor,face);
            }
            if(spine)continue;
            if(!furnished){
                rect(m,u,.042,z,std::min(pitch,w+.224),h+.19,shop?bone:deco?accent:0x584740);
                rect(m,u,.047,z,std::min(pitch,w+.091),h+.086,0x292729);
                auto glassStart=panes.data.size();
                rect(panes,u,.053,z,w,h,windowColors[style%5]);
                for(size_t a=glassStart;a<panes.data.size();a++){
                    auto& v=panes.data[a];
                    if(v.pos.z<z)v.rgb=0x21333a;
                }
            }
            if(!resort){
                // Deep reveals, end caps and a continuous cast shadow below
                // each projecting lintel. Avoid coplanar strips on the glass.
                double protrusion=shop?.158:deco?.338:.217;
                double header=z+h*.5+.057;
                V a=p(u-w*.5-.103,.045,header),b=a+axis*(w+.206);
                V nose=forward*protrusion,lip=V(0,0,.076);
                m.quad(a,b,b+nose,a+nose,0x746456);
                m.quad(a+nose,b+nose,b+nose+lip,a+nose+lip,shop?bone:paint);
                m.quad(a+lip,a+nose+lip,b+nose+lip,b+lip,bone);
                for(int sign:{-1,1}){
                    double k=u+sign*(w*.5+.032);
                    V low=p(k,.047,z-h*.5),high=low+V(0,0,h+.061);
                    m.quad(low,high,high+nose*.41,low+nose*.41,0x6d6559);
                    V cap=axis*(sign*.054);
                    m.quad(low+nose*.41,high+nose*.41,high+nose*.41+cap,low+nose*.41+cap,deco?accent:bone);
                    V end=sign>0?b:a;
                    m.quad(end,end+lip,end+lip+nose,end+nose,0x9f907c);
                }
            }
            if(deco && !furnished && (j==1 || j==3) && level<3 && (seed+level)%2==0){
                // Quarter-round fabric hoods flank the central Deco spine.
                // The rolled edge follows the same curved ribs as the end
                // panels, with a shallow sag between the two arms.
                const double reach=.73+.074*(style%5),half=w*.5+.087;
                const RGB canvas=accent|0xe0000000u;
                const double lipZ=z+h*.5-.68;
                auto hood=[&](int rib,int step){
                    double t=step*pi/10.,side=(rib-2)*.5;
                    return p(u+side*half,.151+reach*std::sin(t),
                             lipZ+.693*std::cos(t)-.047*(1.-side*side)*std::sin(t));
                };
                for(int rib=0;rib<4;rib++){
                    for(int step=0;step<5;step++){
                        m.quad(hood(rib,step),hood(rib+1,step),
                               hood(rib+1,step+1),hood(rib,step+1),canvas);
                    }
                    auto a=hood(rib,5),b=hood(rib+1,5);
                    for(int band=0;band<3;band++){
                        V drop(0,0,band==0?.115:band==1?.029:.036);
                        m.quad(a,b,b-drop,a-drop,band==1?piping:canvas);
                        a=a-drop;b=b-drop;
                    }
                }
                for(int rib:{0,4}){
                    V pivot=p(u+(rib-2)*half*.5,.151,lipZ);
                    for(int step=0;step<5;step++){
                        auto a=hood(rib,step),b=hood(rib,step+1);
                        if(rib==4)std::swap(a,b);
                        m.tri(pivot,a,b,canvas);
                    }
                    V a=hood(rib,5),b=V(0,0,-.038);
                    m.quad(pivot,a,a+b,pivot+b,steel);
                }
            }
            if(shop && (style==3 || style==11 || style==16)){
                // A lowered shade above a dark valance and a floor lamp silhouette.
                rect(glow,u,.058,z,w,h,style==3?0xd0a275:0x9d7a59);
                rect(m,u,.061,z+h*.33,w,h*.34,0xaf875c);
                for(int t=0;t<5;t++)rect(m,u,.064,z+h*(.18+t*.061),w,.017,0x795541);
                rect(m,u-w*.308,.069,z-h*.287,.035,h*.417,steel);
                rect(glow,u-w*.308,.076,z-h*.104,.379,.267,0xffcc82);
                rect(m,u+w*.256,.077,z-h*.39,w*.399,h*.22,0x604334);
            }
            if(!furnished && (style%4==0 || style%7==0)){
                const double curtain=w*(.12+.04*(style%5));
                rect(m,u-(w-curtain)*.5,.067,z,curtain,h,0xb3afa0);
                for(int b=0;b<3;b++)
                    rect(m,u-w*.5+curtain*(.15+.29*b),.073,z,.037,h,0x918a7e);
            }
            rect(m,u,.088,z,.065,h,steel);
            if(!resort)rect(m,u,.083,z+h*.235,w,.069,steel);
            if(shop){
                for(int sign:{-1,1}){
                    // Hinged shutters. The rebate and projecting louvers
                    // catch the sun at different angles on each leaf.
                    const double angle=.07+.16*((style+sign+5)%5);
                    const V hinge=p(u+sign*(w*.5+.134),.115,z);
                    V along=axis*(sign*std::cos(angle))+forward*std::sin(angle);
                    V face=forward*std::cos(angle)-axis*(sign*std::sin(angle));
                    auto panel=[&](double a,double b,double low,double high,double front,double back,RGB paintColor){
                        V bottom=hinge+V(0,0,low)+face*front;
                        V top=hinge+V(0,0,high)+face*back;
                        if(sign<0)std::swap(a,b);
                        m.quad(bottom+along*a,top+along*a,top+along*b,bottom+along*b,paintColor);
                    };
                    const RGB faded=flora::tint(accent,1.12+.059*(style%3));
                    panel(0,.505,-.868,.868,0,0,flora::tint(accent,.58));
                    for(double c:{0.,.451})panel(c,c+.054,-.87,.87,.043,.043,faded);
                    for(int k=0;k<10;k++){
                        double baseZ=-.777+.158*k;
                        panel(.05,.458,baseZ,baseZ+.136,.064,.007,k%3?accent:faded);
                    }
                    for(int end:{-1,1}){
                        panel(.052,.453,end*.818-.052,end*.818+.052,.042,.042,accent);
                        panel(.005,.207,end*.782-.017,end*.782+.017,.074,.074,steel);
                    }
                    // Dark streaks run down below the end of the sill,
                    // tapering and fading as they meet the siding.
                    for(int stain=0;stain<3;++stain){
                        double a=u+sign*(w*.5+.137-.062*stain);
                        V start=p(a,.024,z-.946);
                        V end=start-V(.018*sign,0,.219+.16*std::cos(style+sign+3*stain));
                        m.tri(start-axis*.024,start+axis*.024,end,flora::tint(paint,.79+.062*stain));
                        m.data.back().rgb=paint;
                    }
                }
                if(style%3==0){
                    box(u,.26,z-.642,.89,.57,.394,0xccc9b5);
                    for(int k=0;k<4;k++)rect(m,u-.072,.552,z-.533-.065*k,.54,.027,steel);
                }
            }
            if(!resort && !deco)
                box(u,.116,z-h*.5-.09,w+.42,.346,.111,bone);
            if(resort && level<4 && i<10){
                // Furnished terraces, with slatted chairs and an occasional towel.
                if(style%4==2 || (level==0 && j==1)){
                    box(u,.69,sill+.819,.503,.452,.065,wood);
                    box(u,.69,sill+.464,.065,.079,.681,steel);
                    for(int k:{-1,1}){
                        double c=u+k*.672;
                        box(c,.633,sill+.585,.515,.53,.111,bone);
                        for(int sign:{-1,1}){
                            double a=c+sign*.211;
                            box(a,.421,sill+.687,.044,.047,1.118,wood);
                            box(a,.851,sill+.344,.045,.044,.46,steel);
                        }
                        for(int t=0;t<4;t++)
                            rect(m,c,.46,sill+.768+.131*t,.459,.094,0x985b39);
                    }
                    box(u+.057,.69,sill+.934,.107,.107,.173,0xf0dfcc);
                }else if(style%4==1){
                    fern(u+.547,.667,sill+.104,1.127,style);
                }
                if((style+level)%7==1){
                    rect(m,u-.632,1.309,sill+.687,.789,.673,bone);
                    for(int t=0;t<4;t++)rect(m,u-.632,1.321,sill+.429+.163*t,.797,.077,seed%2?0x308289:0xcb644c);
                    box(u-.632,1.271,sill+1.018,.791,.116,.034,bone);
                }
                if(style%2){
                    box(u+1.432,.145,sill+2.176,.167,.178,.469,steel);
                    glow.box(p(u+1.432,.213,sill+2.17),.124,.099,.291,0xdba673);
                }
            }
            if(resort && level<3 && (style==4 || style==9 || style==13)){
                // A half-drawn canvas blind casts a real shadow.
                double drop=.717+.292*std::sin(style*7.);
                V left=p(u-w*.47,.154,sill+floor-.091),right=left+axis*(.94*w);
                V tilt=forward*1.081-V(0,0,drop);
                m.quad(left,right,right+tilt,left+tilt,seed%2?bone:0xc8a67b);
                rect(m,u,1.239,sill+floor-drop-.17,w*.94,.167,accent);
                for(int dir:{-1,1}){
                    V end=dir<0?left:right;
                    m.pole(end-V(0,0,drop+.493),end+tilt,.021,steel,4);
                }
            }
            if(resort && style%3==0){
                // A few draping vines spill out over a concrete planter.
                box(u,1.275,sill+.78,1.61,.38,.36,0xa27c64);
                for(int k=-7;k<=7;k++){
                    double c=u+.1*k, tip=sill+.78-.347*std::sin(2.6*k+style);
                    m.tri(p(c-.105,1.488,sill+1.114),p(c+.116,1.481,sill+1.01),
                          p(c-.083,1.583,tip),k%2?0x44583a:0x6f8740);
                    if(level<3){
                        double dx=.097*std::sin(k*2.44);
                        V top=p(c+dx,1.378+dx,sill+1.296+.155*std::cos(k*1.8));
                        m.tri(p(c-.137,1.375,sill+.91),top,p(c+.11,1.418,sill+.988),k%2?0x667637:0x465b32);
                        if(k%3==0)m.tri(top,top+V(.051,0,.082),top+V(.112,.038,.02),0xef6749);
                    }
                }
            }
        }
        if(resort){
            // Patterned aluminium privacy screens divide pairs of terraces.
            // Diamond cut-outs are open geometry with a second edge at depth.
            const double xScreen=(seed%2?1.:-1.)*pitch;
            for(int j=0;j<6;j++){
                const double low=sill+.114+j*.484;
                for(int k=0;k<2;k++){
                    double v=.427+.493*k;
                    V c=p(xScreen,v,low+.241);
                    V offset=axis*.062;
                    V corners[]={forward*(-.247),V(0,0,.242),forward*.247,V(0,0,-.242)};
                    for(int b=0;b<4;b++){
                        V a=corners[b],q=corners[(b+1)%4];
                        m.tri(c+a,c+a+q,c+q,(j+k)%2?bone:0xceb99f);
                        m.quad(c+a,c+q,c+q+offset,c+a+offset,0x977962);
                    }
                }
            }
            if(level%3==1){
                // Bolt-on louvred brise-soleil across a single corner unit.
                double c=(seed%2?-1.:1.)*pitch*1.445;
                for(int j=-3;j<=3;j++){
                    V a=p(c+.238*j,1.264,sill+.997);
                    V b=a+forward*.196+axis*.133,up(0,0,floor-1.115);
                    m.quad(a,b,b+up,a+up,j%2?wood:0x906447);
                    m.quad(b,b+axis*.042,b+axis*.042+up,b+up,0xdba476);
                }
            }
        }
        if(lot.style==Loft){
            // An offset fire escape climbs only one pair of windows.
            const double center=edge-3.46;
            box(center,.651,sill+.234,5.47,1.328,.11,steel);
            for(int k=0;k<14;k++)
                rect(m,center-2.65+k*.406,1.311,sill+.703,.039,.954,steel);
            for(double dz:{.51,1.15})rect(m,center,1.326,sill+dz,5.39,.057,steel);
            for(int sign:{-1,1}){
                const double c=center+(level%2?1.876:-1.876)+sign*.297;
                rect(m,c,1.39,z+.26,.062,floor,steel);
                if(sign==1)for(int k=0;k<8;k++)rect(m,c-.297,1.405,sill+.31+k*.399,.61,.055,steel);
            }
        }
    }
    if(deco){
        // A narrow stepped crown and alternating bands wrap the central spine.
        ledge(height+.102,span-.03,1.126,.29,bone,accent);
        box(0,-.55,height+.52,6.,1.84,1.21,paint);
        box(0,-.61,height+1.17,3.97,1.89,.53,bone);
        box(0,.287,(height+base)*.5+.65,2.226,1.488,height-base+1.268,accent);
        for(int k=-2;k<=2;k++){
            const double h=height-base+2.49-.45*std::abs(k);
            box(.392*k,.991,base+h*.5,.235,.37,h,bone);
            rect(glow,.392*k,1.19,base+h*.5+.42,.047,h-.946,tube);
        }
    }else if(shop){
        box(0,.066,height+.025,span,.73,.33,bone);
        box(0,.071,height+.216,span,.792,.081,accent);
        for(int k=-5;k<=5;k++)box(k*span/12.,.093,height-.242,.212,.481,.33,bone);
        if(seed%2==0){
            const double z=height+1.49;
            for(int k:{-1,1}){
                m.pole(p(k*2.46,-.78,z+.84),p(k*2.46,-2.1,height),.067,steel,5);
                box(k*2.46,-.78,z-.32,.108,.14,2.42,steel);
            }
            box(0,-.67,z,8.01,.188,1.749,steel);
            rect(m,0,-.56,z,7.86,1.63,bone);
            rect(m,0,-.55,z,7.72,1.51,accent);
            word(glow,0,-.53,z,.979,tube);
        }
    }else{
        box(0,.054,height,span,resort?3.04:1.07,.317,bone);
        if(resort)box(0,-6.1,height+1.277,span*.78,7.98,2.73,accent);
        if(!resort){
            for(int j=0;j<5;j++)
                box((j-2)*((span-.64)*.25),.048,(height+base)*.5,.221,.33,height-base,0xa57a65);
        }
    }
    // Party walls are only visible above their neighbour or along the passage.
    for(int sideSign:{-1,1}){
        int neighbor=i+sideSign*(row?-1:1);
        const bool passage=(i==5&&neighbor==6)||(i==6&&neighbor==5);
        const int start=(neighbor<0 || neighbor>=12 || passage)?0:lots[neighbor].levels;
        int visible=lot.levels-start;
        if(visible<=0)continue;
        auto wall=[&](Mesh& mesh,double off,double u,double z,double w,double h,RGB col){
            const V c=p(sideSign*(edge+off),-7.5-sideSign*u,z);
            const V halfWidth=forward*(-.5*sideSign*w), halfHeight(0,0,.5*h);
            mesh.quad(c-halfWidth-halfHeight,c-halfWidth+halfHeight,
                      c+halfWidth+halfHeight,c+halfWidth-halfHeight,col);
        };
        if(passage){
            wall(m,.01,0,1.94,14.91,3.746,paint);
            wall(m,.017,0,.39,14.91,.57,accent);
            for(int k=-2;k<=2;k++){
                const double u=k*2.77;
                wall(m,.027,u,1.52,1.96,2.62,steel);
                wall(panes,.038,u,1.56,1.77,2.31,0x405861);
                wall(m,.056,u,1.56,.069,2.35,steel);
                wall(glow,.062,u,3.036,1.03,.111,tube);
            }
        }
        if(resort && i==5 && visible>=4 && sideSign<0){
            // A painted seabird rises over a striped estuary. All shapes scale
            // with the available wall, including the tall walk-through elevation.
            const double mid=height-visible*floor*.5;
            const double scale=std::min(1.,visible*floor/13.);
            auto paintPatch=[&](double depth,double a,double b,double w,double h,RGB ink){
                wall(m,depth,a*scale,mid+b*scale,w*scale,h*scale,ink);
            };
            paintPatch(.006,0,0,12.72,12.73,0x255666);
            paintPatch(.011,0,0,12.11,12.19,0xc4cec0);
            auto point=[&](double horizontal,double vertical,double off){
                return p(-edge-off,-7.5+horizontal*scale,mid+vertical*scale);
            };
            for(int k=0;k<40;k++){
                auto rim=[&](int n){
                    return point(-1.06+4.49*std::cos(n*pi/20.),.84+4.49*std::sin(n*pi/20.),.017);
                };
                m.tri(point(-1.06,.84,.017),rim(k+1),rim(k),0xe06b46);
            }
            const RGB sea[]={0x6d9e93,0x44777d,0x285768,0x193b51};
            for(int k=0;k<4;k++){
                const double z=-1.38-k*1.312;
                for(int j=0;j<16;j++){
                    double a=-6.055+j*12.11/16.,b=a+12.11/16.;
                    auto wave=[&](double u){return point(u,z+.395*std::cos(u*1.18+k*.93),.021+.005*k);};
                    m.quad(point(a,-6.09,.021+.005*k),wave(a),wave(b),point(b,-6.09,.021+.005*k),sea[k]);
                }
            }
            for(int k=0;k<4;k++)paintPatch(.046,-1.09,.38-k*.395,5.884-k*.616,.082,0xffcf8f);
            auto bird=[&](double a,double h,double size){
                for(int sign:{-1,1}){
                    auto wing=[&](double u,double z){return point(a+u*size*sign,h+z*size,.051);};
                    auto face=[&](V va,V vb,V vc){m.tri(va,sign>0?vb:vc,sign>0?vc:vb,bone);};
                    face(wing(0,0),wing(0,.24),wing(.8,.49));
                    face(wing(0,0),wing(.8,.49),wing(.59,.23));
                    face(wing(.59,.23),wing(.8,.49),wing(1.76,.32));
                }
            };
            bird(1.519,.266,2.18);
            bird(-2.41,2.14,1.24);
            bird(-.263,3.28,.724);
        }else{
            for(int level=start;level<lot.levels;level++){
                double z=base+floor*(level+.5);
                wall(m,.009,0,z-1.27,14.95,.131,accent);
                for(int b=-2;b<=2;b++){
                    const double u=2.79*b;
                    wall(m,.017,u,z,1.819,1.955,steel);
                    wall(panes,.023,u,z,1.624,1.789,windowColors[(b+2+seed+level)%5]);
                    wall(m,.036,u,z,.072,1.792,steel);
                    wall(m,.042,u,z+.445,1.636,.058,steel);
                    wall(m,.051,u,z-.972,2.05,.148,bone);
                }
            }
        }
    }
    // Rooftop mechanical plant, service riser and a few radio masts.
    const double roof=height+(resort?2.64:0.);
    box(-1.22,-3.81,roof+.73,3.31,2.76,1.5,0x857f74);
    box(-1.22,-3.81,roof+1.5,3.47,2.94,.154,0xb0aa9f);
    for(int k=0;k<6;k++)rect(m,-1.22,-2.407,roof+.34+k*.143,2.792,.077,steel);
    m.pole(p(edge-.22,.158,.13),p(edge-.22,.158,height),.073,0x887f72,6);
    if(shop || lot.style==Loft){
        // Wind cowls over a pair of roof vents, stack caps and a copper downpipe.
        for(int k=0;k<2;k++){
            double a=edge-1.133-.639*k;
            m.pole(p(a,-1.296,roof),p(a,-1.296,roof+1.179-.255*k),.164,0x887f72,7);
            m.pole(p(a,-1.296,roof+1.159-.255*k),p(a,-1.296,roof+1.274-.255*k),.225,0xb0aa9f,7);
        }
        for(int k=1;k<height;k+=2)box(edge-.22,.172,k,.268,.178,.061,steel);
        if(!lot.blade){
            box(-edge+.281,.304,1.624,.467,.246,.687,0x857f74);
            rect(m,-edge+.281,.436,1.645,.362,.523,steel);
            rect(m,-edge+.281,.445,1.647,.317,.445,0xb0aa9f);
            for(int k=0;k<5;k++)rect(m,-edge+.281,.453,1.577-.027*k,.213,.014,steel);
        }
    }
    // Sea-facing roof terrace. A light pergola and varied foliage break up
    // the mechanical silhouette on the approach from each ferry hall.
    if(resort || lot.style==Loft){
        const double h=height+(resort?.17:0.);
        double a=-(edge-1.88),baseV=resort?-.392:-.637;
        box(a,baseV,h+.213,3.18,.795,.446,0x92705a);
        for(int n=0;n<5;n++){
            double c=a+(n-2)*.533;
            V root=p(c,baseV,h+.423);
            for(int k=0;k<13;k++){
                double theta=k*2.4+n;
                V radial=axis*std::cos(theta)+forward*std::sin(theta);
                V cross=V(0,0,1).cross(radial);
                V tip=root+radial*(.309+.172*std::cos(k*5.1))+V(0,0,.74+.389*std::cos(k+n));
                V fold=(tip+root)*.5+V(0,0,.162);
                V aLeaf=fold+cross*.166,bLeaf=fold-cross*.153;
                m.tri(root,aLeaf,fold,k%2?0x416047:0x234942);
                m.tri(aLeaf,tip,fold,k%2?0x416047:0x234942);
                m.tri(root,fold,bLeaf,k%2?0x8d914b:0x47714f);
                m.tri(fold,tip,bLeaf,k%2?0x8d914b:0x47714f);
            }
        }
        if(resort){
            for(int k:{-1,1}){
                box(k*(edge-1.42),-.748,h+1.194,.149,.136,2.41,steel);
                box(k*(edge-1.42),-1.388,h+2.44,.147,2.513,.183,accent);
            }
            for(int j=0;j<7;j++)
                box(0,-.211-j*.332,h+2.572,span-1.821,.198,.129,j%2?bone:0xa68669);
        }
    }
    if(seed%3==0){
        m.pole(p(1.43,-2.62,roof),p(1.43,-2.62,roof+4.51),.05,steel,4);
        for(int k=0;k<3;k++)box(1.43,-2.62,roof+3.47+k*.34,1.77-.32*k,.053,.054,steel);
    }
}
} // namespace port_arch

inline void frontages(Mesh& m,Mesh& glow,Mesh& panes,Mesh* roomGlass=nullptr){
    using namespace port_arch;
    const Lot lots[2][12]={
        {
            {"CITRA",Shop,1,0xe1ab72,0xaf4030,0xffde90,false},
            {"AZURE",Deco,4,0x96c8bc,0x23566b,0xff9196,true},
            {"FORM",Resort,6,0xc7c6b8,0x855b43,0xb0eaf8,false},
            {"TACKLE",Shop,1,0xc0d2c8,0x295463,0xffbb71,true},
            {"LUNA",Deco,2,0xf8c4a9,0x9d4339,0xffdf89,true},
            {"DUNE",Resort,8,0xd0c0a5,0x425863,0xffca96,false},
            {"PIER",Shop,1,0xeec497,0x993736,0xffe89a,false},
            {"COVE",Deco,3,0xe6c499,0x235e60,0x68f7c9,true},
            {"PALM",Loft,3,0xb57f64,0x31565c,0xffbd88,false},
            {"ATLAS",Resort,5,0xd8d0c8,0x8a6048,0xbce0ff,false},
            {"WAVE",Deco,4,0xbfcbb8,0x355576,0xfca3ae,true},
            {"SALT",Shop,1,0xc9c3b6,0x1e6a6a,0x9ceada,false}
        },{
            {"YARD",Loft,3,0xb7785b,0x7f4942,0xffc08b,false},
            {"RADIO",Deco,4,0xc3c8b6,0x345455,0xff7578,true},
            {"DELI",Shop,1,0xdeaf84,0x5a754f,0xffdfa6,false},
            {"REEF",Resort,6,0xe3dad3,0x356568,0x76ebf3,false},
            {"SOLO",Loft,2,0x936458,0x2c4c51,0xffe689,true},
            {"VISTA",Deco,3,0xe2cb99,0x9a5742,0xffad82,true},
            {"BUNS",Shop,1,0xbfd2cc,0x993e34,0xffd681,false},
            {"OAK",Loft,3,0xbd8b6f,0x513333,0xffad72,false},
            {"NORTH",Resort,7,0x9eafbc,0x77685e,0xffdbbb,true},
            {"BAIT",Shop,1,0xf3b07b,0x266061,0x76ffe1,false},
            {"OPAL",Deco,5,0xdeada0,0x7b3f4a,0xffd79a,true},
            {"SURF",Shop,2,0x95b8ae,0x99453a,0xffbd77,false}
        }
    };
    for(int row=0;row<2;row++){
        m.box({60.,row?-90.428:-9.572,.017},176.4,.872,.201,0xbac0ba);
        for(int i=0;i<12;i++)block(m,glow,panes,row,i,lots[row],roomGlass);
    }
    m.box({62.55,-50,.013},5.25,80,.201,0x978e7e);
}
} // namespace bw
