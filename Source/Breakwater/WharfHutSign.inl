// Raised sign on the pitched roof, held off on a steel cradle. Draw an
// original connected script in local metres using a tapered ribbon. The
// cream keyline and return give it relief against the standing seams.
void chowderSign(const Elevation& b,bool bar){
    constexpr RGB edge=0x44242a,red=0xbf3129,ivory=0xffe9c9,navy=0x17437b;
    for(int i=-2;i<=2;i++){
        double x=i*1.216;
        b.box(x,-.418,4.334,.072,1.112,.092,edge);
        b.box(x,.071,4.728,.076,.095,i%2?1.087:1.209,edge);
        hardware.pole(b.pos(x,.117,5.226),b.pos(x,-1.193,4.439),.048,edge,4);
    }
    b.box(0,.232,4.195,6.336,.283,.463,red);
    b.rect(solid,0,.387,4.195,6.206,.354,navy);
    print::text(printLayer,b.pos(-2.022,.402,4.201),b.axis,bar?"BAR &":"FRESH",1.902,.239,ivory,false,print::Slab,.196);
    print::text(printLayer,b.pos(2.015,.402,4.201),b.axis,"GRILL",1.969,.239,ivory,false,print::Slab,.199);
    for(int k=0;k<3;k++)
        print::text(printLayer,b.pos(0,.415+.021*k,4.494+.023*k),b.axis,"HUT",2.087,.704,
                    k==0?edge:k==1?red:ivory,false,print::Slab,.066);
    struct PenPoint {double u,z,t;};
    const PenPoint script[]={
        {.696,.48,.89},{.914,.936,.97},{.852,1.08,.91},{.555,.94,1.06},{.226,.47,1.22},
        {.175,.098,1.26},{.382,-.044,1.07},{.714,.02,.81},{1.132,.448,.642},
        {1.401,.957,.716},{1.316,.956,.73},{1.088,.328,.94},{1.054,.057,1.01},
        {1.398,.419,.773},{1.534,.461,.832},{1.426,.12,.92},{1.521,.057,.829},{1.889,.354,.702},
        {2.155,.421,.803},{2.227,.26,.994},{2.047,.088,1.111},{1.847,.097,.873},{1.914,.307,.981},
        {2.204,.434,.834},{2.22,.226,.705},{2.418,.228,.674},{2.746,.469,.755},
        {2.586,.173,1.036},{2.687,.062,.872},{3.059,.426,.739},{2.9,.099,1.018},
        {3.059,.049,.867},{3.322,.268,.91},{3.343,.408,.858},{3.251,.311,.76},
        {3.356,.209,.737},{3.771,.417,.704},{3.999,.396,.838},{3.635,.046,1.076},{3.56,.189,.871},
        {3.974,.373,.706},{4.275,.744,.796},{3.88,.161,1.019},{3.862,.035,.941},{4.152,.098,.648},
        {4.471,.311,.827},{4.786,.412,.816},{4.746,.281,.887},{4.377,.233,.744},
        {4.332,.073,.971},{4.591,-.01,.89},{5.041,.244,.658},{5.123,.384,.681},
        {5.055,.331,.807},{5.353,.261,.982},{5.457,.204,1.057},{5.265,.031,.978},
        {5.279,-.066,.897},{5.597,.015,.617}
    };
    struct Trace {V p,n;};
    constexpr int count=sizeof(script)/sizeof(PenPoint);
    Trace ink[3*count];
    int length=0;
    auto point=[&](int i){
        auto p=script[std::max(0,std::min(i,count-1))];
        double x=(p.u-2.865)*1.057;
        return V(x,0,5.325+p.z*.895-.077*x*x);
    };
    for(int i=0;i<count-1;i++){
        V a=point(i),d=point(i+1),tangent=(d-point(i-1))*.5,last=(point(i+2)-a)*.5;
        V c1=a*(-3.)+d*3.-tangent*2.-last,c2=a*2.-d*2.+tangent+last;
        for(int j=0;j<(i==count-2?4:3);j++){
            double t=j/3.;
            V v=(tangent+c1*(2.*t)+c2*(3.*t*t)).unit();
            double size=(1.-t)*script[i].t+t*script[i+1].t;
            ink[length++]={a+tangent*t+c1*(t*t)+c2*(t*t*t),V(-v.z,0,v.x)*size};
        }
    }
    for(int i=0;i<length-1;i++){
        auto p=[&](int j,double width,double depth){
            V q=ink[i+j].p+ink[i+j].n*width;
            return b.pos(q.x,depth+.016*q.z,q.z);
        };
        for(int k=0;k<2;k++){
            double w=k?.066:.091,d=k?.482:.454;
            solid.quad(p(0,-w,d),p(0,w,d),p(1,w,d),p(1,-w,d),k?red:ivory);
        }
        for(double w:{-.083,.083})
            solid.quad(p(0,w,.454),p(0,w,.29),p(1,w,.29),p(1,w,.454),edge);
    }
}
