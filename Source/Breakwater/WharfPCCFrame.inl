// Wrap pressed metal from the cap over the windshield. Return each
// end of the chrome channel through the compound corner to the mask.
auto panel=[](double k,bool high){
    const double t=std::abs(k)/9.;
    const double notch=std::exp(-std::abs(k)*1.9);
    return high?.072+.387*std::pow(t,6.8)+.041*notch:.062+.171*std::pow(t,10.)+.036*notch;
};
for(int index=-18;index<18;index++){
    auto frame=[&](double step,double v,double bias){
        const double a=step*pi/48.;
        return cap(rings[5],1,a,bias)*(1.-v)+cap(rings[6],1,a,bias)*v;
    };
    for(bool high:{false,true}){
        auto pt=[&](int step,int layer){
            const double h=layer==0?.004:panel(step*.5,high)+(layer==2?.029:0.);
            return frame(step,high?1.-h:h,layer==0?.043:layer==1?.046:.036);
        };
        const int i=high?index+1:index,j=high?index:index+1;
        for(int layer=0;layer<2;layer++)
            solid.quad(pt(i,layer),pt(j,layer),pt(j,layer+1),pt(i,layer+1),layer?rubber:sash);
        solid.quad(frame(i,high?1.:0.,-.005),frame(j,high?1.:0.,-.005),pt(j,0),pt(i,0),sash);
    }
}
for(double sign:{-1.,1.}){
    const double u=sign*9*pi/24.,v=sign*8.907*pi/24.,w=sign*9.63*pi/24.;
    auto pillar=[&](double a,double b,double da,double db,RGB tint){
        V l=cap(rings[5],1,a,da),q=cap(rings[5],1,b,db);
        V t=cap(rings[6],1,b,db),p=cap(rings[6],1,a,da);
        if(sign>0)solid.quad(l,q,t,p,tint);
        else solid.quad(q,l,p,t,tint);
    };
    pillar(v,u,.039,.048,rubber);
    pillar(u,w,.049,.002,sash);
    // The first bead hides the slight gap at the folded windshield.
    V bottom=cap(rings[5],1,u,.045),topEdge=cap(rings[6],1,u,.045);
    craft::turn(solid,bottom,topEdge-bottom,6,{{0,.014,sash},{.866,.014}});
}
// Smaller rear windows have broader body-coloured corner posts, with
// three closed lamp housings below them. Hide the interior headlining.
for(int index=-9;index<9;index++){
    auto edgePoint=[&](double step,double v,double bias){
        const double a=step*pi/24.;
        return cap(rings[5],-1,a,bias)*(1.-v)+cap(rings[6],-1,a,bias)*v;
    };
    for(bool high:{false,true}){
        auto corner=[&](int j,int layer){
            int k=std::abs(j);
            double offset=k==9?.378:k==8?.176:k==7?.107:k==0?.111:.073;
            if(layer==0)offset=0.;
            if(layer==2)offset+=.025;
            return edgePoint(j,high?1.-offset:offset,layer==2?.039:.049);
        };
        int a=high?index+1:index,b=high?index:index+1;
        for(int j=0;j<2;j++){
            solid.quad(corner(a,j),corner(b,j),corner(b,j+1),corner(a,j+1),j?rubber:sash);
        }
        solid.quad(edgePoint(a,high?1.:0.,-.002),edgePoint(b,high?1.:0.,-.002),corner(b,0),corner(a,0),sash);
    }
    if(index==0 || std::abs(index)==6 || std::abs(index)==8){
        const double w=index==0?.191:.128;
        const double x=std::abs(index)==8?std::copysign(8.88,double(index)):index;
        solid.quad(edgePoint(x-w,0,.057),edgePoint(x+w,0,.057),edgePoint(x+w,1,.057),
                   edgePoint(x-w,1,.057),sash);
    }
}
// The centre of the trolley retriever is a cast, bolted cover.
craft::turn(solid,{-7.116,0,1.107},ahead*(-1),12,
            {{0,.164,iron},{.026,.157,0x252826},{.045,.129,iron},{.049,.086,rubber},
             {.054,.043,sill},{.057,0}});
