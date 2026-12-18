// Twin destination rolls. The left panel carries route and street.
// The right panel is a separate roll, not a typographic divider.
// James L. Bures' 2010 photo of 1059 shows the two-line Wharf blind.
// https://barp.ca/bus/usa/muni/f-line/muni_f1059-1.jpg
// The restored 1040 wears a roof number and a deep split visor.
// https://commons.wikimedia.org/wiki/File:Muni_1040_at_Jefferson_and_Powell,_April_2012.jpg
namespace type=wharf::print;
const V board(6.916,0,2.496),inlineAxis(0,-1,0);
craft::shell(solid,board,across,vertical,1.813,.356,.102,
             {{-.447,0,boston?bone:roof},{-.073,0,boston?nickelled:roof},
              {-.028,.004,boston?bright:sill},{-.019,.013,iron},{.005,.018,rubber},
              {.008,.028,iron},{-.015,.035,sill},{-.026,.043,0x242525}},3,false);
// Aligned worn velvet seals, lower roller lip and brass screws.
solid.box(board+V(-.012,.024,0),.022,.021,.263,0x1a1918);
solid.box(board+V(-.006,.033,0),.011,.004,.213,sill);
for(int k:{-1,1}){
    solid.box(board+vertical*(k*.145),.012,1.528,.009,k>0?0x23221e:0x65655c);
    for(int j:{-1,1}){
        auto screw=board+V(-.011,.849*k,j*.099);
        craft::nut(solid,screw,ahead,.012,trim,5);
    }
}
if(signs){
    // The blinds roll apart independently. Give the cloth a slight bow
    // and an uneven edge fade beneath the mask at the top and bottom.
    auto roll=[&](std::string_view label,double x,double z,double w,double h,type::Face cut){
        constexpr double space=.071;
        const double width=w/type::measure(label,cut,space);
        const auto first=signs->data.size();
        type::run(*signs,board+inlineAxis*x+vertical*z,inlineAxis*width,label,
                  200.,1.,0xbac4c1b2,cut,space,vertical*h);
        for(size_t k=first;k<signs->data.size();k++){
            auto& v=signs->data[k];
            const double rise=v.pos.z-board.z;
            const double age=.927-.52*std::abs(rise)+.036*std::sin(5.*v.pos.y);
            v.rgb=(0xba000000u|flora::tint(rise<0?0xbeb8a6:0xd7d6cc,age));
            v.pos.x-=.008+.633*rise*rise;
        }
    };
    roll("F",-.769,-.001,.103,.172,type::Grotesk);
    roll("MARKET",-.389,-.001,.569,.157,type::Gothic);
    if(boston){
        roll("FISHERMAN'S",.417,.05,.691,.083,type::Grotesk);
        roll("WHARF",.417,-.058,.401,.088,type::Grotesk);
    }else roll("CASTRO",.418,.007,.623,.157,type::Gothic);
}else word(glow,board,inlineAxis,boston?"F MARKET   WHARF":"F MARKET   CASTRO",.116,bone);

// Fit numerals to the car body rather than floating type in front of
// an elliptical cap. Interpolate the radius at the printed height.
auto skinAt=[&](int s,double y,double z){
    int low=0;
    while(low<13 && rings[low+1].z<z)++low;
    auto a=rings[low],b=rings[low+1];
    const double v=limit((z-a.z)/(b.z-a.z),0.,1.);
    const double w=a.w*(1.-v)+b.w*v;
    const double length=s>0?(a.nose*(1.-v)+b.nose*v):(a.tail*(1.-v)+b.tail*v);
    return s*(end+length*std::sqrt(std::max(0.,1.-y*y/(w*w))));
};
auto fleetId=[&](int s,double z,double w,double h,RGB color){
    const V pos(0,0,z),axis=inlineAxis*s;
    if(!signs){
        number({skinAt(s,0,z)+s*.007,0,z},axis,h,color);
        return;
    }
    const auto start=signs->data.size();
    const std::string_view label=boston && z<1.?"10 59":boston?"1059":"1040";
    constexpr double tracking=.035;
    const auto font=boston?type::Roman:type::Book;
    type::run(*signs,pos,axis*(w/type::measure(label,font,tracking)),label,
              200.,1.,color|0x08000000u,font,tracking,vertical*h);
    for(size_t k=start;k<signs->data.size();k++){
        V& p=signs->data[k].pos;
        p.x=skinAt(s,p.y,p.z)+s*.007;
        const auto slope=skinAt(s,p.y,p.z+.004)-skinAt(s,p.y,p.z-.004);
        signs->data[k].n=craft::normal({double(s),p.y*.32,-s*slope/.008});
    }
};
if(boston)fleetId(1,.795,.396,.102,backing);
else fleetId(1,2.808,.558,.117,bone);
fleetId(-1,2.462,.458,.113,boston?backing:bone);
if(boston)fleetId(-1,.794,.379,.086,backing);

// Project the visor around the forehead of the taller cab windows,
// with a shallow crease over the centre pillar. Darken the underside.
auto hood=[&](int step,bool lip){
    const double theta=step*pi/24.;
    const V at=cap(rings[6],1,theta);
    const double extent=std::cos(theta);
    const double notch=step==0?.067:.013;
    return at+V(lip?extent*.174:-.019,at.y*(lip?.041:.0),lip?-.008-notch:.016);
};
for(int i=-10;i<10;i++){
    const V a=hood(i,false),b=hood(i,true),c=hood(i+1,true),d=hood(i+1,false);
    solid.quad(a,b,c,d,sash);
    solid.quad(b,a,d,c,0x302e27);
    craft::turn(solid,b,c-b,5,{{0,.012,sash},{std::sqrt(craft::dot(c-b,c-b)),.012}});
    if(i%2==0)craft::nut(solid,a+ahead*.02,ahead,.009,sill,4);
}
