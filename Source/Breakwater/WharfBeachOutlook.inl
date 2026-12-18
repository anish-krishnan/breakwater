// Continuations beyond the two junctions. These silhouettes use the
// existing unbaked terrain material. All dimensions are metres. Preserve
// the street widths and rail position at the edge of the playable area.
namespace outlook {
inline void beachDistance(Mesh& m){
    constexpr RGB stripe=0xd5cfc4,black=0x293338,frame=0x64696a;
    auto floor=[&](double x,double z,double end,double h,double left,double right,RGB col){
        m.quad({x,left,z},{end,left,h},{end,right,h},{x,right,z},col);
    };
    for(double d:{-1.,1.}){
        const double z=d<0?.84:.17;
        // The street slab runs out to +/-264 m, but the pavement on
        // its north side stops at the Mason and Jones building lines.
        double a=d*155.,b=d*264.;
        floor(a,z+.144,b,z+.144,90.838,98.,0x90897c);
        floor(a,z+.155,b,z+.155,97.672,98.013,curb);
        m.quad({a,98.,z},{b,98.,z},{b,98.,z+.15},{a,98.,z+.15},curb);
        for(int i=0;i<32;i++){
            const double x=a+i*d*3.392;
            floor(x,z+.15,x+.063,z+.15,92.28,97.67,0x8d857c);
        }
        floor(a,z+.018,b,z+.018,98.01,98.181,0x3e4142);
        floor(a,z+.016,b,z+.016,110.624,110.799,0x404345);
        for(int i=0;i<12;i++){
            const double x=a+d*(2.32+9.*i);
            floor(x,z+.031,x+3.101*d,z+.031,104.88,105.102,0xc69b57);
        }
        for(int i=0;i<14;i++){
            const double x=a+d*(7.2+i*7.381);
            floor(x,z+.022,x+.117,z+.022,99.702,100.311,stripe);
            floor(x-.5,z+.024,x+.5,z+.024,100.177,100.312,stripe);
        }
        const double lane=d<0?107.941:107.54;
        floor(a,z+.021,b,z+.021,lane-.081,lane+.081,stripe);
    }
    // Continue the eastbound F line past Powell and Stockton. Straight
    // rails lead into the Embarcadero junction, not down the lane centre.
    for(double s:{-1.,1.}){
        double y=109.06+s*.718;
        floor(264.,.211,438.,.303,y-.116,y+.116,black);
        floor(438.,.303,574.,.452,y-.116,y+.116,black);
        floor(264.,.222,438.,.314,y-.081,y-.013,0x838381);
    }
    for(double x:{280.1,306.7,426.7,450.6}){
        double z=x<350.?.272:.325;
        for(int j=0;j<11;j++)floor(x,z,x+3.23,z,99.61+j*.984,100.044+j*.984,stripe);
    }
    for(int i=0;i<12;i++){
        double x=164.+i*29.57;
        V foot(x,111.317,.278),top(x,111.317,6.882);
        strip(m,foot,top,.164,polePaint);
        strip(m,top,top+V(0,-4.034,-.127),.102,polePaint);
        strip(m,top-V(0,0,1.04),top-V(0,2.43,.086),.062,polePaint);
        V pivot(x,109.06,5.873);
        strip(m,top-V(0,2.224,.026),pivot,.072,polePaint);
        if(i>0)strip(m,pivot,pivot-V(29.57,0,0),.063,frame);
        if(i%2==0){
            V post(x,97.294,7.876);
            strip(m,{x,97.294,.282},post,.145,0x526466);
            strip(m,post,post+V(0,3.644,.18),.11,0x526466);
            m.box(post+V(0,3.377,.192),.379,1.141,.174,0x455051);
        }
    }
    // Hotel Zephyr drop-off bays and taller street-side trees toward
    // the Kirkland Division. Keep the first approach free of parked props.
    for(double x:{172.3,178.9,191.7,200.34,217.07,231.1,242.13,250.14,277.5})
        shadeTree(m,{x,96.623,.294},static_cast<int>(x)+11,.957);
    for(double x:{165.34,177.65,183.28,191.12,198.21,205.41})
        shadeTree(m,{x,112.516,.312},static_cast<int>(x)+5,1.14);
    for(double x:{-174.1,-186.9,-208.4,-224.5,-238.6,-248.1,-261.1})
        shadeTree(m,{x,96.47,1.02},int(-x)+7);
    for(double x:{-183.24,-201.2,-213.75,-232.1,-239.9,-254.2})
        shadeTree(m,{x,112.871,1.02},int(-x)+9);
    for(int j=0;j<8;j++){
        shadeTree(m,{307.24+j*16.9,112.44,.301},j+4,.9);
        if(j%2==1)shadeTree(m,{490.16+j*12.1,112.676,.427},j+3,1.264);
    }
    // A row of street trees and canopies above the hotel entrance.
    // Break up the backs of the blocks with awnings, fascia and raised caps.
    for(int i=0;i<2;i++){
        double x=i?-222.49:222.53,y=113.135,w=i?34.09:71.6;
        m.box({x,y,3.724},w,1.264,.293,0x837262);
        m.box({x,y-.548,3.341},w,.277,.549,i?0x544442:0x3a4b54);
        for(int j=i?-2:-5;j<=(i?2:5);j++){
            double u=x+6.414*j;
            m.box({u,y-.514,1.942},.353,.361,3.477,0x6f6758);
            m.box({u,y-.531,3.657},5.77,.421,.127,0xd7c8af);
        }
    }
    // Shaped rear caps, wrapped quarter windows and inset lamps on
    // parked silhouettes beyond the playable end of the pavement.
    auto sedan=[&](V p,int code){
        constexpr RGB paint[]={0x5b6468,0xc8bdb1,0x46627d,0x8c3e32,0x626b74,0xe4ded0,0x2d3439};
        constexpr RGB window=0x2d3b41;
        const RGB color=paint[code%7];
        const bool wagon=code%3==0;
        const double h=wagon?1.647:1.448;
        const double sign=p.x<0?-1.:1.;
        auto at=[&](double x,double y,double z){return p+V(sign*x,y,z);};
        auto tint=[&](double k){
            RGB col=0;
            for(int shift:{0,8,16})
                col|=RGB(std::min(255.,((color>>shift)&255)*k))<<shift;
            return col;
        };
        const double xs[]={-2.204,-2.113,-1.748,-1.427,wagon?-1.212:-.693,.677,1.439,2.034,2.194};
        const double widths[]={.651,.837,.897,.912,.89,.887,.9,.806,.611};
        const double heights[]={.807,.926,.986,1.012,h,h+.017,.948,.831,.717};
        auto edge=[&](int k,double side,int tier){
            if(tier==0)return at(xs[k],side*widths[k]*.868,.226);
            if(tier==1)return at(xs[k],side*widths[k],.413);
            if(tier==2)return at(xs[k],side*widths[k],std::min(.871,heights[k]-.062));
            return at(xs[k],side*widths[k]*((k==4||k==5)?.82:.956),heights[k]);
        };
        for(int k=0;k<8;k++){
            for(int side:{-1,1}){
                for(int tier=0;tier<3;tier++){
                    RGB ink=tier==0?tint(.61):tier==1?color:
                       (k==3||k==4||k==5)?window:tint(1.14);
                    m.quad(edge(k,side,tier),edge(k,side,tier+1),
                           edge(k+1,side,tier+1),edge(k+1,side,tier),ink);
                }
            }
            m.quad(edge(k,-1,3),edge(k,1,3),edge(k+1,1,3),edge(k+1,-1,3),
                   k==3||k==5?0x455762:tint(1.097));
        }
        m.quad(edge(0,-1,0),edge(0,1,0),edge(0,1,3),edge(0,-1,3),color);
        m.quad(at(-2.229,-.669,.267),at(-2.229,.669,.267),
               at(-2.229,.661,.377),at(-2.229,-.661,.377),black);
        m.quad(at(-2.231,-.243,.419),at(-2.231,.243,.419),
               at(-2.231,.243,.644),at(-2.231,-.243,.644),0x434949);
        m.quad(at(-2.247,-.177,.466),at(-2.247,.177,.466),
               at(-2.247,.177,.619),at(-2.247,-.177,.619),0xcecab7);
        m.quad(at(-2.16,-.917,.026),at(-2.16,.917,.026),at(2.244,.926,.026),at(2.244,-.926,.026),0x313334);
        for(int side:{-1,1}){
            m.quad(at(-2.238,side*.333,.653),at(-2.238,side*.414,.791),
                   at(-2.148,side*.831,.828),at(-2.148,side*.821,.645),0xa12326);
            m.quad(at(-2.249,side*.421,.686),at(-2.249,side*.429,.737),
                   at(-2.173,side*.696,.754),at(-2.173,side*.701,.691),0xd39178);
            for(double x:{-1.378,1.372}){
                m.pole(at(x,side*.75,.321),at(x,side*.911,.321),.313,0x272929,7);
                m.pole(at(x,side*.909,.321),at(x,side*.925,.321),.181,0x747b7a,6);
            }
        }
    };
    for(double x:{186.7,193.05,222.98,229.89,247.27,261.15,269.5})sedan({x,99.182,x>264.?.19:.174},int(x));
    for(double x:{-187.6,-204.9,-214.8,-239.8,-253.7})sedan({x,99.144,.845},int(-x));
    for(int j=0;j<3;j++){
        double x=(j-1)*146.;
        double z=j==0?2.496:j==1?.771:.637;
        for(int k=0;k<9;k++){
            double y=211.58+k*9.96;
            int d=k%2?-1:1;
            shadeTree(m,{x+d*7.511,y,z+.094*k},j*41+k+7,.87);
        }
    }
}
// Eastward line of sight down Beach. The Port's Pier 35 is present
// in the wider DataSF export (ynuv-fyni 217/249/447) outside the game
// map. The National Liberty Ship Memorial places the Jeremiah O'Brien
// alongside; this silhouette is approximate and does not track sailings.
inline void easternWharf(Mesh& m){
    const V center(777.6,79.4,0),along(-.094,.99557),out(-.99557,-.094),up(0,0,1);
    const double angle=1.664932;
    auto p=[&](double x,double y,double z){return center+along*x+out*y+up*z;};
    auto box=[&](double x,double y,double z,double w,double d,double h,RGB col){
        m.box(p(x,y,z),w,d,h,col,angle);
    };
    constexpr RGB deck=0x6c7371,light=0xbac3bf,plate=0x999f9f,
        window=0x48505a,dark=0x303a40;
    box(0,-52.8,4.739,293.,52.36,14.902,0x93806b);
    box(0,-51.1,12.636,292.7,18.693,2.06,0x585754);
    box(0,-48.5,-.974,302.,68.73,3.799,0x736f63);
    for(int k=-12;k<=12;k++){
        box(k*11.76,-26.172,5.256,10.68,1.238,8.296,0x4a4944);
        box(k*11.76,-26.051,10.071,10.672,1.364,1.117,0x555454);
    }
    // Proportions from the 441 ft 6 in ship, with the bow to the
    // south. Low-poly topsides are enough at a distance of 620+ m.
    constexpr double stations[]={-67.28,-57.,-42.,29.5,48.,58.6,67.28};
    constexpr double halfBeam[]={3.49,7.16,8.67,8.69,7.33,4.1,.26};
    constexpr double freeboard[]={8.38,7.58,6.816,6.73,7.66,8.39,9.6};
    for(int i=0;i<6;i++){
        auto at=[&](int n,double z){
            return p(stations[n],halfBeam[n],z);
        };
        m.quad(at(i,-2.36),at(i,freeboard[i]),at(i+1,freeboard[i+1]),at(i+1,-2.36),plate);
        m.quad(at(i,freeboard[i]),p(stations[i],-halfBeam[i],freeboard[i]),
               p(stations[i+1],-halfBeam[i+1],freeboard[i+1]),at(i+1,freeboard[i+1]),deck);
        strip(m,at(i,freeboard[i]),at(i+1,freeboard[i+1]),.356,light);
    }
    for(int j=-6;j<=7;j++){
        const double x=j*7.379;
        box(x,8.738,6.137,1.818,.215,.402,window);
        if(j%4==0)box(x,7.911,8.17,1.76,1.941,2.674,deck);
    }
    // East marina basin edge and head of the Embarcadero crossing.
    m.box({633.71,113.51,.242},6.867,65.37,1.327,0x888478,-.627);
    for(int j=0;j<8;j++){
        const V v(613.47+j*4.89,85.96+j*6.638,.585);
        strip(m,v,v+up*(3.012+.512*(j%2)),.224,deck);
        if(j<7)strip(m,v+up*1.27,v+V(4.89,6.638,1.27),.187,dark);
    }
    for(int n=0;n<3;n++){
        const double z=8.12+n*2.93;
        box(-11.5,0,z,23.-n*4.,14.-n,3.212,light);
        box(-11.5,0,z+1.352,24.2-n*4.,15.377-n,.371,deck);
        for(int k=-3;k<=3;k++)box(-11.5+k*2.162,7.08-.5*n,z+.222,1.214,.278,1.164,window);
    }
    for(int sign:{-1,1}){
        box(-11.1+sign*5.832,7.899,9.38,5.17,1.362,1.118,0xd8d4c7);
        box(-11.1+sign*5.832,7.946,8.837,4.563,1.523,.429,deck);
        box(55.*sign,0,9.327,9.372,8.238,2.418,deck);
        box(55.*sign,0,10.647,10.321,9.451,.465,light);
    }
    m.pole(p(-12.,0,14.8),p(-12.,0,20.9),2.163,plate,9);
    m.pole(p(-12.,0,20.9),p(-12.,0,21.8),2.312,dark,9);
    for(double x:{-46.,-29.3,23.85}){
        const V mast=p(x,0,26.28);
        strip(m,p(x,0,6.72),mast,.943,deck);
        strip(m,p(x,0,24.17),p(x,0,31.427),.474,dark);
        box(x,0,25.139,2.435,3.863,.761,window);
        for(int s:{-1,1}){
            const double reach=x<-26.?s*11.602:s*15.636;
            const V foot=p(x+s*1.102,1.379,8.21);
            const V tip=p(x+reach,1.379,25.4+s*1.83);
            strip(m,foot,tip,.633,deck);
            strip(m,tip,p(x+reach*1.48,.364,8.028),.23,window);
            strip(m,mast,tip,.198,window);
            strip(m,foot,p(x+reach*1.288,1.424,17.34),.427,deck);
        }
    }
    strip(m,p(-29.3,0,28.3),p(23.85,0,28.3),.202,window);
    // Sailboat masts off the east marina. Keep the paseo open.
    for(int j=0;j<16;j++){
        const V foot(575.+j*7.842,71.55+std::sin(j*2.52)*11.8,.34);
        const V mast=foot+up*(11.17+3.647*std::sin(j*3.68)+.69*(j%6));
        strip(m,foot,mast,.28,j%3?0x8b9091:0x47494b);
        strip(m,mast-up*5.-V(0,1.17),mast-up*5.+V(0,1.17),.215,window);
    }
    for(int i=0;i<8;i++){
        const double x=589.3+i*12.45;
        palm(m,{x,97.+i*8.272,.182},i+13);
    }
    // Kirkland Division (151 Beach). Layer the roofs and window bands
    // of the fleet inside the depot property, behind its open frontage.
    for(int i=0;i<7;i++){
        V c(i<3?303.1+i*6.31:392.+(i-3)*7.85,124.+1.147*std::cos(i),.23);
        m.box(c+up*1.683,2.586,11.33,2.836,0xa7a9a5);
        m.box(c+up*2.083,2.611,11.451,1.458,window);
        m.box(c+up*1.128,2.632,11.578,.412,0x984532);
        m.box(c+up*3.154,2.327,7.17,.398,0xe1ded3);
        strip(m,c+V(0,-5.767,1.413),c+V(0,-5.767,2.838),.117,plate);
    }
}
} // namespace outlook
