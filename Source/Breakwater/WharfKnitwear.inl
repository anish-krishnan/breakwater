// The side street cases are 118 mm deep. A shirt mounted on the
// backboard has at most 61 mm of relief before reaching the glass.
// Reuse the cloth material and city print atlas for all display stock.
void folded(double u,double v,double base,double width,RGB dye,int count,int code) const {
    const bool nearGlass=v>0. && v<.23;
    const double pitch=.057,top=base+count*pitch,back=v-(nearGlass?.071:.32);
    auto fabric=[](RGB color,double tint){return 0xe0000000|flora::tint(color,tint);};
    const auto dark=fabric(dye,.43);
    rect(wall,u,v-.019,(top+base)*.5,width*.934,top-base,dark);
    // The folded end is a compressed oval in section. Pack almost
    // flat at the bottom of the pile and let the last shirt relax.
    for(int j=0;j<count;j++){
        const int key=code*7+19*j;
        const double x=u+.009*std::sin(key*1.351),y=v+.007+.007*std::cos(key*.724);
        const double z=base+j*pitch,half=width*(.462+.031*std::sin(4.737*key));
        const RGB tone=(j+1==count && code%4==0)?cotton[(code+7)%16]:dye;
        auto turnEnd=[&](int dir,int level){
            const double a=level*pi*.5;
            const double corner=level==1?0.:.006;
            const double wave=.0031*std::sin(key+2.125*dir);
            const double end=x+dir*(half-corner);
            const double lift=level==1?.027+wave:level==0?-.001:.058+wave;
            const double depth=y-.019*(1.-std::sin(a))+.004*dir*std::sin(3.51*key);
            const auto n=(face*(.42+std::sin(a))+axis*(dir*.253)+V(0,0,-.88*std::cos(a))).unit();
            const double lightness=(level==0?.46:level==1?1.01:.866)+dir*wave*17;
            return Vertex{pos(end,depth,z+lift),n,fabric(tone,lightness)};
        };
        auto a=turnEnd(-1,0),b=turnEnd(-1,1),c=turnEnd(-1,2);
        auto d=turnEnd(1,0),e=turnEnd(1,1),f=turnEnd(1,2);
        wall.data.insert(wall.data.end(),{a,b,e,a,e,d,b,c,f,b,f,e});
        // Bend the end into the side seam. Deep, recessed stacks use
        // shared side panels so their hidden halves cost two quads.
        if(nearGlass){
            const V l=pos(x-half+.005,back,z+.04),r=pos(x+half-.005,back,z+.04);
            const V drop(0,0,.039),rise(0,0,.017);
            wall.quad(l+rise,c.pos,b.pos,a.pos,fabric(tone,.693));
            wall.tri(a.pos,l-drop,l+rise,fabric(tone,.586));
            wall.quad(e.pos,f.pos,r+rise,d.pos,fabric(tone,.764));
            wall.tri(d.pos,r+rise,r-drop,fabric(tone,.612));
        }
        if(j+1==count){
            wall.quad(c.pos,pos(x-half+.005,back,top),pos(x+half-.005,back,top),f.pos,fabric(tone,1.04));
            if(nearGlass || code%3==0){
                const double p=x+width*(code%2?.199:-.207);
                const RGB tag=(code%3==2?0xb74e36:code%3?0x363430:0xdcd6cc);
                rect(wall,p,y+.009,z+.029,.046,.034,tag);
                if(nearGlass)wharf::print::text(printLayer,pos(p,y+.011,z+.029),axis,
                    code%3==0?"S":code%3==1?"M":"XL",.033,.018,code%3?creamPaint:iron,false,wharf::print::Grotesk);
            }
        }
    }
    if(!nearGlass)for(int i:{-1,1}){
        const double x=u+i*width*.445;
        const V l=pos(x,v-.018,base),r=pos(x,v-.018,top);
        const V shift=face*(back-v+.018);
        if(i>0)wall.quad(l,r,r+shift,l+shift,dark);
        else wall.quad(l+shift,r+shift,r,l,dark);
    }
}

