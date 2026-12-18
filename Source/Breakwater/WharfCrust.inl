// Sourdough starts against a flat tray, widens as it springs in the oven,
// then rounds into a flour-dusted crown. Every mesh uses the same closed
// parametric outline for the crumb and the cuts to keep them attached.
auto loaf=[&](V foot,V axis,double length,double width,double rise,int variety,bool detailed){
    constexpr RGB crust[]={0x8f3c1a,0xa64e1c,0xc07b37};
    constexpr RGB baked[]={0xd78139,0xe39545,0xe8af5d};
    constexpr RGB flour[]={0xf1c486,0xf4ce91,0xf9e2ab};
    const V transverse=up.cross(axis);
    const double seed=foot.x*9.712+foot.y*3.63+foot.z*21.313;
    const double offset=.369+.072*std::sin(seed),angle0=std::asin(-offset);
    const double tall=rise*(1.+.066*std::sin(1.416*seed));
    const double len=length*(.986+.047*std::cos(seed));
    const double breadth=width*(.988+.057*std::sin(seed));
    auto place=[&](double x,double y,double z){
        const double bump=1.+.043*x*std::cos(seed)+.038*x*y+.039*std::sin(seed+4*x-2*y);
        return foot+axis*(len*x*bump)+transverse*(breadth*y*bump)
                +up*((z+offset)*tall*(.986+.043*std::sin(seed+2*x+y))/(1.+offset));
    };
    const bool nearGlass=foot.y>frontage-1.62 && foot.z<2.52;
    const int divisions=detailed?16:nearGlass?10:9,layers=detailed?6:nearGlass?4:3;
    auto corner=[&](int k,int j){
        const double a=angle0+(turn-angle0)*(double(j)/layers);
        const double t=(k%divisions)*2*pi/divisions+seed;
        const double x=std::cos(a)*std::cos(t),y=std::cos(a)*std::sin(t),z=std::sin(a);
        const V normal=(axis*(x/len)+transverse*(y/breadth)+up*(z*(1.+offset)/tall)).unit();
        const double dust=std::sin(seed+9.93*x+5.13*y)+std::sin(7.65*y-.81*seed);
        const auto tone=z<.18?crust[variety]:(z>.492 && dust>.108?flour[variety]:baked[variety]);
        return Vertex{place(x,y,z),normal,flora::tint(tone,.957+.089*dust)};
    };
    // A common vertex normal on each side of a seam preserves the soft
    // silhouette lighting at distance. The shallow base is hidden by the tray.
    for(int k=0;k<divisions;k++){
        auto a=corner(k,0),b=corner(k+1,0);
        for(int j=1;j<layers;j++){
            const auto c=corner(k+1,j),d=corner(k,j);
            solid.data.insert(solid.data.end(),{a,b,c,a,c,d});
            a=d;b=c;
        }
        solid.data.insert(solid.data.end(),{a,b,corner(0,layers)});
    }
    // Carry a few short angled cuts down the visible side of each
    // cooling roll. A broad pale lip meets the darker baked valley.
    if(!detailed){
        if(!nearGlass && (foot.z<1.08 || foot.z>2.51 || std::sin(seed)<-.55))return;
        for(int n=-1;n<=1;n++){
            if(!nearGlass && n!=0 && n*std::sin(seed)<.22)continue;
            auto seam=[&](int point,double offsetCut){
                const double t=point*.5-1.;
                const double x=n*.421+t*.154+.052*std::sin(seed)+offsetCut*(.062-.048*t*t);
                const double y=.519-.269*t-.126*std::abs(n);
                const double z=std::sqrt(std::max(0.,1.-x*x-y*y));
                return place(x,y,z)+up*(offsetCut==0?.006:-.001);
            };
            for(int j=0;j<4;j++){
                if(j>1 && n!=0 && width<.13)continue;
                solid.quad(seam(j,-1),seam(j,0),seam(j+1,0),seam(j+1,-1),flour[variety]);
                solid.quad(seam(j,0),seam(j,1),seam(j+1,1),seam(j+1,0),0x995126);
            }
        }
        return;
    }
    const bool round=len<1.36*breadth;
    const int cuts=round?2:4;
    for(int j=0;j<cuts;j++){
        const double angle=round?j*turn+seed:.36+.052*std::sin(seed+6.37*j);
        auto slit=[&](int k,double band){
            double f=k*.25-1.;
            const double along=f*(round?.711:.598);
            double across=round?0.:(j-1.5)*.368;
            across+=.041*std::sin(seed+2.98*f+j)+band*(1.-.93*f*f)*(round?.088:.055);
            double x=across*std::cos(angle)-along*std::sin(angle);
            double y=across*std::sin(angle)+along*std::cos(angle);
            const double z=std::sqrt(std::max(0.,1.-x*x-y*y));
            return place(x,y,z)+up*(band==0?.012:.004);
        };
        for(int k=0;k<8;k++){
            auto a=slit(k,0),b=slit(k+1,0);
            solid.quad(slit(k,-1),a,b,slit(k+1,-1),k%3?0xf4cd8a:0xe6b879);
            solid.quad(a,slit(k,1),slit(k+1,1),b,k%2?0x994a1e:0xb96524);
        }
    }
};
auto boule=[&](V foot,double width,double rise,int variety){
    loaf(foot,right,width,width*.967,rise,variety,width>.195);
};
