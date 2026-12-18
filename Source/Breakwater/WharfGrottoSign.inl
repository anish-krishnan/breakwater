// Original interpretation of the pre-closure sign. Its dark letter faces
// sit on a yellow sweep, with three rows of unpowered lamps in the 9.
void grottoMarquee(const Elevation& b,double length,double z){
    constexpr RGB blue=0x222b48,gold=0xefbe5f,oldGilt=0x92632b;
    double half=length*.5;
    auto lift=[&](double x){double t=x/half;return .327*t*t;};
    auto plate=[&](double u,double offset,double h){return b.pos(u,offset,z+h+lift(u));};
    for(int i=0;i<52;i++){
        double l=length*(i/52.-.5),r=l+length/52.;
        solid.quad(plate(l,-1.34,-.791),plate(l,-1.34,.769),plate(r,-1.34,.769),plate(r,-1.34,-.791),
                   i%13==0?0xdeb65c:0xf6cf6c);
        solid.quad(plate(l,-1.512,.769),plate(r,-1.512,.769),plate(r,-1.34,.769),plate(l,-1.34,.769),0xae8738);
        solid.quad(plate(l,-1.34,-.791),plate(r,-1.34,-.791),plate(r,-1.512,-.791),plate(l,-1.512,-.791),oldGilt);
        solid.quad(plate(l,-1.512,-.791),plate(r,-1.512,-.791),plate(r,-1.512,.769),plate(l,-1.512,.769),0x625c4c);
        for(int s:{-1,1}){
            double y=.753*s;
            solid.quad(plate(l,-1.322,y-.013),plate(l,-1.322,y+.013),plate(r,-1.322,y+.013),plate(r,-1.322,y-.013),oldGilt);
        }
    }
    // Optical spacing uses the wider capital F and G. Each character
    // follows the original rise of the support at the ends.
    constexpr std::string_view word="Fishermen's Grotto";
    constexpr auto face=print::Western;
    double em=print::measure(word,face,.016),scale=(length-6.31)/em;
    double pen=-.5*em*scale;
    for(size_t i=0;i<word.size();++i){
        double w=print::metrics[face][print::cell(word[i])].advance*scale,x=pen+w*.5;
        if(word[i]!=' '){
            double cap=(i==0 || word[i]=='G')?1.647:1.391;
            const V c=plate(x,-1.295,-.525+cap*.5);
            const auto ch=word.substr(i,1);
            print::run(printLayer,c,b.axis,ch,w,cap,0x36ffdc78,face,0.,V(0,0,1));
            print::relief(printLayer,c+b.face*.017,b.axis,ch,w,cap,blue,false,face,0.,.083,&solid);
        }
        pen+=scale*print::advance(face,word[i],i+1<word.size()?word[i+1]:0,.016);
    }
    for(int s:{-1,1}){
        double u=(half-1.102)*s;
        b.box(u,-1.272,z,2.329,.277,3.311,blue);
        for(int side:{-1,1}){
            b.box(u+side*1.133,-1.121,z,.052,.079,3.332,oldGilt);
            b.box(u,-1.122,z+side*1.639,2.322,.078,.044,oldGilt);
        }
        for(int j:{-1,1}){
            auto at=[&](int k){
                double a=k*.2618,r=.217*(1.-k/48.);
                return plate(s*(half-2.703+r*std::cos(a)),-1.302,j*(.374+r*std::sin(a)));
            };
            for(int i=0;i<38;i++)hardware.pole(at(i),at(i+1),.023,oldGilt,4);
        }
        if(s>0){
            // Original maritime artwork on a salt-faded panel.
            b.rect(solid,u,-1.101,z,2.204,3.17,0x87acb5);
            b.rect(solid,u,-1.095,z-1.151,2.205,.867,0x2d5070);
            b.rect(solid,u,-1.089,z-1.431,2.205,.323,0x704f39);
            const auto p=[&](double x,double y){return b.pos(u+x,-1.047,z+y);};
            solid.quad(p(-.561,-1.236),p(-.143,.565),p(.23,.585),p(.537,-1.15),0xb03924);
            solid.tri(p(-.38,.95),p(.045,1.447),p(.462,1.038),0x8b2716);
            solid.quad(p(-.198,.565),p(-.22,.967),p(.176,1.025),p(.253,.571),0xd0ae83);
            auto line=[&](double x,double y,double a,double d,double radius,RGB c){
                hardware.pole(p(x,y)+b.face*.039,p(a,d)+b.face*.039,radius,c,6);
            };
            for(int t:{-1,1}){
                line(t*.236,-1.281,t*.315,-1.106,.076,blue);
                line(t*.247,-1.32,t*.414,-1.331,.068,blue);
            }
            line(-.429,.967,.433,1.074,.052,0x642a24);
            line(.216,-.63,.844,1.203,.025,0x2a2521);
            line(.844,1.203,.853,-.699,.011,0xe5d9b2);
            line(-.11,.348,.38,-.01,.107,0xb0371a);
            line(.36,-.008,.47,-.029,.063,0xe7b581);
            continue;
        }
        print::text(printLayer,b.pos(u-.798,-1.086,z+1.088),b.axis,"No",.527,.376,gold,false,print::Western,.011);
        b.rect(solid,u-.798,-1.082,z+.856,.489,.029,gold);
        auto digit=[&](int i,double r,double d){
            if(i<=40){
                double a=i*pi/20.;
                return b.pos(u+.164+(.588+r)*std::cos(a),d,z+.539+(.723+r)*std::sin(a));
            }
            double a=(i-40)*pi/39.;
            return b.pos(u-.021+(.773+r)*std::cos(a),d,z+.539-(1.821+r)*std::sin(a));
        };
        for(int k=0;k<66;++k){
            solid.quad(digit(k,-.185,-1.056),digit(k,.185,-1.056),digit(k+1,.185,-1.056),digit(k+1,-.185,-1.056),gold);
            for(int ring:{-1,1})
                hardware.pole(digit(k,ring*.186,-1.048),digit(k+1,ring*.186,-1.048),.025,oldGilt,5);
            if(k>38&&k<43)continue;
            for(int row=-1;row<=1;row++){
                V lamp=digit(k,.107*row,-1.043);
                hardware.pole(lamp,lamp+b.face*.043,.039,(k+row*5)%13?0xffecae:0xb89155,6);
            }
        }
    }
}
