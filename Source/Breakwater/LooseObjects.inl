// Inside Drive. Solve only active pairs. The promenade is full of static
// fixtures and most movable objects are asleep for the entire lap.
double clatter=0, scrape=0;
void knock(Prop& p, XY dv){
    p.vx+=dv.x;p.vy+=dv.y;
    double kick=dv.magnitude();
    if(p.tilt<.03 && kick>1.2){
        // Roll the upper part away from the initial motion of the base.
        p.fallAxis=std::atan2(-dv.y,-dv.x)-p.pose.yaw-turn;
    }
    p.tumble=std::max(p.tumble,limit(kick*1.27,0.,14.));
    if(p.mass<85. && kick>2.5)
        p.vertical=std::max(p.vertical,std::min(3.1,.19*(kick-2.5)));
    const XY offset=physics::at(p.pose)-physics::at(car);
    clatter=std::max(clatter,limit(kick/11.,0.,1.)/(1.+offset.dot(offset)*.012));
}
void bank(Prop& p,XY outward,double depth){
    if(depth<=0)return;
    physics::translate(p.pose,outward*(-depth));
    const XY v{p.vx,p.vy};
    const double normal=v.dot(outward);
    if(normal>0)knock(p,outward*(-1.26*normal)+outward.right()*limit(-v.dot(outward.right()),-.28*normal,.28*normal));
}
void contain(Prop& p, double fromY){
    const double r=p.clearance();
    const auto& q=p.pose;
    if(q.x>23. && q.x<97. && q.y<-107.95){
        bank(p,{0,-1},-130.+r-q.y);
        const double x=q.x<40?std::min(32.,q.x):q.x<80?limit(q.x,48.,72.):std::max(88.,q.x);
        const XY delta{x-q.x,-109.1-q.y};
        const double d=delta.magnitude();
        if(d<r)bank(p,d>1.e-7?delta*(1./d):XY{0.,fromY<-109.1?1.:-1.},r-d);
        if(q.y<-109.1){
            bank(p,{-1,0},25.+r-q.x);
            bank(p,{1,0},q.x+r-95.);
        }
    }else{
        const double edge=lateral(q.x,q.y);
        if(std::abs(edge)>9.1-r)
            bank(p,physics::normal(physics::at(q))*(edge<0?-1.:1.),std::abs(edge)+r-9.1);
    }
    p.elevation=groundHeight(q.x,q.y);
}
void loosePair(Prop& a,Prop& b){
    const double span=a.clearance()+b.clearance();
    XY delta=physics::at(b.pose)-physics::at(a.pose);
    if(delta.dot(delta)>=span*span)return;
    if(b.mass && std::abs(b.lift-a.lift)>span)return;
    const double d=delta.magnitude();
    const XY n=d>1.e-8?delta*(1./d):XY{1.,0.};
    const double ia=1./a.mass,ib=b.mass?1./b.mass:0.;
    const double separation=(span-d+.00001)/(ia+ib);
    physics::translate(a.pose,n*(-separation*ia));
    if(ib)physics::translate(b.pose,n*(separation*ib));
    const XY rel{a.vx-b.vx,a.vy-b.vy};
    const double closing=rel.dot(n);
    if(closing<=0.)return;
    const double j=closing*(closing>.85?1.27:1.)/(ia+ib);
    // Sliding friction at the contact also turns both objects.
    const double slipSpeed=rel.dot(n.right())+a.spin*a.radius+b.spin*b.radius;
    const double k=limit(slipSpeed/(3.*(ia+ib)),-.23*j,.23*j);
    const XY impulse=n*j+n.right()*k;
    knock(a,impulse*(-ia));
    a.spin=limit(a.spin-2.*k*ia/a.radius,-13.,13.);
    if(ib){
        knock(b,impulse*ib);
        b.spin=limit(b.spin-2.*k*ib/b.radius,-13.,13.);
    }
}
void looseObjects(){
    clatter=std::max(0.,clatter-step*5.);
    scrape=std::max(0.,scrape-step*9.);
    double peak=0;
    for(int i=0;i<propCount;++i){
        auto& p=props[i];
        if(!p.mass)continue;
        if(p.lift>0. || p.vertical!=0.){
            p.vertical-=9.81*step;
            p.lift+=p.vertical*step;
            if(p.lift<=0.){
                p.lift=0.;
                p.vertical=p.vertical<-.65?-.29*p.vertical:0.;
            }
        }
        if(p.tumble!=0. || (p.tilt>0. && p.tilt<turn)){
            p.tumble+=(p.tilt>.51?13.:-12.)*step;
            p.tilt+=p.tumble*step;
            if(p.tilt>=turn || p.tilt<=0.){
                p.tilt=limit(p.tilt,0.,turn);
                p.tumble=std::abs(p.tumble)>1.2?-.17*p.tumble:0.;
            }
        }
        peak=std::max(peak,p.vx*p.vx+p.vy*p.vy);
        p.pose.yaw+=p.spin*step;
        p.spin=std::abs(p.spin)>.001?p.spin*.94:0.;
    }
    if(peak<1.e-8)return;
    // Small cones and posts must not pass through one another at highway speed.
    int slices=int(limit(std::ceil(std::sqrt(peak)*step/.14),1.,14.));
    for(int n=0;n<slices;n++){
        for(int i=0;i<propCount;i++){
            Prop& a=props[i];
            if(!a.mass || (a.vx==0 && a.vy==0))continue;
            const double from=a.pose.y;
            physics::translate(a.pose,XY{a.vx,a.vy}*(step/slices));
            for(int j=0;j<propCount;j++)if(j!=i)loosePair(a,props[j]);
            contain(a,from);
        }
    }
    for(int i=0;i<propCount;i++){
        Prop& p=props[i];
        if(!p.mass || (p.vx==0. && p.vy==0.))continue;
        const double v=std::hypot(p.vx,p.vy);
        const double friction=gravel(p.pose.x,p.pose.y)?5.6:4.2;
        const double decay=p.lift>0.?.998:limit(1.-friction*step/v,0.,.985);
        p.vx*=decay;p.vy*=decay;
    }
}
