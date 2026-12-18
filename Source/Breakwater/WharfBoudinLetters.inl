// The entrance sign stands on the projecting canopy. Only the waterfront
// elevation has the large rooftop letters. Make both in rolled metal with
// a raised white outline. Outlines form continuous counters and junctions.
auto channelSign=[&](bool streetSide){
    const V origin=streetSide?p(door,1.893,4.939):p(door,-depth-.574,10.783);
    const V axis=streetSide?right:right*-1.,out=up.cross(axis);
    const double h=streetSide?.893:2.071;
    auto at=[&](double u,double v,double z){return origin+(axis*u+out*v+up*z)*h;};
    if(!streetSide)for(double z:{-.281,.32})
        solid.box(at(0,-.234,z),5.464*h,.105,.105,steel);
    constexpr double starts[]={-2.464,-1.549,-.596,.367,1.288,1.74};
    for(int i=0;i<6;i++){
        const double x=starts[i];
        for(int j=0;j<(i==4?1:2);j++){
            double support=x+(j?.601:.132);
            solid.pole(at(support,-.117,-.624),at(support,-.117,streetSide?-.377:.35),h*.028,0x59383132,5);
            if(!streetSide)solid.pole(at(support,-.172,.302),at(support,-.939,-.482),.041,steel,5);
        }
        // Four edges in section. The outer rim is dark red, inset channel
        // is ivory and the broad face is vermilion glass. A roof sign needs
        // substantially deeper returns than a canopy sign.
        auto offset=[&](int layer){
            return layer==0||layer==1?0.:layer==2?.027:.069;
        };
        auto glyph=[&](int layer,double u,double z){
            double d=layer==0?-.213:layer==1?0.:layer==2?.003:.014;
            return at(x+u,d,z-.5);
        };
        auto join=[&](int layer,V a,V b,V c,V d){
            if(layer==2)glow.quad(a,b,c,d,0xffdb9b);
            else solid.quad(a,b,c,d,layer==1?0x65882126:0x66b52525);
        };
        // B, D and O follow one continuous perimeter. The B has two
        // independent counters, each ending at its side of the waist.
        if(i==0 || i==1 || i==3){
            const bool split=i==0,oval=i==1;
            const double w=oval?.803:split?.742:.773;
            auto point=[&](int k,int part,bool hole,int layer){
                double shrink=offset(layer);
                int n=oval?28:14;
                double angle=(k*1./n-.5)*(oval?2.*pi:pi);
                double center=split?.25+.5*part:.5,ry=split?.25:.5;
                double rx=oval?w*.5:split?.33:.437;
                double delta=hole?.228-shrink:shrink;
                double edgeV=hole&&split?.185-shrink:delta;
                if(split && k==(part?0:n))edgeV=hole?.108-shrink:0.;
                if(split && part==1)rx-=.038;
                auto smooth=[](double v){return std::copysign(std::pow(std::abs(v),.781),v);};
                double u=(oval?w*.5:split?.412:.336)+(rx-delta)*smooth(std::cos(angle));
                return glyph(layer,u,center+(ry-edgeV)*smooth(std::sin(angle)));
            };
            int n=oval?28:14;
            for(int part=0;part<=(split?1:0);part++){
                for(int k=0;k<n;k++){
                    for(bool hole:{false,true})for(int layer=1;layer<=3;layer++)
                        join(layer,point(k,part,hole,layer-1),point(k+1,part,hole,layer-1),
                                   point(k+1,part,hole,layer),point(k,part,hole,layer));
                    solid.quad(point(k,part,false,3),point(k+1,part,false,3),
                               point(k+1,part,true,3),point(k,part,true,3),0x66c02d28);
                }
                if(oval)continue;
                auto waist=[&](int layer,bool hole,int k){
                    const double shrink=offset(layer);
                    const double dx=hole?.226-shrink:shrink;
                    const double dz=split&&k==(part?0:n)?(hole?.108-shrink:0.):hole?(split?.185:.228)-shrink:shrink;
                    return glyph(layer,dx,(k==0?dz:(split?.5:1.)-dz)+part*.5);
                };
                for(int k:{0,n}){
                    const bool innerSeam=split&&k==(part?0:n);
                    for(bool hole:{false,true}){
                        if(innerSeam&&!hole)continue;
                        for(int layer=1;layer<=3;layer++)
                            join(layer,point(k,part,hole,layer-1),waist(layer-1,hole,k),
                                       waist(layer,hole,k),point(k,part,hole,layer));
                    }
                    solid.quad(point(k,part,false,3),waist(3,false,k),waist(3,true,k),point(k,part,true,3),0x66c02d28);
                }
                for(bool hole:{false,true})for(int layer=1;layer<=3;layer++)
                    join(layer,waist(layer-1,hole,0),waist(layer-1,hole,n),waist(layer,hole,n),waist(layer,hole,0));
                solid.quad(waist(3,false,0),waist(3,false,n),waist(3,true,n),waist(3,true,0),0x66c02d28);
            }
        }else if(i==5){
            // Offset the outer four corners and both inside mitres as a
            // single contour. Joining three bars creates diagonal spikes.
            auto point=[&](int k,int layer){
                const double d=offset(layer);
                double u=0.,z=0.;
                switch(k%5){
                case 0:u=d;z=d;break;
                case 1:u=d;z=1.-d;break;
                case 2:u=.232-.59*d;z=1.-d;break;
                case 3:u=.551+d;z=.426-3.86*d;break;
                default:u=.551+d;z=1.-d;break;
                }
                return k%10>=5?glyph(layer,.793-u,1.-z):glyph(layer,u,z);
            };
            for(int k=0;k<10;k++)for(int j=1;j<=3;j++)
                join(j,point(k,j-1),point(k+1,j-1),point(k+1,j),point(k,j));
            for(int start:{0,5}){
                auto q=[&](int k){return point(k+start,3);};
                solid.quad(q(0),q(1),q(8),q(9),0x66c02d28);
                solid.tri(q(1),q(2),q(8),0x66c02d28);
            }
            solid.quad(point(2,3),point(3,3),point(7,3),point(8,3),0x66c02d28);
        }else{
            const int steps=i==2?18:1;
            auto point=[&](int k,bool inside,int layer){
                const double d=offset(layer),a=inside?.249-d:d;
                if(i==2){
                    if(k==0||k==steps)return glyph(layer,k?.791-a:a,1.-d);
                    const double t=pi+(k-1)*pi/16.;
                    return glyph(layer,.3955+(.3955-a)*std::cos(t),.363+(.363-a)*std::sin(t));
                }
                return glyph(layer,a,k?1.-d:d);
            };
            for(int k=0;k<steps;k++){
                for(bool side:{false,true})for(int layer=1;layer<=3;layer++)
                    join(layer,point(k,side,layer-1),point(k+1,side,layer-1),
                               point(k+1,side,layer),point(k,side,layer));
                solid.quad(point(k,false,3),point(k+1,false,3),point(k+1,true,3),point(k,true,3),0x66c02d28);
            }
            for(int k:{0,steps})for(int layer=1;layer<=3;layer++)
                join(layer,point(k,false,layer-1),point(k,true,layer-1),
                           point(k,true,layer),point(k,false,layer));
        }
    }
};
channelSign(true);
channelSign(false);
