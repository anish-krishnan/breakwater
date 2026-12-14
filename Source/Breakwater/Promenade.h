#pragma once
#include "Street.h"

namespace bw::promenade {
// Round over the front edges of each board. The exposed grain fades
// towards the ends, where rain collects around the countersunk screws.
inline void bench(Mesh& m,double x,int index){
    V u(1,0,0),v(0,1,0),up(0,0,1);
    auto board=[&](V center,V a,V b,RGB wood,int k){
        V ring[]={a+b*.55,a*.83+b,a*(-.83)+b,b*.55-a,a*(-1)-b,a-b};
        for(int i=0;i<6;i++){
            V low=center+ring[i],high=center+ring[(i+1)%6];
            m.quad(low-u*1.115,high-u*1.115,high+u*1.115,low+u*1.115,wood);
            for(int sign:{-1,1}){
                V offset=u*(sign*1.115);
                if(sign<0)m.tri(center+offset,high+offset,low+offset,0x663f32);
                else m.tri(center+offset,low+offset,high+offset,0x663f32);
            }
        }
        for(int sign:{-1,1}){
            V head=center+b+u*(.85*sign);
            m.pole(head,head+b.unit()*.003,.014,0x5f9e917d,6);
            for(int j=-1;j<=1;++j){
                V tip=center+u*(1.115*sign)+b+b.unit()*.0015+a*(.47*j);
                V end=tip-u*(sign*(.157+.083*std::cos(index*2+k*4+j)));
                m.tri(tip-a*(sign*.12),tip+a*(sign*.12),end,0xb38d67);
                m.data.back().rgb=wood;
            }
        }
    };
    for(int k=0;k<4;k++){
        board({x,8.35+.14*k,.676},v*.0575,up*.026,(k+index)%3?0x80523a:0x976447,k);
        board({x,8.825,.755+.108*k},up*.0425,v*(-.0385),0x976447,k+4);
    }
    for(int sign:{-1,1}){
        V root(x+sign*.85,8.36,.702);
        V elbow=root+V(0,0,.216);
        m.pole(root,elbow,.026,dark,7);
        m.pole(elbow,elbow+v*.45,.029,dark,7);
        m.box(elbow+v*.21+up*.022,.087,.384,.037,0x976447);
    }
}

// Fit the marina's existing life rings to stand-off mounts behind the rail.
// A reflective border and an inset first-aid cross read from the road.
inline void rescueStation(Mesh& m,double x){
    constexpr RGB paint=0x67336562, edge=0x94dfd2b4, zinc=0x666c7877;
    V p(x,9.368,1.07),up(0,0,1),out(0,-1,0),u(1,0,0);
    for(int k:{-1,1}){
        V foot=p+u*(.352*k);
        m.box(foot-up*.234,.073,.087,1.383,zinc);
        for(double z:{.44,1.06})
            m.box({foot.x,9.30,z},.116,.134,.098,paint);
    }
    auto corner=[&](int j,double r,double depth){
        const double a=j*pi/16.;
        return p+out*depth+(u*std::cos(a)+up*std::sin(a))*r;
    };
    for(int j=0;j<32;++j){
        const RGB tint=j==19 || j==21 || j==27?0x976645:paint;
        m.tri(p+out*.048,corner(j,.458,.048),corner(j+1,.458,.048),paint);
        m.quad(corner(j,.458,.048),corner(j,.491,.041),corner(j+1,.491,.041),corner(j+1,.458,.048),edge);
        m.quad(corner(j,.491,.041),corner(j,.508,.028),corner(j+1,.508,.028),corner(j+1,.491,.041),tint);
        m.quad(corner(j,.508,.028),corner(j,.508,-.034),corner(j+1,.508,-.034),corner(j+1,.508,.028),tint);
        m.tri(p-out*.034,corner(j+1,.508,-.034),corner(j,.508,-.034),paint);
    }
    m.box(p+up*.531,.405,.074,.43,paint);
    m.box(p+up*.593+out*.041,.289,.015,.289,0x4cab3926);
    for(int k:{0,1})m.box(p+up*.593+out*(.051+.006*k),k?.214:.071,.006,k?.071:.214,edge);
    for(int k:{-1,1}){
        V bolt=p+up*.68+u*(k*.171);
        m.pole(bolt+out*.036,bolt+out*.056,.014,zinc,6);
        // Rust wash below the fasteners, kept on the painted backing.
        m.tri(bolt+out*.039-u*.011,bolt+out*.039-up*(k<0?.13:.069),bolt+out*.039+u*.011,0x956343);
        m.data[m.data.size()-2].rgb=paint;
    }
}

// A soft canvas holdall. Twin webbing straps continue up from the side
// gussets to the handles. The crowned top has a recessed brass zipper.
inline void holdall(Mesh& m,V base,double yaw,RGB cloth){
    const V up(0,0,1),u(std::cos(yaw),std::sin(yaw)),v(-u.y,u.x,0);
    constexpr RGB leather=0x80503329,brass=0x57b59358;
    constexpr double profile[][3]={{.234,.103,0},{.271,.14,.061},{.256,.141,.203},
        {.209,.098,.284},{.177,.026,.307}};
    auto ring=[&](int i,int j){
        const auto& dims=profile[j];
        double t=pi*i/8.;
        auto curve=[](double f){return std::copysign(std::sqrt(std::abs(f)),f);};
        return base+u*(curve(std::cos(t))*dims[0])+v*(curve(std::sin(t))*dims[1])+
            up*(dims[2]+.002*j*std::sin(t*3.));
    };
    for(int i=0;i<16;i++){
        for(int j=0;j<4;j++)
            m.quad(ring(i,j),ring(i+1,j),ring(i+1,j+1),ring(i,j+1),j?cloth:leather);
        m.tri(base+up*.303,ring(i,4),ring(i+1,4),leather);
    }
    m.box(base+up*.314,.351,.019,.012,brass,yaw);
    m.box(base+up*.32-u*.147,.05,.024,.017,brass,yaw);
    for(int side:{-1,1}){
        auto handle=[&](int i){
            double a=i*pi/10.;
            return base+up*(.29+.122*std::sin(a))+u*(.131*std::cos(a))+v*(side*(.087-.026*std::sin(a)));
        };
        for(int sign:{-1,1}){
            V a=base+u*(sign*.131)+v*(side*.14)+up*.052;
            V b=a+up*.151+v*(side*.003),c=handle(sign>0?0:10);
            V edge=u*(-side*.02);
            m.quad(a-edge,a+edge,b+edge,b-edge,leather);
            m.quad(b-edge,b+edge,c+edge,c-edge,leather);
            m.pole(b+v*(side*.001),b+v*(side*.006),.009,brass,6);
        }
        for(int i=0;i<10;i++)m.pole(handle(i),handle(i+1),.014,leather,5);
    }
}

// A folded local paper over two seat slats and a lidded takeaway cup.
inline void paper(Mesh& m,V base,double yaw){
    const V up(0,0,1),u(std::cos(yaw),std::sin(yaw)),v(-u.y,u.x,0);
    constexpr RGB stock=0xd9d1bb,ink=0x414449;
    m.box(base+up*.007,.376,.292,.014,stock,yaw);
    auto print=[&](double x,double y,double w,double h,RGB tint){
        V p=base+u*x+v*y+up*.016;
        V a=u*(w*.5),b=v*(h*.5);
        m.quad(p-a-b,p+a-b,p+a+b,p-a+b,tint);
    };
    print(0,.094,.351,.042,0x29475b);
    print(0,.057,.35,.006,0x984737);
    print(-.102,-.04,.134,.157,0x728a8b);
    for(int column=0;column<2;column++)
        for(int j=0;j<10;j++)
            print(.025+column*.099,.037-.017*j,j==9?.051:.084,.006,ink);
    V cup=base+u*.309-v*.019;
    auto point=[&](int i,double r,double h){
        double a=i*pi/6;
        return cup+u*(r*std::cos(a))+v*(r*std::sin(a))+up*h;
    };
    for(int i=0;i<12;i++){
        m.quad(point(i,.036,0),point(i+1,.036,0),point(i+1,.05,.132),point(i,.05,.132),stock);
        m.quad(point(i,.041,.033),point(i+1,.041,.033),point(i+1,.048,.094),point(i,.048,.094),0x97442c);
    }
    m.pole(cup+up*.132,cup+up*.143,.055,ink,12);
    m.pole(cup+up*.143,cup+up*.154,.049,ink,12);
}

inline void fittings(Mesh& m){
    for(double x:{9.,52.,84.,111.})rescueStation(m,x);
    holdall(m,{11.55,8.539,.702},.156,0x31645d);
    holdall(m,{78.45,8.541,.702},-.198,0xb26a3b);
    paper(m,{34.19,8.54,.702},-.12);
    paper(m,{121.46,8.53,.702},.086);
}
} // namespace bw::promenade
