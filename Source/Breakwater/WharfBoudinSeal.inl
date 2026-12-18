// Original sign painting in the local tangent frame. Use the same scale
// model on the warehouse, mural and flour silo. The cylindrical version
// bends *every* vertex including the glyph corners around the steel skin.
auto millSeal=[&](V origin,V axis,double radius,bool curved){
    const V out=up.cross(axis);
    constexpr RGB cream=0xf6edd7,green=0x315446,red=0xa52b2c,ink=0x502e26,
                  wheat=0xe3b058,pale=0xf6d892,ribbon=0x21497e;
    auto bend=[&](double x,double y,double z){
        const double u=x*radius,a=u/1.55;
        const double lateral=curved?1.55*std::sin(a):u;
        const double depthShift=curved?1.55*(std::cos(a)-1.):0.;
        return origin+axis*lateral+out*(depthShift+y*radius)+up*(z*radius);
    };
    auto copy=[&](std::string_view run,double x,double y,double z,double w,double h,
                  wharf::print::Face font,RGB col,double tilt=0.){
        const size_t start=printLayer.data.size();
        V tangent(std::cos(tilt),0,-std::sin(tilt)),vertical(std::sin(tilt),0,std::cos(tilt));
        wharf::print::text(printLayer,{x,y,z},tangent,run,w,h,col,false,font,.039,vertical);
        for(size_t v=start;v<printLayer.data.size();v++){
            auto& pt=printLayer.data[v];
            const double a=curved?pt.pos.x*radius/1.55:0.;
            pt.n=out*std::cos(a)+axis*std::sin(a);
            pt.pos=bend(pt.pos.x,pt.pos.y,pt.pos.z);
        }
    };
    const int count=curved?48:64;
    auto polar=[&](double r,int i,double y){
        const double a=i*2.*pi/count;
        return bend(r*std::sin(a),y,r*std::cos(a));
    };
    auto band=[&](double r,double l,RGB tint){
        for(int i=0;i<count;i++)
            solid.quad(polar(r,i,0),polar(r,i+1,0),polar(l,i+1,0),polar(l,i,0),tint);
    };
    if(!curved)solid.pole(origin-out*.106,origin-out*.009,radius*1.016,0x57322b28,count);
    band(.968,1.007,green);
    band(.952,.968,pale);
    band(.622,.952,red);
    band(.598,.622,green);
    band(.578,.598,pale);
    // Use strips across the central field so it follows the curve of
    // the silo as closely as the concentric rings on either side.
    for(int i=0;i<count/2;i++){
        V a=polar(.578,i,0),b=polar(.578,i+1,0),c=polar(.578,count-i-1,0),d=polar(.578,count-i,0);
        if(i==0)solid.tri(a,b,c,cream);
        else if(i==count/2-1)solid.tri(a,b,d,cream);
        else solid.quad(a,b,c,d,cream);
    }
    auto curve=[&](std::string_view run,int sign,double angle,double r,double cap,RGB tint,wharf::print::Face font){
        double t=-angle;
        const double gap=.082,span=2.*angle/(wharf::print::measure(run,font,gap)+gap);
        for(char letter:run){
            double step=span*wharf::print::advance(font,letter,0,gap);
            double a=t+step*.5;
            copy(std::string_view(&letter,1),r*std::sin(a),.024,sign*r*std::cos(a),
                 step*r,cap,font,tint,sign*a);
            t+=step;
        }
    };
    curve("BOUDIN",1,.96,.792,.258,cream,wharf::print::Grotesk);
    curve("SOURDOUGH",-1,1.266,.789,.208,cream,wharf::print::Grotesk);
    curve("SAN FRANCISCO",1,.74,1.096,.084,ink,wharf::print::Roman);
    // Mill initials, paneled spine and the sheaves framing the seal.
    copy("B",-.064,.026,-.061,.984,.787,wharf::print::Block,ink);
    copy("B",.026,.039,.025,.984,.783,wharf::print::Block,green);
    copy("B",.024,.052,.025,.902,.734,wharf::print::Block,pale);
    solid.quad(bend(-.289,.062,-.323),bend(-.289,.062,.372),
               bend(-.086,.062,.372),bend(-.086,.062,-.323),cream);
    auto ear=[&](double x,double y,double z,double k,double tilt,RGB grains){
        auto pt=[&](double u,double d,double h){return bend(x+k*(u+h*tilt),y+d,z+h*k);};
        solid.quad(pt(-.015,0,0),pt(-.012,0,1.554),pt(.012,0,1.554),pt(.015,0,0),ink);
        for(int i=0;i<7;i++)for(int hand:{-1,1}){
            double height=.684+i*.112,width=.102-i*.005;
            for(int layer=0;layer<2;layer++){
                const double length=layer?.141:.186,w=width*(layer?.769:1.),d=.008+.009*layer;
                solid.quad(pt(0,d,height+.026*layer),pt(hand*w*.782,d,height+.063),
                           pt(hand*w,d,height+length),pt(hand*w*.193,d,height+.105),layer?grains:ink);
            }
        }
        solid.tri(pt(-.042,.012,1.486),pt(0,.013,1.733),pt(.042,.012,1.486),grains);
    };
    ear(-.185,.071,-.223,.301,0.,ink);
    for(int hand:{-1,1}){
        for(int j=-1;j<=1;j++)
            ear(hand*(1.012+.036*j),.019,-.938,.995+.101*(1-std::abs(j)),
                hand*(.064*j+.017),j?wheat:pale);
        auto tape=[&](double t,double z,double layer){
            double sag=.044*std::sin(pi*t);
            return bend(hand*(.552+.766*t),.068+layer,z+.027+sag);
        };
        for(int i=0;i<9;i++){
            const double a=i/9.,b=(i+1)/9.;
            for(int j=0;j<3;j++){
                double h=j==0?.187:j==1?.168:.149;
                const double delta=j*.007;
                solid.quad(tape(a,-h,delta),tape(a,h,delta),tape(b,h,delta),tape(b,-h,delta),
                           j==0?ink:j==1?cream:ribbon);
            }
        }
        copy(hand<0?"SINCE":"1849",hand*.935,.094,.064,.692,.209,wharf::print::Slab,0xffdda2);
    }
};