void sweatshirt(double u,double v,double hem,int code,bool hood=true) const {
    namespace type=wharf::print;
    const bool close=v>0.;
    const int style=(code/5+code)%7;
    const auto dye=cotton[code%16];
    auto knit=[](RGB color,double tint){return 0xe0000000|flora::tint(color,tint);};
    auto ink=[&](double tint){return knit(dye,tint);};
    const double t=.629+.02*(code%3),tilt=.008*std::cos(code*7.51);
    auto pt=[&](double x,double z,double d){return pos(u+x,v+d,hem+z);};
    auto card=[&](double x,double z,double w,double h,RGB color,double d){
        rect(wall,u+x,v+d,hem+z,w,h,color);
    };
    auto strip=[&](Vertex a,Vertex b,Vertex c,Vertex d,int dir){
        if(dir>0)wall.data.insert(wall.data.end(),{a,b,c,a,c,d});
        else wall.data.insert(wall.data.end(),{a,c,b,a,d,c});
    };
    // One cut panel with a scooped neck, gathered waistband and rolled
    // side seams. Hold the centre of the chest flat under the print.
    const int cols=close?8:4;
    const double stations[]={.006,.054,.116,.216,t-.141,t-.091,t};
    auto cloth=[&](int i,int j){
        const double q=2.*i/cols-1.,amplitude=std::abs(q),wave=std::sin(7.02*q+3.72*code+j*.561);
        const double x=q*(j<2?.175:j==2?.201:j==3?.194:j==4?.211:.209)+.005*wave;
        const double shoulder=amplitude>.5?(amplitude-.5)*.118:.059*(1.-4*q*q);
        const double z=stations[j]+tilt*q+(j==6?-shoulder:j<3?.007*wave:0.);
        const bool printed=j>=3 && j<=5;
        const double d=amplitude==1.?-.009:printed?.031:.022+.012*wave;
        const double roll=amplitude==1.?1.714*q:.224*std::sin(10.64*q+code*2.14+j*.57);
        const auto normal=(face+axis*roll+V(0,0,j==0?-.87:j==1?.376:j==6?.654:.077*wave)).unit();
        const double shade=(j<2?.761:j==6?.861:.971)+wave*.104-amplitude*amplitude*.081;
        return Vertex{pt(x,z,d),normal,ink(shade)};
    };
    for(int i=0;i<cols;i++)for(int j=0;j<6;j++){
        if(!close && (j==1 || j==4))continue;
        int end=j+(!close && (j==0 || j==3)?2:1);
        strip(cloth(i,j),cloth(i,end),cloth(i+1,end),cloth(i+1,j),1);
    }
    if(close){
        // Coverstitched hem and two short gather creases tumbling into
        // the ribbing. Their tips turn away into the panel.
        for(int k=0;k<cols;k++){
            const auto a=cloth(k,1).pos+face*.002,b=cloth(k+1,1).pos+face*.002;
            wall.quad(a,a+V(0,0,.004),b+V(0,0,.004),b,ink(.533));
        }
    }
    const double rail=hem>1.6?2.634:2.363;
    card(0,(t+rail-hem)*.5,.014,rail-hem-t,brass,-.031);
    const auto cuff=style==2 || style==5?cotton[(code+6)%16]:dye;
    const auto sample=code%16;
    const RGB thread=(sample==2 || sample==8 || sample>=12)?0x203143:0xe8dfcd;
    for(int s:{-1,1}){
        // Roll each sleeve over a round shoulder. Rib-knit cuffs hang at
        // slightly different heights, and the short sleeves angle out.
        auto sleeve=[&](int i,int j){
            const double a=i*pi/(close?4.:2.);
            const double bend=hood?.012*std::sin(j*1.05):-.027*(j/4.);
            const double taper=hood?(j==0?.046:j==1?.049:j==2?.059:.067):.067;
            const double x=.222+taper*std::cos(a)+bend;
            const double fall=hood?.021+s*tilt:t-.263+.032*std::cos(a);
            const double z=fall+(t-.087-fall)*(j==0?0.:j==1 && hood?.093:j*.25);
            const double edge=std::cos(a);
            const double raise=-.051*edge*j*.25;
            const double d=-.026+(.041+.011*std::cos(j*3.19+s)+.008*std::sin(3*a+j))*std::sin(a);
            const auto n=(face*(.19+std::sin(a))+axis*(s*edge)+V(0,0,j==4?.497:j%2?.123:-.14)).unit();
            return Vertex{pt(s*x,z+raise,d),n,knit(cuff,j==0?.591:j==1?.811:j==2?.946:1.021)};
        };
        for(int i=0;i<(close?4:2);i++)for(int j=0;j<4;j+=close?1:2){
            const int end=j+(close?1:2);
            strip(sleeve(i,j),sleeve(i,end),sleeve(i+1,end),sleeve(i+1,j),-s);
        }
        auto patch=[&](V a,V b,V c,V d,RGB color){
            if(s==1)wall.quad(a,b,c,d,color);else wall.quad(d,c,b,a,color);
        };
        auto p=[&](double x,double z,double d){return pt(x*s,t+z,d);};
        // Rounded hood turned inside out above the neck tape.
        if(hood){
            if(close){
                for(int j=0;j<3;j++){
                    const V a=sleeve(j,1).pos+face*.002,b=sleeve(j+1,1).pos+face*.002;
                    const V rise(0,0,.005);
                    patch(b,b+rise,a+rise,a,knit(cuff,.538));
                }
                // Patch the rolled shoulder and add soft bunching where
                // the armhole meets the drop from the display hanger.
                auto a=sleeve(0,4),b=sleeve(1,4),c=sleeve(2,4),d=sleeve(3,4);
                auto peak=Vertex{p(.167,-.031,-.011), (face+V(0,0,.7)).unit(),ink(.869)};
                if(s==1){
                    wall.tri(a.pos,b.pos,peak.pos,ink(.79));
                    wall.tri(b.pos,c.pos,peak.pos,ink(.882));
                    wall.tri(c.pos,d.pos,peak.pos,ink(.921));
                }else{
                    wall.tri(b.pos,a.pos,peak.pos,ink(.79));
                    wall.tri(c.pos,b.pos,peak.pos,ink(.882));
                    wall.tri(d.pos,c.pos,peak.pos,ink(.921));
                }
                for(int j=0;j<3;j++){
                    const double dz=.252+j*.051+.024*s+.017*std::sin(code+j*4.26);
                    const V a0=pt(.142*s,dz+.043,.037);
                    const V b0=pt(.181*s,dz,.026);
                    const V c0=pt(.172*s,dz+.029,.028);
                    if(s>0)wall.tri(a0,c0,b0,ink(.864));
                    else wall.tri(a0,b0,c0,ink(.864));
                }
            }
            constexpr double x[]={0,.081,.126,.142,.073,0};
            constexpr double h[]={.136,.116,.084,.004,-.036,-.065};
            auto roll=[&](int i,double scale){return p(x[i]*scale,(h[i]-.031)*scale+.031,
                            .009-.163*h[i]+(scale<1?.016:0.));};
            for(int i=0;i<5;i++){
                auto a=roll(i,1.),b=roll(i+1,1.),c=roll(i+1,.716),d=roll(i,.716);
                patch(d,a,b,c,ink(i<2?1.16:.91));
                if(s>0)wall.tri(p(.0,.034,-.013),d,c,ink(.379+i*.055));
                else wall.tri(p(.0,.034,-.013),c,d,ink(.379+i*.055));
            }
            const auto start=p(.067,-.025,.044);
            const auto end=p(.076+tilt,-.137+s*tilt,.045);
            patch(end,start,start+axis*(s*.005),end+axis*(s*.005),0xf1e4cc);
            card(.079*s,-.139+s*tilt+t,.006,.018,0x806e58,.047);
            patch(pt(0,.085,.038),pt(0,.194,.041),pt(.081*s,.192,.041),pt(.139*s,.101,.038),ink(.883));
            patch(pt(.136*s,.1,.039),pt(.08*s,.192,.042),pt(.089*s,.192,.042),pt(.146*s,.1,.039),ink(.616));
        }else{
            auto collar=[&](int i,double scale){
                return p(.109*i*.25*scale,(-.064+.004*i*i)*scale,.038);
            };
            for(int i=0;i<4;i++){
                patch(collar(i,1.),collar(i,.78),collar(i+1,.78),collar(i+1,1.),knit(cuff,.756));
                if(s>0)wall.tri(p(0,0,-.026),collar(i+1,.78),collar(i,.78),ink(.354));
                else wall.tri(p(0,0,-.026),collar(i,.78),collar(i+1,.78),ink(.354));
            }
        }
    }
    #include "WharfScreenprint.inl"
}
