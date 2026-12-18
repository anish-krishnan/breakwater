// Transamerica Pyramid, 555 California and Salesforce Tower lie outside
// the relief generator's building query. Use the same Jefferson / Taylor
// origin and NAVD88 datum. Centres are rounded from published coordinates,
// rooflines from their architects and owners. The lower floors sit behind
// North Beach. Orientations, widths and surface treatments are estimates.
inline void downtown(Mesh& m){
    const V up(0,0,1);
    // Quartz aggregate, paired lift cores and a 212-foot louvered spire.
    // Centre 37.79511, -122.40278. Total height 853 feet.
    const V pyramid(903.7,1616.6,2.2);
    constexpr RGB bone=0xe4dbc5;
    for(int i=0;i<4;i++){
        const double a=.011+i*turn;
        const V axis(std::cos(a),std::sin(a),0),out=axis.cross(up);
        auto p=[&](double q,double z,double offset=0.){
            const double w=27.25*(1.-z/262.);
            return pyramid+axis*(w*q)+out*(w+offset)+up*z;
        };
        m.quad(p(-1.,0),p(1.,0),p(1.,260),p(-1.,260),i%2?0xcfbfa9:bone);
        // Skip hidden back windows. Deep reveals read as a dotted dark
        // stripe at a two kilometre viewing distance.
        if(i==0 || i==3){
            for(int k=2;k<48;k++){
                double z=195.-4.02*k;
                m.quad(p(-.902,z,.12),p(.902,z,.12),p(.902,z+1.9,.12),p(-.902,z+1.9,.12),
                       k%4?0x788187:0x63717d);
            }
            for(int k=0;k<4;k++){
                double q=(k-1.5)*.421;
                m.quad(p(q-.032,0,.208),p(q+.032,0,.208),p(q+.032,195,.208),p(q-.032,195,.208),bone);
            }
        }
    }
    for(double sign:{-1.,1.}){
        V center=pyramid+V(sign*11.87,0,142.8);
        m.box(center,5.33,10.1,103.1,0xd3c8b4);
        m.box(center+up*52.,5.96,10.46,1.42,bone);
    }
    // 555 California. Brown granite piers, projecting glass bays and
    // recessed mechanical floor at the 237 m summit.
    const V bank(758.94,1954.46,11.4);
    m.box(bank+up*114.33,77.2,45.9,228.66,0x725548);
    m.box(bank+up*232.56,67.1,38.4,9.68,0x83655b);
    for(int i:{0,1}){
        const V axis=i?V(0,-1):V(1,0),out=axis.cross(up);
        const double width=i?45.9:77.2;
        const V corner=bank+out*(i?38.61:22.96)-axis*(width*.5);
        int n=i?8:14;
        for(int k=0;k<n;k++){
            V a=corner+axis*((k+.113)*width/n),b=corner+axis*((k+.887)*width/n);
            V c=(a+b)*.5+out*1.22;
            m.quad(a,c,c+up*221.,a+up*221.,0x3a4346);
            m.quad(c,b,b+up*221.,c+up*221.,0x59636c);
        }
    }
    // Salesforce. 167-foot rounded square, 912-foot main roof, 1070-foot
    // crown. Four section changes suffice for the slight inward curve.
    const V tower(1324.1,2269.3,1.8);
    constexpr double z[]={0,148,226,278,326.14};
    constexpr double extent[]={25.45,25.25,24.01,22.05,20.46};
    auto shell=[&](int k,int j){
        const double t=.866+k*pi/8.;
        const auto radial=[](double f){return std::copysign(std::pow(std::abs(f),.66),f);};
        return tower+V(radial(std::cos(t)),radial(std::sin(t)))*extent[j]+up*z[j];
    };
    constexpr RGB panes[]={0x7693a3,0x899ca2,0x677985,0x708392,0x8b9ca4,0xa6bac1,0x8a9ca3,0x788a95};
    for(int k=0;k<16;k++){
        for(int j=0;j<4;j++){
            auto a=shell(k,j),b=shell(k+1,j),c=shell(k+1,j+1),d=shell(k,j+1);
            m.quad(a,b,c,d,j==3?0xbec8c9:panes[k%8]);
            if(j!=3 || k<4 || k>11)continue;
            for(int n=1;n<=4;n++){
                double f=n*.184;
                V u=a+(d-a)*f,v=b+(c-b)*f;
                V offset=(v-u).cross(up).unit()*.16;
                m.quad(u+offset,v+offset,v+offset+up*1.71,u+offset+up*1.71,0x8799a0);
            }
        }
    }
}
