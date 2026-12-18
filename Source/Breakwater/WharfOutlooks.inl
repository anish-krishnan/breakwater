// These are views beyond the road network. Add them to the non-colliding
// skyline layer. Vertices stay past the last playable edge, including kerbs.
namespace outlook {
constexpr RGB polePaint=0x364441,curb=0xc4bbab,footpath=0xaaa395;
inline void strip(Mesh& m,V a,V b,double thickness,RGB ink){
    // A two-sided ribbon facing the wharf. This is only used on poles and
    // braces outside the active blocks, not on near, silhouetted geometry.
    V u=(b-a).cross(V(a.x,a.y-45.,a.z-2.)).unit()*(thickness*.5);
    m.quad(a-u,a+u,b+u,b-u,ink);
}
inline void run(Mesh& m,V a,V b,double halfWidth,bool striping,bool rails=false){
    const V axis=V(b.x-a.x,b.y-a.y,0).unit(),cross(-axis.y,axis.x,0),up(0,0,1);
    auto lane=[&](double l,double r,double high,RGB color){
        V left=cross*l+up*high,right=cross*r+up*high;
        m.quad(a+left,b+left,b+right,a+right,color);
    };
    const bool road=std::abs(a.x)>250 && std::abs(a.y-105.)<4.;
    lane(-halfWidth,halfWidth,0.,road?0x41454b:0x50545b);
    for(int d:{-1,1}){
        double edge=d*halfWidth;
        lane(edge-.19*d,edge,.017,0x45494a);
        V low=cross*edge;
        m.quad(a+low-up*.11,b+low-up*.11,b+low+up*.15,a+low+up*.15,curb);
        lane(edge,edge+.31*d,.15,curb);
        lane(edge+.31*d,edge+4.72*d,.145,road?0x8c867b:footpath);
        V skirt=cross*(edge+4.72*d);
        m.quad(a+skirt-up*6.,b+skirt-up*6.,b+skirt+up*.145,a+skirt+up*.145,0x8e8479);
        if(rails)lane(.718*d-.117,.718*d+.117,.026,0x33393c);
    }
    if(striping)lane(-.085,.085,.045,0xc0a46b);
}
inline void signal(Mesh& m,V p,V inward){
    const V top=p+V(0,0,6.912);
    strip(m,p,top,.177,polePaint);
    strip(m,top,top+inward*3.863-V(0,0,.166),.124,polePaint);
    V center=top+inward*3.674-V(0,0,.824);
    m.box(center,.411,.437,1.116,0x2d3636);
    m.box(center+V(0,0,.375),.458,.493,.187,0xb25438);
    m.box(p+V(0,0,3.641),.507,.507,.634,0xa8873e);
    m.box(top-V(0,0,.778),1.714,.157,.422,0x28504b,std::atan2(inward.y,inward.x));
}
inline void shadeTree(Mesh& m,V p,int seed,double scale=1.){
    // Only the distant canopy silhouette is needed. Form broken, uneven
    // clusters with height-dependent colour in the untextured horizon pass.
    const double h=(5.2+.29*(seed%10))*scale,r=(1.42+.15*(seed%6))*scale;
    const V out=(p.y>130. && std::abs(p.x)<200.)?V(0,-1,0):V(-p.x,45.-p.y,0.).unit();
    const V u=out.cross({0,0,1}),up(0,0,1);
    const bool nearStreet=p.y>87. && p.y<193. && std::abs(p.x)<226.;
    const V joint=p+u*(.183*std::sin(seed))+up*(h*.298);
    if(nearStreet){
        strip(m,p,joint,.222*scale,0x695a46);
        strip(m,joint,p+up*(.61*h),.153*scale,0x5e513f);
    }else strip(m,p,p+up*(.689*h),.222*scale,0x695a46);
    for(int j=-1;j<=1;j++){
        const V c=p+u*(j*.594*r)+up*(h-r*(j==0?.717:1.114+.173*std::sin(seed+j)))+out*(j?.158:-.094);
        if(j && nearStreet){
            V elbow=joint+(c-joint)*.47+u*(j*.244)+up*(.35*std::sin(seed*3+j));
            strip(m,joint,elbow,.104,0x635443);
            strip(m,elbow,c,.073,0x564c42);
            strip(m,elbow,c+u*(j*.68)-up*.491,.05,0x625341);
        }else if(j)strip(m,p+up*(.363*h),c,.15,0x5d503f);
        const RGB light[]={0x62754f,0x697754,0x57664b,0x677359};
        const RGB shade[]={0x374731,0x344339,0x485441,0x445340};
        const int key=(seed+j+4)%4;
        const int n=nearStreet?31:18;
        const auto dye=[&](double t){
            RGB rgb=0;
            t=limit(t,0.,1.);
            for(int bits:{0,8,16}){
                const double a=(shade[key]>>bits)&255,b=(light[key]>>bits)&255;
                rgb|=RGB(a+(b-a)*t)<<bits;
            }
            return rgb;
        };
        auto leaf=[&](int k){
            double a=2.*pi*(k%n)/n;
            double radius=r*(.714+.081*std::sin(7*a+seed)+.058*std::cos(5*a+3*j)+.039*std::sin(15*a+seed));
            if(nearStreet)radius*=.917+.067*std::cos(13.*a+seed+j*7.)+.047*std::sin(4.*a+seed*2);
            return c+u*(radius*std::cos(a))+up*(radius*std::sin(a)*.84);
        };
        for(int k=0;k<n;k++){
            if(nearStreet && (seed+j+k)%4==0){
                const V base=leaf(k),v=leaf(k+1);
                V tip=(base+v)*.556-c*.112+out*(.093*std::sin(k+seed));
                V delta=v-base;
                m.quad(base-delta*.125,tip-delta*.357,tip+delta*.411,v+delta*.08,dye(.563+.267*std::sin(seed+k)));
            }
            m.tri(c+out*(r*.362),leaf(k+1),leaf(k),light[key]);
            // Interpolate across the whole crown. Flat normals would create
            // large bright spokes at the centre of these low-cost fans.
            auto vertex=m.data.end()-3;
            for(int t=0;t<3;t++){
                const V delta=vertex[t].pos-c;
                vertex[t].n=(out*.82+up*.29+delta*(.74/r)).unit();
                vertex[t].rgb=dye(.48+.48*delta.z/r+.061*std::sin(delta.x*12.+delta.y*8.+seed));
            }
        }
    }
}
inline void palm(Mesh& m,V p,int seed){
    const V c=p+V(.116*std::sin(seed),.23,9.347+1.65*std::cos(seed*1.67));
    strip(m,p,c,.417,0x6c5643);
    for(int i=0;i<14;i++){
        double a=i*2.4+seed,reach=2.721+.529*std::cos(1.941*i+seed);
        V radial(std::cos(a),std::sin(a),0),lateral(-.386*radial.y,.386*radial.x,0);
        V apex=c+radial*(reach*.49)+V(0,0,.707+.112*(i%6));
        V tip=c+radial*reach+V(0,0,-1.306+.291*(i%9));
        m.tri(c,apex-lateral,apex+lateral,0x455239);
        m.tri(apex-lateral,tip,apex+lateral,i%3?0x59663c:0x758253);
    }
}
// Jones, Taylor and Mason at North Point and Bay. Street locations from
// DataSF 3psu-pn9h. The first samples cross the 2023 ground return survey.
// Continue uphill at USGS 3DEP heights, slightly above the coarse hill TIN.
// The Taylor through line breaks north of Francisco in the street data.
inline void south(Mesh& m){
    constexpr double station[]={116.48,125.,142.,175.,210.,250.,290.,315.,335.,370.,400.,420.,450.,475.,505.,527.,575.,625.,675.,725.,775.,825.};
    constexpr double z[][22]={
        {1.01,1.31,1.89,2.52,2.61,3.05,3.49,4.17,4.62,5.93,8.56,10.65,13.72,18.32,21.85,23.16,23.24,23.62,26.55,30.18,33.52,40.12},
        {.51,.55,.56,.75,.81,1.05,1.09,1.26,1.42,1.69,2.1,2.6,3.35,4.69,5.76,6.12,7.21,8.41,12.42,17.35,22.71,29.82},
        {.243,.243,.265,.52,.71,1.1,1.34,1.49,1.72,1.94,2.13,2.39,2.82,3.,3.28,3.66,5.22,7.11,9.78,12.98,17.04,23.02}
    };
    auto root=[](int i){return (i-1)*146.;};
    // Continue the distant strip up Russian Hill to Green and Vallejo
    // where it drops out of sight. Match the simplified hill triangles
    // here. The survey itself sometimes falls several metres below them.
    constexpr double crest[][13]={
        {43.5,48.4,55.4,60.9,65.8,71.4,77.5,84.,87.2,88.6,89.9,90.8,91.8},
        {31.3,35.9,42.5,46.5,49.4,54.8,60.9,66.3,70.8,76.2,84.4,89.4,89.2},
        {24.5,26.6,29.4,31.5,33.5,37.2,41.2,45.6,47.2,47.8,48.,48.1,48.1}
    };
    for(int i=0;i<3;i++){
        const double x=root(i);
        auto at=[&](int k){return V(x,station[k],z[i][k]);};
        for(int k=1;k<22;k++){
            if(i==1 && k>=9 && k<=11)continue;
            run(m,at(k-1),at(k),5.6,k>2);
        }
        V prev=at(21);
        for(int k=0;k<13;k++){
            V next(x,850.+k*25.,crest[i][k]);
            V side(5.6,0,0),walk(9.54,0,.15);
            m.quad(prev+side,next+side,next-side,prev-side,0x585d61);
            for(double dir:{-1.,1.}){
                V outside(dir*walk.x,0,.15);
                m.quad(prev+outside,next+outside,next+side*dir,prev+side*dir,footpath);
            }
            prev=next;
        }
        for(int k:{4,7,11}){
            signal(m,at(k)+V(6.35,0,0),{-1,0,0});
            strip(m,at(k)+V(-6.4,0,0),at(k)+V(-6.4,0,7.04),.178,polePaint);
        }
    }
    // Selected DPW tree inventory locations, snapped to the sidewalk on
    // our simplified distant roads. Heights and gaps are visual estimates.
    constexpr double trees[][9]={
        {172.1,181.2,188.9,223.8},
        {143.8,149.7,154.5,160.8,165.1,174.7,180.4,185.3,191.},
        {145.1,151.9,162.6,174.2,181.4,187.1,227.4,239.4},
        {154.2,178.8,183.7,189.7,225.2,230.8,235.8,240.5,246.6},
        {225.,235.4,246.3,252.2,257.8,263.9,270.5},
        {146.5,152.5,177.1,184.2,189.2}
    };
    for(int i=0;i<3;i++){
        const double x=root(i);
        for(int d:{-1,1}){
            for(double y:trees[i*2+(d>0?1:0)]){
                if(y<=0)continue;
                int k=1;
                while(k<21 && station[k]<y)k++;
                double t=(y-station[k-1])/(station[k]-station[k-1]);
                double h=z[i][k-1]+t*(z[i][k]-z[i][k-1]);
                V p(x+(d>0?6.28:-7.42),y,h+.118);
                if(i==1 && d<0 && y<155.)palm(m,p,int(y));
                else shadeTree(m,p,int(y));
            }
        }
    }
}
inline void waterfront(Mesh& m){
    // Beach continues east to The Embarcadero and west to Aquatic Park.
    // Jefferson ends at Powell on the east. Turn the continuation toward
    // Pier 39 along the actual street bearings instead of continuing east.
    run(m,{264,105,.184},{438,105.5,.268},5.6,false);
    run(m,{438,105.5,.268},{583,105.5,.411},5.6,false);
    run(m,{264,-1.253,.139},{292,-1.253,.166},4.553,false);
    run(m,{292,-1.253,.166},{302,5.75,.197},5.05,false);
    run(m,{302,5.75,.197},{462,64.25,.409},7.31,true);
    run(m,{462,64.25,.409},{585,105.5,.481},7.31,true);
    run(m,{585,105.5,.481},{725,205,.832},7.31,true);
    run(m,{-264,-.53,.063},{-441,-.53,.219},5.27,false);
    run(m,{-441,-.53,.219},{-533,-.29,.439},5.27,false);
    constexpr double x[]={-264,-294,-353,-400,-441,-500,-587,-734,-820};
    constexpr double z[]={.84,1.816,4.067,6.152,7.606,7.18,6.312,3.56,2.653};
    for(int i=1;i<9;i++)run(m,{x[i-1],105,z[i-1]},{x[i],105,z[i]},5.6,true);
    for(int i=0;i<2;i++){
        signal(m,{285.4,i?98.76:5.411,i?.16:.12},{0,i?1.:-1.,0});
        signal(m,{-287.4,i?98.76:6.772,i?1.71:.098},{0,i?1.:-1.,0});
    }
    for(double a:{219.3,229.7,234.8,240.,264.5,271.8,280.2,317.4})
        shadeTree(m,{a,112.3,.213},int(a));
    for(double a:{259.1,273.5,300.6})shadeTree(m,{a,98.4,.232},int(a));
    signal(m,{442.3,98.32,.345},{0,1,0});
    signal(m,{571.8,112.35,.531},{0,-1,0});
    signal(m,{-434.1,6.43,.28},{0,-1,0});
    signal(m,{-434.1,98.51,7.43},{0,1,0});
    for(int i=0;i<17;i++){
        double a=312.+i*16.;
        double y=a<462.?5.75+.365625*(a-302.):64.25+.303*(a-462.);
        palm(m,{a,y-9.4,.181},i+1);
        if(i%3==0 && i<14){
            V p(a,y+8.487,.32);
            strip(m,p,p+V(0,0,8.52),.169,polePaint);
            m.box(p+V(0,-1.363,8.49),.148,2.87,.164,polePaint);
        }
    }
    // Scattered masts in Aquatic Park Cove. The historic ships formerly
    // berthed at Hyde Street were moved during the pier reconstruction.
    for(int i=0;i<6;i++){
        V p(-660.-31.22*i,-16.8-std::sin(1.23*i)*19.,-2.);
        double height=11.38+.914*(i%4);
        strip(m,p,p+V(0,0,height),.157,i%2?0x594f46:0xb2b5ad);
        strip(m,p+V(0,-3.5,1.),p+V(0,3.5,1.),1.49,0xabb0a9);
        strip(m,p+V(0,-1.5,1.68),p+V(0,2.3,1.68),.71,0x454d51);
    }
    // Upper Fort Mason, behind the cove. Keep the lower slopes open.
    const double bluff[]={11.2,12.,12.7,18.6,22.6,24.3,25.7,25.1,25.7};
    for(int i=0;i<8;i++){
        double y=-75.+25.*i;
        shadeTree(m,{-975.,y,bluff[i]-3.},i+42,2.62+.49*std::cos(i*1.71));
        shadeTree(m,{-975.,y+12.,(bluff[i]+bluff[i+1])*.5-3.},i+57,2.53);
    }
    for(int i=0;i<5;i++)shadeTree(m,{-309.-i*32.,6.545,.204},i+19);
    for(int i=0;i<7;i++){
        shadeTree(m,{-304.-i*22.,98.556,2.064+i*.87},i+31);
        shadeTree(m,{-294.-i*24.,112.446,1.833+i*.91},i+23);
    }
}
// A broken line of tall crowns at Pioneer Park around the tower base.
// Positions approximate. Elevations sampled on the 3DEP hilltop.
inline void pioneer(Mesh& m){
    const V ridgeLine[]={{810,774,73.7},{806,792,78.4},{794,806,80.4},
        {777,814,86.3},{757,814,83.6},{740,806,76.},{728,792,71.2},
        {724,774,69.9},{728,756,75.1},{740,742,80.5},{757,734,83.5},
        {777,734,83.6},{794,742,81.4},{806,756,73.1}};
    for(int i=0;i<14;i++){
        const V p=ridgeLine[i];
        shadeTree(m,p-V(0,0,4.),i+31,2.85+.53*std::sin(2.*i));
        if(i>5)shadeTree(m,(p+ridgeLine[(i+1)%14])*.5-V(0,0,4.),i+53,2.72);
    }
}
} // namespace outlook
