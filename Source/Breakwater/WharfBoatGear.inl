// Hanging pneumatic fenders restrained against either gunwale. Angle
// some aft on their leads and taper the PVC shoulders into the rope eye.
if(near){
    for(int k:{-1,1}){
        for(double x:{-3.62,.04,2.23}){
            const V f=p(x,k*(x<0?1.854:x<1?1.929:1.862),.709);
            const V lead=craft::normal(up+axis*(id%2?.096:-.063));
            const RGB vinyl=id%3?buff:0xd26837;
            craft::turn(m,f,lead,6,{{-.358,0,iron},{-.329,.08,0x25445b},
                  {-.265,.116,vinyl},{.219,.119,vinyl},{.282,.094,0x25445b},
                  {.334,.049,iron},{.345,0}});
            const V eye=p(x,k*(x<0?1.681:x<1?1.72:1.607),x<0?1.25:x<1?1.28:1.375);
            rod(m,eye-up*.056,eye+up*.081,.041,iron,4);
            rod(m,eye+up*.062,f+lead*.326,.015,line,3);
        }
        V railA=p(aft+.322,k*1.303,top+.213),railB=p(fore+rake-.358,k*1.303,top+.213);
        rod(m,railA,railB,.028,steel);
        for(double t:{0.,.5,1.}){
            V stanchion=railA+(railB-railA)*t;
            rod(m,stanchion-up*.192,stanchion,.024,nickel);
        }
        if(charter){
            for(int j=0;j<4;j++){
                const double x=-1.694+1.218*j;
                craft::turn(m,p(x,k*1.278,1.402),side*k,8,{{0,.157,nickel},{.05,.154,steel},
                            {.056,.116,gasket},{.04,0}});
            }
        }
        // Life ring with four reflective straps, brackets and a lanyard
        // bowed between the straps. Span the grab line in four sections.
        const V center=p(aft+.583,k*1.324,1.572);
        auto radial=[&](double t){return axis*std::cos(t)+up*std::sin(t);};
        for(int j=0;j<4;j++){
            const RGB orange=(j+id)%4?0xc84d2d:0xe16d3e;
            craft::wire(m,[&](double v){return center+radial((j+v)*turn)*.293;},
                        .067,orange,4,5,side);
            craft::wire(m,[&](double v){return center+radial((j+.065+.878*v)*turn)*(.354+.037*std::sin(pi*v));},
                        .011,line,3,3,side);
            const V mid=center+radial(j*turn)*.293;
            const V tangent=radial(j*turn+turn);
            rod(m,mid-tangent*.061,mid+tangent*.061,.073,buff,6);
        }
        for(int d:{-1,1})box(aft+.583+d*.28,1.328*k,1.513,.043,.21,.075,iron);
    }
    // Laid decking between bulwarks and saloon, with grubby patches
    // leading to the scuppers. Terminate at the foredeck flare.
    for(int j=-8;j<=8;j++){
        const double y=.147*j;
        const double start=-5.714+.052*std::abs(j);
        m.quad(p(start,y,.934),p(aft,y,.934),p(aft,y+.013,.934),p(start,y+.013,.934),
               j%3?0x82745f:0x695d4b);
    }
}
if(charter){
    // Live bait well and rod tubes in lieu of the commercial net drum.
    box(-4.394,-.253,1.276,.932,1.114,.693,buff);
    box(-4.394,-.253,1.644,1.01,1.191,.097,muted(stripe,.86));
    if(near){
        box(-4.394,-.253,1.706,.814,.927,.049,buff);
        box(-4.819,-.253,1.729,.051,.302,.051,nickel);
        // Access ladder, rod rack and stowed rods tilted outboard.
        for(int k:{-1,1})rod(m,p(aft-.221,.912+k*.223,1.),p(aft-.226,.912+k*.223,top+.199),.033,nickel);
        for(int i=0;i<8;i++){
            const double z=1.134+i*.265;
            rod(m,p(aft-.218,.691,z),p(aft-.218,1.128,z),.026,steel);
        }
        for(int k:{-1,1})rod(m,p(-5.824,k*1.119,.93),p(-5.824,k*1.119,1.903),.031,nickel);
        for(double h:{1.28,1.875})rod(m,p(-5.824,-1.119,h),p(-5.824,1.119,h),.031,steel);
        for(int i=-3;i<=3;i++){
            const V foot=p(-5.813,i*.286,1.285),point=p(-6.029,i*.447,3.397+.203*(i%3));
            const V stem=craft::normal(point-foot);
            rod(m,foot,foot+stem*.528,.051,nickel,5);
            if((i+5+id)%3==0)continue;
            rod(m,foot+stem*.502,point,.012,rubber,3);
            rod(m,foot+stem*.641,foot+stem*.805,.032,timber,4);
            V reel=foot+stem*.718+axis*.053;
            rod(m,reel-side*.044,reel+side*.043,.071,brass,6);
        }
        // A slim liferaft canister strapped to the rear quarter.
        const V can=p(aft+.582,.569,top+.269);
        craft::turn(m,can,axis,8,{{-.529,0,buff},{-.508,.173,steel},{-.403,.228,buff},
             {-.304,.232,iron},{-.259,.232,buff},{.261,.232,iron},{.306,.232,buff},
             {.406,.227,steel},{.516,.171,buff},{.527,0}});
        for(int k:{-1,1})box(aft+.582+k*.247,.568,top+.118,.062,.614,.12,iron);
    }
}else{
    // Seine drum with cheek plates, net wound in courses and a gearbox.
    const V reel=p(-2.172,0,1.414);
    const RGB net=crab?0x3f7166:id%2?0x817557:0x668889;
    if(near){
        craft::turn(m,reel,side,10,{{-.774,0,nickel},{-.774,.083,iron},
                    {-.683,.083,muted(stripe,.69)},{-.683,.407,stripe},
                    {-.616,.407,iron},{-.61,.322,net},{.61,.322,iron},
                    {.616,.407,stripe},{.683,.407,muted(stripe,.69)},
                    {.683,.083,iron},{.774,.083,nickel},{.774,0}});
        for(int i=-4;i<=4;i++){
            auto t=i*.137;
            rod(m,reel+side*(t-.017),reel+side*(t+.034),.327,i%3?muted(net,.77):muted(net,1.23),10);
        }
    }else m.pole(reel-side*.641,reel+side*.641,.349,net,8);
    for(int k:{-1,1}){
        V foot=p(-2.172,0,1.164)+side*(k*.705);
        m.box(foot,.176,.098,.486,iron,angle);
        m.box(foot-up*.196,.543,.17,.082,nickel,angle);
    }
    box(-4.281,0,1.11,1.892,2.008,.362,0x486b6b);
    if(crab && near){
        // Dungeness pots with mesh diagonals, three rim pairs and a
        // recessed throat. Model only the visible funnel on the top pot.
        constexpr int n=16;
        auto cage=[&](double j,double z,double r=1.){
            const double a=2.*pi*j/n;
            return p(-4.32+.816*r*std::cos(a),.816*r*std::sin(a),z);
        };
        for(int i=0;i<n;i++){
            if(!(i%2))rod(m,cage(i,1.289),cage(i,2.521),.022,iron,3);
            for(int j=0;j<3;j++){
                const double z=1.292+j*.41;
                for(double dz:{0.,.365})rod(m,cage(i,z+dz),cage(i+1,z+dz),.024,
                                             j%2?0x42655d:0x346461,3);
                // Crossed flat nylon mesh, double sided.
                for(int s:{-1,1}){
                    V a=cage(i,z),b=cage(i+s,z+.364);
                    const V d=up*.018;
                    m.quad(a,b,b+d,a+d,0x294b44);
                    m.quad(a+d,b+d,b,a,0x294b44);
                }
            }
            rod(m,cage(i,2.48),cage(i,2.204,.43),.014,line,3);
            rod(m,cage(i,2.204,.43),cage(i+1,2.204,.43),.02,0x53736b,3);
        }
        // Two lashings secure the entire stack.
        for(int k:{-1,1}){
            V a=cage(k>0?3:13,2.495),b=cage(k>0?5:11,2.495);
            rod(m,a,b,.025,line,4);
            rod(m,a,p(-3.516,k*.834,1.17),.022,line,3);
            rod(m,b,p(-5.143,k*.831,1.17),.022,line,3);
        }
    }else{
        const int n=crab?3:1;
        for(int j=0;j<n;j++){
            const double z=1.494+.416*j;
            box(-4.353,0,z,1.556,1.668,.399,j%2?0x526f6b:0x38535b);
            box(-4.353,0,z+.163,1.609,1.728,.079,0x839790);
            for(int k:{-1,1})box(-4.353,.521*k,z,1.626,.046,.409,line);
        }
        if(near){
            // Raised ribs on the fish boxes and a water hose laid up in
            // a flat coil. Vary the height a little on each lap.
            for(int j=0;j<8;j++)box(-5.139,(j-3.5)*.19,1.492,.052,.044,.324,0x557071);
            for(int k:{-1,1})box(-5.15,.292*k,1.547,.043,.293,.074,0x182934);
            const V start=p(-4.365,-.056,1.727);
            craft::wire(m,[&](double u){
                const double a=u*5.94*pi;
                return start+(axis*std::cos(a)+side*std::sin(a))*(.188+.185*u)+up*(.009*std::sin(a*2));
            },.026,id%2?0x486765:0xc69a56,36,4,up);
        }
    }
    if(near){
        // Tapered floats grouped in a rack, with a painted stripe and
        // dark spindles. Keep each boat's identification colours together.
        for(int j=0;j<4;j++){
            const double x=-4.99+j*.331;
            V base=p(x,-1.227,.941);
            const RGB dye=(id+j)%3==0?0xd99326:safety;
            craft::turn(m,base,up,6,{{0,.11,dye},{.208,.131,buff},{.302,.131,dye},
                  {.382,.111,dye},{.431,.057,iron},{.432,.037,rubber},{.571,.037,iron},{.573,0}});
            rod(m,base+up*.54,p(x,-1.404,1.288),.014,line,3);
        }
        for(double x:{-5.099,-3.938})
            rod(m,p(x,-1.404,.934),p(x,-1.404,1.317),.031,iron);
        rod(m,p(-5.147,-1.404,1.289),p(-3.861,-1.404,1.289),.034,timber,4);
    }
}

