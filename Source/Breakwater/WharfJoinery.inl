// Full-length timber slats with dressed edges and angled end grain.
// Keep the wood UVs in the same layer as the other timber joinery.
void plank(const Elevation& bay,double u,double v,double z,double span,double width,double thick,double tilt,RGB tint){
    const V x=bay.axis,y=bay.face*std::cos(tilt)+V(0,0,std::sin(tilt)),up=x.cross(y);
    const V o=bay.pos(u,v,z);
    const double d=width*.5,h=thick*.5,r=std::min(h,d)*.237;
    const V section[]={y*(d-r)+up*h,y*(-d+r)+up*h,y*(-d)+up*(h-r),y*(-d)+up*(r-h),
        y*(r-d)-up*h,y*(d-r)-up*h,y*d+up*(r-h),y*d+up*(h-r)};
    const V start=o-x*(span*.5),end=o+x*(span*.5);
    for(int j=0;j<8;j++){
        V a=section[j],b=section[(j+1)%8];
        craft::patch(solid,start+a,start+b,end+b,end+a,tint);
        craft::facet(solid,start,start+b,start+a,0x725a44);
        craft::facet(solid,end,end+a,end+b,0x725a44);
    }
}
void quaySeat(Elevation b){
    using namespace craft;
    constexpr RGB wood[]={0x906447,0x94684b,0x785037,0x94684b,0x906447,0x906447};
    constexpr RGB coat=0x58283739,shine=0x48747876;
    const V up(0,0,1);
    // Shallow dish in the seat, back raked to meet a bent steel stay.
    for(int i=0;i<6;i++){
        double v=(i-2.5)*.082;
        plank(b,0,v,.593+.55*v*v,2.34,.074,.058,.9*v,wood[i]);
    }
    for(int i=0;i<4;i++)plank(b,0,-.245-.024*i,.691+i*.097,2.34,.088,.054,1.816,wood[4-i]);
    for(int s:{-1,1}){
        double u=s*.882;
        V foot=b.pos(u,0,.139);
        shell(fittings,foot,b.axis,b.face,.134,.382,.036,{{0,.001,coat},{.024,.001,coat},{.032,.009,coat}},2,false);
        rod(fittings,foot+up*.03,foot+up*.395,.045,coat,10);
        for(int i:{-1,1})nut(fittings,foot+b.face*(i*.141)+up*.032,up,.013,shine);
        V front=b.pos(u,.226,.565),back=b.pos(u,-.293,.566);
        bend(fittings,front,front-up*.082,back-up*.066,back,.027,coat,9,8);
        V shoulder=b.pos(u,-.368,1.003);
        bend(fittings,back,b.pos(u,-.322,.603),b.pos(u,-.31,.791),shoulder,.025,coat,10,8);
        const V rest=b.pos(u,-.313,.837);
        bend(fittings,front,b.pos(u,.33,.903),b.pos(u,.072,.832),rest,.019,coat,16,8);
        for(int i=0;i<6;i++){
            double v=(i-2.5)*.082;
            rod(fittings,b.pos(u,v,.619+.55*v*v),b.pos(u,v,.624+.55*v*v),.0065,shine,6);
        }
        for(int i=0;i<4;i++){
            V p=b.pos(u,-.221-.024*i,.691+i*.097);
            rod(fittings,p,p+b.face*.006,.0065,shine,6);
        }
    }
}
