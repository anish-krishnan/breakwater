// Public exterior photographs of 145 Jefferson show a broad arched fanlight,
// metal rails, stone trim and a dark canopy. The layout uses the surviving
// building as the frame for newer signs. No historical tenant logos.
void fanlight(double width,RGB trim) const {
    const double span=width-1.71,base=8.452,rise=3.061;
    rect(wall,0,.062,6.94,span,3.095,0x274852);
    rect(glazing,0,.106,6.94,span,3.095,0x95abbd);
    for(int k:{-1,1})box(k*(span*.5+.124),.153,6.934,.244,.322,3.16,trim);
    arch(0,.356,base,span,rise,.259,trim);
    arch(0,.412,base,span-.166,rise-.083,.089,iron);
    for(int k=0;k<20;k++){
        auto arcPoint=[&](int j,double v){
            double a=pi*j/20.;
            return pos(span*.5*std::cos(a),v,base+rise*std::sin(a));
        };
        wall.tri(pos(0,.066,base),arcPoint(k,.066),arcPoint(k+1,.066),0x294959);
        glazing.tri(pos(0,.111,base),arcPoint(k+1,.111),arcPoint(k,.111),0x95abbd);
    }
    for(int k=-4;k<=4;k++){
        double f=k*.2,h=rise*std::sqrt(1.-f*f);
        box(f*span*.5,.156,base+.5*(h-3.135),.067,.177,h+3.135,iron);
    }
    box(0,.196,base,span+.324,.263,.132,iron);
    for(double dz:{1.042,2.076})
        box(0,.158,base+dz,span*std::sqrt(1.-dz*dz/(rise*rise)),.143,.066,iron);
    box(0,.261,base+rise+.076,.386,.428,.518,stone);
    // The transom ends behind the fascia.
    box(0,.236,5.386,width-.91,.452,.101,0x244943);
}
void railing(double width,int seed) const {
    const int n=std::max(1,int((width-1.)/.187));
    const double span=width-1.017;
    box(0,.284,5.417,span+.12,.782,.093,0x756a5b);
    for(double z:{5.534,6.186,6.414})box(0,.623,z,span,.066,.061,0x303537);
    for(int k=0;k<=n;k++){
        double x=(double(k)/n-.5)*span;
        rect(wall,x,.622,5.951,k%7?.034:.063,.98,iron);
        if((k+seed)%2==0){
            wall.quad(pos(x,.628,6.184),pos(x-.062,.628,6.285),
                      pos(x,.628,6.391),pos(x+.062,.628,6.285),iron);
        }
    }
    for(int s:{-1,1}){
        double u=s*.5*span;
        box(u,.297,6.412,.066,.656,.06,iron);
        box(u,.624,5.95,.086,.086,1.057,iron);
        box(u,.307,10.192,.071,.379,.483,iron);
        box(u,.518,10.276,.207,.177,.346,iron);
        rect(lit,u,.617,10.288,.166,.248,0xf4c988);
    }
}
// The full name, arched entrance, and cone display follow the 2026 leasing
// photo. Exact trim style and available products are illustrative.
void confectioner(double width,RGB cocoa) const {
    box(0,.195,4.061,width-.152,.392,1.089,cocoa);
    for(int s:{-1,1}){
        rect(wall,0,.403,4.061+s*.483,width-.281,.027,brass);
        rect(wall,0,.406,4.061+s*.438,width-.352,.014,0xeab776);
    }
    wharf::print::text(printLayer,pos(0,.444,4.228),axis,"SAN FRANCISCO CHOCOLATE STORE",
                       width-.81,.429,creamPaint,true,wharf::print::Book,.016);
    lettering(wall,"ICE CREAM    -    TAFFY    -    HAND DIPPED CHOCOLATE",0,.424,3.812,
              width-1.31,.133,creamPaint);
    double door=-.18*(width-2.4);
    for(int s:{-1,1}){
        double u=door+1.402*s;
        box(u,.128,1.266,.313,.393,2.247,stone);
        box(u,.144,2.321,.398,.501,.164,grout);
        box(u,.158,.39,.408,.51,.458,grout);
        for(int k=0;k<6;k++)rect(wall,u,.334,.648+k*.266,.31,.016,grout);
    }
    arch(door,.331,2.379,2.512,.889,.232,stone);
    box(door,.266,3.321,.291,.312,.378,grout);
    // Display models with three rounded scoops and a waffle-cone silhouette.
    for(int j=0;j<3;j++){
        const double first=door+1.2,step=(width*.5-.09-first)*.25;
        double x=first+(1.5+j)*step,z=1.624+.135*(j%2);
        auto p=[&](double a,double b,double d){return pos(x+a,-.257+d,z+b);};
        wall.tri(p(0,-.871,0),p(-.276,0,0),p(.276,0,0),0xde9b4e);
        for(int k=1;k<6;k++){
            double f=k/6.;
            rect(wall,x,-.246,z-.871+.871*f,.552*f,.018,0x9e5425);
        }
        for(int k=0;k<3;k++){
            const RGB scoop[]={0x753b22,0xf0cea1,0xd77b7a};
            const double a=k==2?0:k?-.127:.127,b=k==2?.302:.087;
            for(int q=0;q<12;q++){
                auto ring=[&](int i){return p(a+.187*std::cos(pi*i/6.),b+.181*std::sin(pi*i/6.),.024+k*.014);};
                wall.tri(p(a,b,.108+k*.012),ring(q+1),ring(q),scoop[(k+j)%3]);
            }
        }
        rect(wall,x,-.136,z-.763,.501,.211,cocoa);
        lettering(wall,j==0?"TAFFY":j==1?"ICE CREAM":"FUDGE",x,-.126,z-.763,.414,.079,creamPaint);
    }
}