// Small stern ensigns and club burgees. A common onshore breeze moves all
// the strips in world space. Vary the hoist and phase between slips.
if(near && id%3!=2){
    const bool ensign=id==3 || id==6 || id==10;
    const V foot=p(-5.681,1.148,.936);
    const double rise=charter?2.813:2.197;
    const V poleTop=foot+up*rise-axis*.121;
    rod(m,foot,poleTop,.023,steel,5);
    rod(m,poleTop-up*.103,poleTop+up*.027,.041,brass,5);
    auto cloth=[&](double u,double v){
        const double phase=7.41*u+.76*id;
        const double drop=.513*v+.088;
        return poleTop+axis*(drop*.121/rise)+V(.941*u,
                 u*(.127*std::sin(phase)-.12),-.177*u-drop+.057*u*std::sin(phase*1.23));
    };
    auto panel=[&](V a,V b,V c,V d,RGB dye){
        m.quad(a,b,c,d,dye);m.quad(d,c,b,a,dye);
    };
    if(ensign){
        for(int j=0;j<5;j++){
            const double u=j*.2,v=u+.2;
            for(int i=0;i<13;i++){
                const double a=i/13.,b=(i+1)/13.;
                const RGB ink=i<7 && j<2?0x254065:i%2?0xe4dfce:0xa33535;
                panel(cloth(u,a),cloth(v,a),cloth(v,b),cloth(u,b),ink);
            }
        }
        // 50 small points, placed on the two planar folds of the canton.
        for(int i=0;i<9;i++)for(int j=0;j<6-i%2;j++){
            const double u=.399*(j+.5+.5*(i%2))/6.;
            const double v=.537*(i+.5)/9.;
            const double edgeU=u>.2?.2:0.;
            V left=cloth(edgeU,v),right=cloth(edgeU+.2,v),mid=left+(right-left)*((u-edgeU)*5.);
            V along=craft::normal(right-left);
            V out=craft::normal(along.cross(up));
            for(int k:{-1,1}){
                const V center=mid+out*(k*.0035);
                craft::facet(m,center-along*(k*.012)-up*.009,center+along*(k*.012)-up*.009,
                             center+up*.014,buff);
            }
        }
    }else{
        const RGB dye=id%2?0x325475:0xbc6b36;
        for(int j=0;j<5;j++){
            auto at=[&](int step,double f){
                const double u=.187*step;
                return cloth(u,.5+(f-.5)*(.972-u));
            };
            for(int k=0;k<3;k++)
                panel(at(j,k/3.),at(j+1,k/3.),at(j+1,(k+1)/3.),at(j,(k+1)/3.),k==1?buff:dye);
        }
    }
}
