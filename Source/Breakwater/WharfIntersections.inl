// Signal hardware and controls share axes. Axis 0 faces traffic moving
// east or west. Axis 1 faces north or south. Twelve lenses per junction
// share each common phase, excluding the opposing direction.
Mesh signalGlow[2][3];
void crossingHead(double x,double y,double yaw,int axis,const char* name,const char* block,int handSide){
    auto b=elevation(x,y,yaw);
    constexpr RGB metal=0x50323533,interior=0x161c1d,gold=0xd7961b,white=0xf0e9d8;
    // Galvanized clamps, perforated backplate and the individual hoods.
    for(double z:{3.513,4.417}){
        b.box(0,.271,z,.108,.487,.083,metal);
        b.box(0,.031,z,.201,.179,.077,zinc);
    }
    b.box(0,.514,3.965,.609,.077,1.416,interior);
    // Back of the housing is often nearer the camera than the lens.
    // Cast channels, hinged rear cover, lettering and fasteners.
    b.box(0,.461,3.965,.489,.041,1.248,0x3e4849);
    for(int sign:{-1,1}){
        b.box(.21*sign,.436,3.965,.022,.031,1.236,metal);
        for(double height:{3.458,4.465}){
            hardware.pole(b.pos(.209*sign,.44,height),b.pos(.209*sign,.405,height),.015,zinc,6);
        }
    }
    for(int k=-1;k<=1;++k){
        b.box(0,.429,3.965+.355*k,.359,.039,.317,0x293337);
        for(int i=0;i<3;i++)b.box(0,.404,3.918+.355*k+.034*i,.227,.016,.013,metal);
    }
    b.box(0,.644,3.965,.384,.202,1.139,gold);
    b.box(0,.765,3.965,.326,.051,1.085,metal);
    for(int j=0;j<=2;j++){
        double z=4.318-.355*j;
        craft::turn(fittings,b.pos(0,0,z),b.face,16,{{.788,.153,metal},{.82,.157,metal},
            {.843,.152,interior},{.847,.136,interior},{.834,.129,0x601c2224},{.841,0}});
        const RGB emissive[]={0xff2207,0xff9904,0x24e594};
        craft::turn(signalGlow[axis][j],b.pos(0,0,z),b.face,16,{{.842,.129,emissive[j]},{.852,.084,emissive[j]},{.857,0}});
        for(int k=0;k<8;k++){
            auto visor=[&](int segment,double v){
                const double a=segment*pi/8.;
                return b.pos(.159*std::cos(a),v,z+.159*std::sin(a));
            };
            hardware.quad(visor(k,.797),visor(k,.993),visor(k+1,.993),visor(k+1,.797),interior);
        }
    }
    const double u=handSide*.491;
    b.box(u*.5,.033,2.345,.568,.078,.078,metal);
    b.box(u,.078,2.631,.613,.236,.618,gold);
    b.box(u,-.048,2.631,.519,.037,.519,0xc7851a);
    for(int i=-3;i<4;i++)b.box(u,-.074,2.63+.044*i,.301,.022,.016,0x996717);
    for(int s:{-1,1})for(int t:{-1,1}){
        V q=b.pos(u+s*.227,-.052,2.631+t*.227);
        hardware.pole(q,q-b.face*.031,.016,zinc,6);
    }
    b.box(u,.227,2.631,.566,.099,.578,interior);
    b.box(u,.364,2.923,.607,.415,.049,interior);
    // Pedestrian hand and walk silhouettes are small meshes. They ride
    // the same cached visibility switches as the vehicle lamps.
    auto icon=[&](int phase,double dx,double dz,double w,double h,double rotation=0.){
        const RGB col=phase==wharfSignals::Go?0xdde8dc:0xff5614;
        auto p=[&](int su,int sv){
            const double du=su*w*.5,dv=sv*h*.5;
            return b.pos(u+dx+du*std::cos(rotation)-dv*std::sin(rotation),.283,
                         2.637+dz+dv*std::cos(rotation)+du*std::sin(rotation));
        };
        signalGlow[axis][phase].quad(p(-1,-1),p(-1,1),p(1,1),p(1,-1),col);
    };
    for(int phase:{0,1}){
        icon(phase,0,-.04,.176,.156);
        icon(phase,-.097,-.012,.055,.129,.43);
        icon(phase,.018,-.137,.12,.063);
        for(int k=-2;k<2;k++)icon(phase,k*.044+.022,.087,.033,.151-.018*std::abs(k));
    }
    icon(2,.044,.148,.079,.078);
    icon(2,0,.037,.079,.139,-.31);
    icon(2,.062,.031,.152,.041,-.68);
    icon(2,-.071,.046,.125,.041,.51);
    icon(2,-.073,-.102,.049,.177,-.69);
    icon(2,.031,-.102,.052,.181,.55);
    // San Francisco white street blades with block number at the end.
    const double sign=handSide*1.006;
    const double z=axis?5.127:4.779;
    b.box(sign,.009,z,1.817,.076,.347,metal);
    auto rear=elevation(x,y,yaw+pi);
    auto enamel=[&](const Elevation& panel,double u){
        constexpr RGB black=0x171b1b;
        panel.rect(solid,u,.051,z,1.779,.314,white);
        print::text(printLayer,panel.pos(u-.147,.063,z),panel.axis,name,1.325,.209,black,false,print::Grotesk,.064);
        print::text(printLayer,panel.pos(u+.671,.063,z+.075),panel.axis,"ST",.234,.091,black,false,print::Grotesk,.072);
        print::text(printLayer,panel.pos(u+.671,.063,z-.059),panel.axis,block,.284,.097,black,false,print::Grotesk,.001);
        for(int k:{-1,1}){
            panel.rect(solid,u,.057,z+.144*k,1.742,.008,0x999990);
            for(int m:{-1,1}){
                double px=u+.847*k,h=z+.099*m;
                hardware.pole(panel.pos(px,.045,h),panel.pos(px,.067,h),.012,0x52757c7d,6);
            }
        }
    };
    enamel(rear,-sign);
    enamel(b,sign);
}
// The strip and bevel remain geometric. The small flat-topped domes have
// a tangent-space relief, 60-62 mm pitch and about 26 mm base diameter.
void warningPanel(const Elevation& b,double u,double d,double w,double h,double base=.14){
    const V up(0,0,1);
    V o=b.pos(u,d,base);
    craft::shell(fittings,o,b.axis,b.face,w,h,.023,{{-.004,.003,0x926b552d},
        {.009,0,0x8cb08631},{.014,.009,0x8dbf942f}},2,false,true);
    const int nx=int((w-.039)/.06+.5),ny=int((h-.039)/.06+.5);
    const RGB tint=((b.yaw>.3?1u:0u)<<24)|0xd69f26;
    auto corner=[&](int x,int y){
        return Vertex{b.pos(u+(x-.5)*(w-.039),d+(y-.5)*(h-.039),base+.0154),up,tint,RGB(x*nx*256+y*ny)};
    };
    auto a=corner(0,0),q=corner(1,0),c=corner(1,1),f=corner(0,1);
    warning.data.insert(warning.data.end(),{a,q,c,a,c,f});
    for(int i:{-1,1})for(int j:{-1,1}){
        const V p=b.pos(u+i*(w*.5-.048),d+j*(h*.5-.048),base+.015);
        craft::turn(fittings,p,up,6,{{0,.012,0x765d4f38},{.002,.009,0x59b5aa90},{.002,0}});
    }
}
void tactile(double x,double y,double yaw){
    const auto b=elevation(x,y,yaw);
    for(int sign:{-1,1})warningPanel(b,.397*sign,0,.782,.705);
}
void intersections(){
    for(int k=-1;k<=1;k++)for(bool beach:{false,true}){
        const double x=k*146.;

        const char* name=k<0?"JONES":k==0?"TAYLOR":"MASON";
        const char* along=beach?"BEACH":"JEFFERSON";
        const char* block=beach?(k<0?"500":k==0?"400":"300"):(k<0?"300":k==0?"200":"100");
        const char* north=k<0?(beach?"2700":"2800"):k==0?(beach?"2700":"2800"):(beach?"2600":"2700");
        for(int s:{-1,1}){
            const double u=x+s*6.57;
            // East/west stop bars follow the offset divider at Beach.
            const double bar=x+s*(k==0?8.84:10.51);
            const double divider=beach?beachPath::center(bar):0.;
            const double curb=beach?(s>0?beachPath::north:beachPath::south):(s>0?-3.45:wharfPath::south(u));
            street.box({bar,(divider+curb)*.5,.01},.346,std::abs(divider-curb)-.21,.011,0xe1dccd);
            if(beach)for(int j=0;j<14;j++){
                const double v=beachPath::north+.39+(beachPath::south-beachPath::north-.78)*j/13.;
                street.box({x+s*6.592,v,.008},2.683,.421,.011,0xe8e3d5);
            }
            for(int t:{-1,1}){
                const double v=beach?beachPath::signal(t>0):(t<0?wharfPath::signal(u):wharfPath::south(u)+.625);
                tactile(u+s*1.211,v-(beach?.044:.172)*t,0.);
                if((beach && t<0) || (!beach && t>0))
                    tactile(x+s*6.057,v+t*1.404,turn);
                const V base(u,v),up(0,0,1);
                craft::turn(fittings,base,up,16,{{.14,.205,steel},{.177,.205,steel},{.188,.193,steel},
                    {.191,.174,steel},{.209,.165,steel},{.601,.16,steel},{.624,.145,steel},
                    {.646,.114,steel},{.65,.109,zinc},{.661,.112,zinc},{.694,.112,steel},
                    {.708,.084,steel},{5.369,.082,steel},{5.384,.112,steel},{5.414,.108,steel},
                    {5.458,.067,steel},{5.471,0}});
                for(int j=0;j<4;j++)craft::nut(fittings,base+craft::radial(j*pi*.5)*.182+up*.19,up,.015,zinc);
                craft::shell(fittings,base+V(0,0,.408),up,{1,0,0},.302,.164,.032,
                    {{.139,.003,steel},{.168,.004,0x61373f3d},{.174,.011,0x61373f3d}},2);
                for(int j:{-1,1})craft::nut(fittings,base+V(0,.174,.408+.121*j),{0,1,0},.008,zinc);
                hardware.box({u-.129*s,v,1.168},.17,.139,.237,0xcea526);
                crossingHead(u,v,s*turn,0,name,north,s*t);
                crossingHead(u,v,t<0?0.:pi,1,along,block,-s*t);
            }
            if((beach && s<0) || (!beach && s>0)){
                const double line=beach?92.7:12.3;
                street.box({x+2.68*s,line,.012},5.264,.376,.011,0xe3dcc9);
            }
        }
    }
}
