// Included inside jefferson::Bay. Everything is rendered in the four existing
// batches. A shelf has a lip, a contact shadow, a top and two visible returns.
// Back faces against the wall and the undersides of stacked garments are omitted.
static constexpr RGB cotton[]={
    0x993644,0x314965,0xe1ded5,0x587966,0xa78491,0xd65b33,0x5177a4,0x3c4043,
    0xf1bf63,0x7c909d,0x816a56,0x223248,0xced1ce,0x728f91,0xba4136,0xede5d1
};
void shelf(double u,double v,double z,double width,double depth,RGB ink) const {
    const double l=u-width*.5,r=u+width*.5;
    wall.quad(pos(l,v,z),pos(l,v-depth,z),pos(r,v-depth,z),pos(r,v,z),ink);
    rect(wall,u,v,z-.028,width,.056,ink);
    rect(wall,u,v+.002,z-.049,width,.013,flora::tint(ink,.48));
    for(int s:{-1,1}){
        double k=u+s*width*.5;
        wall.quad(pos(k,v,z-.056),pos(k,v,z),pos(k,v-depth,z),pos(k,v-depth,z-.056),ink);
    }
}
#include "WharfKnitwear.inl"
#include "WharfWestCases.inl"
void display(double mid,double w,int seed,Use use,int side) const {
    const bool western=centre.x<-29;
    const bool apparel=use==Souvenir && ((western && (seed==3 || seed==8)) || (!western && seed!=6));
    const bool fine=western && seed==7;
    const bool candy=use==Candy;
    const int key=seed*5+side+1;
    const double span=w*.93;
    const RGB wood=fine?0x373f43:apparel?0xba8d63:candy?0xdbbd93:0x89694f;
    const int bays=std::max(1,int(span/1.08+.5));
    const double pitch=span/bays;
    rect(wall,mid,-1.39,1.36,span,1.934,fine?0xcab38e:candy?0xb07767:0x49362c);
    for(int j=0;j<=bays;j++)
        rect(wall,mid+pitch*(j-bays*.5),-1.06,1.306,.048,2.257,wood);
    rect(wall,mid,-.732,.362,span,.365,wood);
    rect(wall,mid,-.725,.239,span,.108,iron);
    shelf(mid,-.683,2.42,span,.728,wood);
    rect(lit,mid,-.679,2.378,span*.98,.028,0xffdc9c);
    if(western && specialtyCase(mid,span,seed,key))return;
    if(apparel){
        int n=std::max(1,int(span/.636));
        for(int k=0;k<n;k++){
            double u=mid+span*((k+.5)/n-.5);
            sweatshirt(u,-.857,1.481+.025*((key+k)%3),key+k*3,k%3!=1);
        }
        for(int j=0;j<2;j++){
            const double z=.597+j*.394;
            shelf(mid,-.51,z,span,.819,wood);
            int cols=std::max(1,int(span/.415));
            for(int k=0;k<cols;k++){
                const int code=k+j+key;
                if(code%9==0)continue;
                folded(mid+span*((k+.5)/cols-.5),-.551,z,.352,cotton[(code*3)%16],3+code%3,code);
            }
        }
        if(w>1.9){
            double x=mid+.149*w;
            rect(wall,x,-.304,1.389,.934,.259,0x782c32);
            rect(wall,x,-.297,1.501,.887,.012,creamPaint);
            lettering(wall,"SAN FRANCISCO",x,-.293,1.383,.799,.091,creamPaint);
        }
        return;
    }
    // Vary packaging, shelf spacing, label proportions and palette by use.
    constexpr RGB sweets[]={0xe86591,0xe47436,0xf6cf67,0x58a4b5,0x905573,0xe6d0bc};
    constexpr RGB cacao[]={0xd1b478,0x703e2c,0x491e29,0x542626,0xaf6848,0xd3ae70};
    constexpr RGB tech[]={0xc7c7bf,0x313036,0xe9ded8,0x292531,0x353b40,0x948b84};
    const auto colors=candy?(seed==10?cacao:sweets):tech;
    const int levels=fine?2:candy?4:3;
    for(int j=0;j<levels;j++){
        double z=.604+j*(1.68/levels);
        shelf(mid,-.6,z,span,.786,wood);
        if(j>0)rect(lit,mid,-.594,z-.036,span*.96,.013,0xd2985b);
        int count=std::max(1,int(span/(fine?.546:candy?.217:.301)));
        for(int k=0;k<count;k++){
            int code=key+k+3*j;
            if(code%13==0)continue;
            double x=mid+span*((k+.5)/count-.5);
            double v=-.731-.029*(code%4),h=.188+.037*((code*7)%4),width=.868*span/count;
            if(fine){
                rect(wall,x,v,z+.031,width,.062,0x2c2121);
                wall.quad(pos(x-.099,v,z+.059),pos(x-.17,v-.068,z+.298),
                          pos(x+.17,v-.068,z+.298),pos(x+.099,v,z+.059),0xe0312e31);
                for(int s:{-1,1})
                    wall.quad(pos(x,v+.012,z+.104),pos(x+s*.115,v-.047,z+.297),
                              pos(x+s*.131,v-.047,z+.297),pos(x+.018*s,v+.012,z+.104),creamPaint);
                continue;
            }
            const RGB color=colors[(k*5+j*2+seed)%6];
            rect(wall,x,v,z+h*.5,width,h,color);
            const double a=x+width*.5;
            wall.quad(pos(a,v,z),pos(a,v,z+h),pos(a,v-.135,z+h),pos(a,v-.135,z),flora::tint(color,.71));
            if(candy){
                const auto labelInk=(code+j)%2?0x79362a:0x4f3531;
                const auto labelWidth=width*.786;
                rect(wall,x,v+.005,z+h*.583,labelWidth,.092,labelInk);
                rect(wall,x,v+.011,z+h*.583,labelWidth*.911,.072,creamPaint);
                if(code%3==0)lettering(wall,code%2?"TAFFY":seed==10?"COCOA":"SWEETS",x,v+.016,z+h*.583,
                                       labelWidth*.84,.027,labelInk);
                else rect(wall,x,v+.016,z+h*.583,labelWidth*.557,.021,labelInk);
                rect(wall,x,v+.004,z+h-.029,width,.019,flora::tint(color,.748));
            }else rect(wall,x,v+.007,z+h*.68,.71*width,.027,0x887667);
            if(code%4==0)rect(wall,x,-.59,z-.023,.119,.046,creamPaint);
        }
    }
}

