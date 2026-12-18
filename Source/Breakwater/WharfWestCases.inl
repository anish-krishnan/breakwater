// Shop-specific merchandise against the prelit display rail. Shallow
// silhouettes under the awnings stay inside the existing wall/glass draw.
bool specialtyCase(double u,double width,int seed,int key) const {
    if(seed==0){
        // Socks clipped to individual cards, cuffs, contrasting heels
        // and toes turned out. Three rails use staggered assortment.
        int count=std::max(1,int(width/.266));
        for(int j=0;j<3;j++){
            const double z=2.229-j*.566;
            rect(wall,u,-.938,z,width,.035,brass);
            for(int i=0;i<count;i++){
                int k=key+j*5+i;
                if(k%12==0)continue;
                double x=u+width*((i+.5)/count-.5),v=-.849-.019*(k%4);
                RGB dye=cotton[(k*7)%16],cuff=cotton[(k*7+5)%16];
                rect(wall,x,v-.008,z-.04,.128,.102,creamPaint);
                rect(wall,x,v,z-.202,.092,.284,0xe0000000|dye);
                rect(wall,x,v+.008,z-.104,.094,.034,0xe0000000|cuff);
                rect(wall,x,v+.008,z-.331,.093,.057,0xe0000000|cuff);
                wall.quad(pos(x-.043,v,z-.351),pos(x+.045,v,z-.274),
                          pos(x+.135,v+.036,z-.369),pos(x+.07,v+.038,z-.421),0xe0000000|dye);
                rect(wall,x+.123,v+.045,z-.402,.053,.061,0xe0000000|cuff);
                if(k%3==1)for(int n=0;n<3;n++)rect(wall,x,v+.009,z-.148-.042*n,.093,.012,cuff);
            }
        }
        return true;
    }
    if(seed==2){
        const int count=std::max(1,int(width/.283));
        rect(wall,u,-1.054,1.398,width,1.86,stone);
        for(int j=0;j<6;j++){
            double z=.645+j*.293;
            shelf(u,-.629,z,width,.423,0xdccaba);
            for(int i=0;i<count;i++){
                const int k=key+j+i;
                if(k%10==0)continue;
                const double x=u+width*((i+.5)/count-.5),v=-.696,h=k%3?.031:.043;
                rect(wall,x,v,z+.097,.19,.014,k%3?iron:brass);
                for(int s:{-1,1}){
                    const double mid=x+s*.048;
                    const RGB tint=k%3==0?0x294149:k%2?0x372621:0x202226;
                    wall.quad(pos(mid-.033,v+.006,z+.086-h),pos(mid-.041,v+.006,z+.113),
                        pos(mid+.041,v+.006,z+.113),pos(mid+.033,v+.006,z+.086-h),tint);
                    rect(wall,mid-.012,v+.011,z+.096,.021,.007,0x818887);
                }
            }
        }
        return true;
    }
    if(seed==6){
        rect(wall,u,-.643,1.904,width,1.01,0x754641);
        for(int k=0;k<3;k++){
            const double x=u+(k-1)*width*.328;
            lettering(wall,k==0?"CUPS":k==1?"CONES":"SHAKES",x,-.606,2.236,width*.304,.098,creamPaint);
            for(int n=0;n<6;n++){
                double len=width*(.133+.017*((n*5+k)%4));
                rect(wall,x-width*.131+.5*len,-.621,2.088-n*.094,len,.017,creamPaint);
                rect(wall,x+width*.109,-.621,2.088-n*.094,width*.034,.017,creamPaint);
            }
        }
        box(u,-.821,.667,width,.654,.531,0xdbc9ae);
        box(u,-.804,.951,width,.728,.058,iron);
        int n=std::max(1,int(width/.368));
        constexpr RGB flavors[]={0xe3bbad,0x876447,0xeadbc4,0xd98977,0xbac895,0xb47959};
        for(int i=0;i<n;i++){
            double x=u+width*((i+.5)/n-.5),radius=.454*width/n;
            rect(wall,x,-.493,1.042,radius*2,.123,0xb0aaa2);
            auto peak=[&](int k){
                return pos(x-radius*std::cos(pi*k/7),-.562,1.079+.096*std::sin(pi*k/7));
            };
            for(int k=0;k<7;k++)wall.tri(pos(x,-.47,1.063),peak(k),peak(k+1),flavors[(key+i)%6]);
            rect(wall,x,-.466,1.036,.162,.06,creamPaint);
        }
        shelf(u,-.364,1.392,width,.332,brass);
        return true;
    }
    return false;
}
// Individual counter backdrops facing the recessed doors. Keep the
// bridge illustration for the souvenir merchants and the SF displays.
void salesCounter(double u,double w,int seed) const {
    const RGB frameInk=seed==6?0xead4b5:seed==7?0x3a685e:0x344349;
    const RGB board=seed==6?0x884831:seed==2?0x9d8871:0x39312d;
    const char* name=seed==6?"SF VIBE":seed==7?"PEARL FACTORY":seed==10?"CAMERA HOUSE":
                     seed==2?"SUNGLASS SHACK":seed==5?"SF PHONE SHOP":"SOCK HARBOR";
    rect(wall,u,-3.19,1.807,w+.079,3.063,board);
    rect(wall,u,-3.159,2.48,w,.503,frameInk);
    lettering(wall,name,u,-3.115,2.471,w*.918,.17,seed==6?board:creamPaint);
    for(int j=0;j<2;j++){
        const double z=1.39+j*.413;
        shelf(u,-2.994,z,w,.211,frameInk);
        for(int k=-3;k<=3;k++){
            double x=u+k*.137*w,h=.173+.032*((k+5*j+seed+5)%4);
            rect(wall,x,-3.008,z+.5*h,w*.103,h,cotton[(k+seed*3+j+8)%16]);
            rect(wall,x,-3.005,z+.5*h,w*.071,.038,creamPaint);
        }
    }
    box(u,-2.748,.678,w,.441,.938,frameInk);
    box(u,-2.731,1.178,w+.147,.562,.076,stone);
    rect(lit,u,-2.499,1.061,w,.027,0xf4c68a);
    box(u+.193*w,-2.748,1.326,.072,.121,.211,iron);
    box(u+.193*w,-2.712,1.506,.495,.081,.302,iron);
    rect(wall,u+.193*w,-2.656,1.536,.43,.166,0x222328);
}