// Recessed entrance with weather seals, a metal threshold and back-to-back
// handles. Normalized widths keep hardware on narrower historic doors.
void doorway(double u,double width,int seed,Use use) const {
    const double half=width*.5;
    box(u,-.198,.192,width,.443,.041,0x847a71);
    box(u,-.219,2.582,width,.489,.077,iron);
    rect(wall,u,-.331,.271,width,.115,iron);
    rect(wall,u,-.328,2.531,width,.058,frame);
    rect(wall,u,-.323,.224,width,.019,0xb5aba1);
    for(int s:{-1,1}){
        const double x=u+s*.093;
        for(int k:{-1,1}){
            const double z=1.288+.267*k;
            wall.quad(pos(x-.022,-.363,z),pos(x-.022,-.242,z),
                      pos(x+.022,-.242,z),pos(x+.022,-.363,z),brass);
            const double hinge=u+s*(half-.064);
            rect(wall,hinge,-.264,z+k*.571,.079,.141,brass);
        }
        rect(wall,x,-.218,1.29,.009,.657,0xe0c79d);
    }
    if(width<1.4 || use==Closed)return;
    const double x=u+width*(seed%2?.251:-.251);
    if(centre.x< -29 && seed%3!=2){
        rect(wall,x,-.341,1.682,.328,.214,seed%2?0x304249:0x9e4738);
        lettering(wall,seed%2?"PULL":"WELCOME",x,-.322,1.689,.279,.068,creamPaint);
        for(int k=0;k<3;k++)rect(wall,x-.108+.102*k,-.32,1.496,.083,.055,
            k==0?0x445e86:k==1?0xcc9f38:0xc4c2bc);
    }else{
        rect(wall,x,-.335,1.677,.365,.456,creamPaint);
        rect(wall,x,-.329,1.809,.317,.118,seed%3==0?0x863722:0x25313a);
        lettering(wall,"OPEN",x,-.318,1.807,.258,.057,creamPaint);
        lettering(wall,"COME IN",x,-.322,1.662,.254,.043,iron);
        rect(wall,x,-.325,1.577,.253,.009,brass);
        lettering(wall,"WELCOME",x,-.322,1.518,.197,.031,iron);
    }
    if(use!=Souvenir && use!=Candy)return;
    if(centre.x< -29 && seed!=3 && seed!=8){
        salesCounter(u,width,seed);
        return;
    }
    // A deep backdrop through the glass, beyond the display wall.
    rect(wall,u,-3.211,1.714,width+.247,2.872,0x583d32);
    for(int k=-3;k<=3;k++)rect(wall,u+k*width/7.,-3.205,1.71,.043,2.839,0x382827);
    rect(wall,u,-3.173,1.724,width*.719,.893,frame);
    rect(wall,u,-3.151,1.724,width*.671,.813,0x7e9ba5);
    rect(wall,u,-3.148,1.469,width*.668,.301,0x2e5366);
    // A small souvenir illustration of the Golden Gate Bridge.
    const double halfSpan=width*.174;
    for(int s:{-1,1}){
        double a=u+halfSpan*s;
        rect(wall,a,-3.14,1.689,.055,.59,0xa73d26);
        wall.quad(pos(a,-3.139,1.982),pos(a,-3.139,1.957),
                  pos(u,-3.139,1.695),pos(u,-3.139,1.731),0xb74b34);
        wall.quad(pos(a,-3.139,1.982),pos(a,-3.139,1.96),
                  pos(a+.154*width*s,-3.139,1.591),pos(a+.154*width*s,-3.139,1.623),0xb74b34);
    }
    rect(wall,u,-3.123,1.618,width*.67,.047,0x9e3623);
    box(u,-2.74,.66,width,.432,.96,0x906447);
    rect(lit,u,-2.518,1.064,width,.022,0xc68b45);
}
// Canvas with a small catenary between the support bars. Each seam is a
// real change in profile. A single two-sided strip avoids coplanar faces.
void valance(double u,double width,double reach,RGB paint,int n) const {
    for(int i=0;i<n;i++){
        const auto tint=0xe0000000|(i%2?0xead9b2:paint);
        auto point=[&](double t,double d,double z){
            return pos(u+width*((i+t)/n-.5),d,z);
        };
        V a=point(0,.045,3.49),b=point(1,.045,3.49);
        V c=point(1,reach,2.895),d=point(0,reach,2.895);
        V e=point(0,reach,2.652),f=point(1,reach,2.652);
        V midA=point(0,.5*reach,3.169),midB=point(1,.5*reach,3.169);
        wall.quad(a,b,midB,midA,tint);
        wall.quad(midA,midB,c,d,0xe0000000|flora::tint(tint,.943));
        wall.quad(e,d,c,f,tint);
        V l=point(.207,reach,2.596),r=point(.793,reach,2.596);
        wall.quad(e,f,r,l,tint);
        wall.tri(l,r,point(.50,reach,2.584),tint);
        if(i==0)wall.tri(a,midA,point(0,.045,2.895),tint);
        if(i==0)wall.tri(midA,d,point(0,.045,2.895),tint);
        if(i==n-1)wall.tri(b,point(1,.045,2.895),midB,tint);
        if(i==n-1)wall.tri(midB,point(1,.045,2.895),c,tint);
    }
    rect(wall,u,reach+.006,2.854,width,.024,0xe0f5deb5);
    rect(wall,u,reach+.005,2.836,width,.013,0xe06d5439);
}

// Recessed menu frames, gallery panels and counter fronts vary with use.
// A dark frame and a few illuminated lines read more naturally through
// a shaded facade than a continuous bank of emissive rectangles.
void serviceWall(double width,Use use,int seed) const {
    const bool diner=use==Diner;
    const double panelWidth=width*.216;
    const double counterWidth=width*.867;
    box(0,-2.75,.68,counterWidth,.65,1.,0x725a44);
    box(0,-2.75,1.19,counterWidth+.12,.72,.08,0xc9a284);
    rect(wall,0,-2.419,.251,counterWidth,.146,iron);
    rect(lit,0,-2.413,1.12,counterWidth-.12,.017,0xd3945e);
    for(int k=0;k<int(counterWidth/.351);k++)
        rect(wall,k*.351-counterWidth*.5,-2.414,.708,.016,.771,0x43261e);
    constexpr RGB palette[]={0x865530,0x573e35,0x743825,0x483430,0x512b2c,0x43332f};
    for(int j=0;j<3;j++){
        const double u=(j-1)*width*.25;
        const int code=(seed*5+j)%6;
        const RGB tone=palette[code];
        rect(wall,u,-3.16,2.257,panelWidth+.097,1.193,iron);
        rect(wall,u,-3.122,2.257,panelWidth,1.105,diner?tone:0xa49072);
        rect(wall,u,-3.106,2.257,panelWidth-.093,1.024,diner?0x28252b:tone);
        if(diner){
            const char* heading=j==0?"FOOD":j==1?"SPECIALS":"DRINKS";
            lettering(lit,heading,u,-3.081,2.612,panelWidth*.61,.128,0xe3bf84);
            for(int k=0;k<6;k++){
                double x=panelWidth*(.336+.059*((k+code)%4));
                const double z=2.458-.119*k;
                rect(lit,u-panelWidth*.392+x*.5,-3.064,z,x,.023,0xb4976c);
                rect(lit,u+panelWidth*.333,-3.064,z,panelWidth*.087,.028,0xcca37d);
            }
        }else{
            // Abstract coastal print and a simple picture light.
            rect(wall,u,-3.073,2.049,panelWidth-.102,.591,code%2?0x466161:0x425366);
            const double shift=panelWidth*.145*(j-1);
            for(int k=0;k<10;k++){
                auto point=[&](int n){return pos(u+shift+.141*std::cos(n*pi*.2),-3.064,2.481+.141*std::sin(n*pi*.2));};
                wall.tri(pos(u+shift,-3.064,2.481),point(k+1),point(k),0xe9bd79);
            }
            for(int k=0;k<3;k++){
                const double offset=-.5*panelWidth+.072+k*(panelWidth-.144)/3.;
                const double w=(panelWidth-.144)/3.;
                wall.tri(pos(u+offset,-3.048,2.142),pos(u+offset+w*.51,-3.048,2.311+.041*((k+code)%3)),
                         pos(u+offset+w,-3.048,2.142),0x273839);
                rect(wall,u+offset+.5*w,-3.044,2.088,w,.108,0x273839);
            }
            rect(lit,u,-3.036,2.923,panelWidth*.61,.046,0xf3bc78);
        }
    }
}
