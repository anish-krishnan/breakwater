// The silhouette changes over just 47 m of Jefferson. USGS 3DEP returns
// put the taller west bay at x=-74, a rooftop sign at -62, the raised
// parapet at -48 and the terrace setback at -36. Individual trim and
// panes are interpretations based on the leasing images at 211 and 245.
void foldedMetal(const Elevation& b,double x,double d,double z,double w,double h,RGB paint){
    b.box(x,d-.05,z,w,.10,h,paint);
    int count=std::max(1,int(w/.212));
    for(int i=0;i<count;i++){
        const double u=x+w*((i+.5)/count-.5);
        b.rect(solid,u,d+.008,z,.026,h,flora::tint(paint,.64));
        b.rect(solid,u+.019,d+.009,z,.009,h,flora::tint(paint,1.22));
    }
}
void westUpper(const Elevation& b,double w,int j){
    constexpr RGB slate=0x364449,pale=0xe1dcd1,teal=0x327368,aged=0x8f9692,ivory=0xede7d9;
    if(j==8 || j==9){
        // Grey, ribbed cladding and tall glass on the upper dining floor.
        const double width=j==8?7.12:w,x=j==8?-2.94:0.;
        foldedMetal(b,x,.106,4.961,width,.833,aged);
        foldedMetal(b,x,.109,8.701,width,.821,aged);
        b.box(x,.149,5.344,width,.524,.163,slate);
        b.box(x,.207,8.123,width,.455,.292,teal);
        b.box(x,.084,9.11,width,.471,.168,slate);
        const int n=j==8?4:6;
        const double step=width/n;
        for(int i=0;i<n;++i){
            double u=x+step*(i-(n-1)*.5);
            b.rect(solid,u,.042,6.70,step,2.77,0x202529);
            b.box(u,.093,5.75,step-.11,.091,.694,0xa04f36);
            b.box(u,.098,6.142,step-.13,.144,.076,0xac7940);
            // Deep pendant lights visible behind the reflective pane.
            b.rect(solid,u+.13,.066,7.683,.021,.57,slate);
            b.box(u+.13,.117,7.38,.278,.143,.135,0xd09154);
            b.rect(lamps,u+.13,.203,7.308,.224,.05,0xffdb9e);
            b.rect(glass,u,.235,6.694,step-.062,2.602,0x829ca4);
            b.box(u-step*.5,.174,6.715,.114,.322,2.722,slate);
            b.rect(solid,u,.268,7.548,step,.076,slate);
            b.rect(solid,u,.273,5.852,step,.062,slate);
            b.rect(solid,u-step*.5+.04,.343,6.71,.013,2.66,aged);
        }
        b.box(x+width*.5-.059,.152,6.71,.129,.41,2.69,slate);
        if(j==8){
            westReturn();
            // Raised bay west of the dining room, pitched trim over the entry.
            constexpr double u=3.56;
            b.box(u,-5.368,10.326,5.876,10.62,2.515,aged);
            foldedMetal(b,u,.125,8.072,5.876,7.041,aged);
            b.box(u,.156,11.594,5.911,.441,.179,slate);
            b.box(u,.182,7.242,4.938,.305,3.854,slate);
            for(int k=-1;k<=1;k++){
                hotelSash(b,u+1.548*k,.351,7.276,1.441,3.466,13+k);
                b.rect(solid,u+1.548*k,.39,8.287,1.486,.081,aged);
            }
            for(double z:{5.274,9.223})b.box(u,.24,z,5.259,.672,.185,teal);
            for(int s:{-1,1}){
                const V low=b.pos(u+s*2.95,.724,8.965),high=b.pos(u,.724,10.323);
                solid.quad(low,high,high-b.face*.68,low-b.face*.68,slate);
                solid.quad(low,high,high-V(0,0,.231),low-V(0,0,.231),teal);
                hardware.pole(low,high,.045,pale,5);
                b.box(u+s*2.66,.118,6.926,.192,.383,4.482,slate);
            }
            return;
        }
        auto sign=elevation(-62.15,9.28,pi);
        for(int k=-2;k<=2;k++)sign.box(k*2.,0,9.741,.114,.256,1.442,slate);
        sign.box(0,.263,9.824,10.05,.369,1.284,0x632e27);
        sign.rect(solid,0,.456,9.822,9.971,1.178,0xb83123);
        print::text(printLayer,sign.pos(0,.473,10.01),sign.axis,"SUPREME CRAB",9.501,.646,0xffebce,true,print::Slab,.117);
        print::text(printLayer,sign.pos(0,.474,9.461),sign.axis,"SEAFOOD HOUSE",6.41,.241,ivory,false,print::Sans,.228);
        for(int s:{-1,1})sign.rect(solid,s*3.433,.481,9.471,1.786,.041,ivory);
        return;
    }
    if(j==10){
        // Raised parapet with recessed paired sashes and belt courses.
        constexpr RGB mortar=0xc9b9a5;
        b.box(0,-.198,12.757,w,.76,1.266,mortar);
        b.box(0,.088,13.392,w,.623,.141,pale);
        b.box(0,.063,11.551,w,.758,.21,pale);
        b.box(0,.056,12.027,w,.525,.313,0x79796e);
        for(int f=0;f<2;f++){
            double z=6.473+3.232*f;
            for(int i=-1;i<=1;++i){
                const double x=i*3.704;
                b.box(x,.066,z,3.16,.15,2.446,slate);
                for(int s:{-1,1}){
                    hotelSash(b,x+s*.753,.162,z,1.396,2.292,11+3*i+14*f+s);
                    b.rect(solid,x+s*.754,.204,z+.511,1.449,.083,ivory);
                }
                b.box(x,.196,z,.079,.115,2.301,ivory);
                b.box(x,.129,z-1.243,3.388,.499,.182,mortar);
                b.box(x,.088,z+1.247,3.377,.428,.185,pale);
            }
        }
        for(double x:{-5.53,-1.84,1.84,5.53}){
            b.box(x,.094,8.105,.31,.401,6.914,mortar);
            b.box(x,.114,11.239,.531,.541,.251,pale);
            b.rect(solid,x,.307,8.061,.157,5.798,0xab9c87);
            b.box(x,.167,12.863,.55,.232,.521,pale);
        }
        return;
    }
    // Upper gallery returns are three metres back from the parapet.
    b.box(0,-1.677,5.973,w,3.356,4.825,pale);
    b.box(0,-3.371,10.327,w,.239,3.981,pale);
    b.box(0,-3.141,12.271,w,.519,.23,slate);
    b.box(0,.059,8.367,w,.513,.166,pale);
    for(int i=0;i<5;++i){
        double x=(i-2)*2.311;
        hotelSash(b,x,-3.23,10.26,2.124,2.819,i+12);
        b.box(x+1.092,-3.137,10.26,.13,.277,3.041,slate);
        b.rect(solid,x,-3.067,11.03,2.144,.085,slate);
        for(int s:{-1,1})hotelSash(b,x+s*.543,.044,6.281,1.036,2.64,i*7+s+4);
        b.box(x,.064,6.281,.048,.083,2.649,slate);
        b.box(x+1.118,.065,6.283,.155,.518,3.222,slate);
        b.box(x+1.113,-.175,8.944,.066,.071,1.227,slate);
        b.rect(glass,x,-.171,8.95,2.19,1.057,0x8fa9a9);
    }
    b.box(-5.79,-.174,8.944,.066,.071,1.227,slate);
    b.box(0,-.167,9.521,w,.093,.081,slate);
    b.box(0,.057,7.78,w,.622,.42,slate);
}
void westFront(const Elevation& b,double w,double h,const char* title,RGB paint,RGB trim,int j){
    constexpr RGB charcoal=0x293438,ivory=0xf4e8d3,metal=0x01af926c;
    const char* number[]={"295","293","289","287","283","281","275","271","269","245","235","227"};
    const double width=w-.47,door=std::min(2.4,width*.37);
    const double gate=(j%2?.18:-.18)*(width-door);
    b.lettering(solid,number[j],gate,-.303,2.33,.611,.159,ivory);
    for(int s:{-1,1}){
        const double u=s*(w*.5-.177);
        b.box(u,.105,1.853,.292,.266,3.487,j==11?charcoal:trim);
        b.box(u,.133,.37,.335,.288,.471,0x615953);
        b.box(u,.147,.632,.351,.338,.076,metal);
        b.rect(solid,u,.245,2.084,.097,2.618,flora::tint(trim,.71));
        b.box(u,.112,3.42,.375,.394,.217,charcoal);
        for(int k=0;k<4;k++)b.rect(solid,u,.256,.752+k*.05,.148,.019,0x3c3632);
    }
    if(h>6)westUpper(b,w,j);
    else {
        b.box(0,.075,h,w,.661,.17,j%2?trim:charcoal);
        b.box(0,.033,h-.186,w,.427,.087,flora::tint(trim,.63));
    }
    if(j==0 || j==4 || j==7 || j==9){
        b.marquee(title,w-.15,paint,ivory,false);
    }else{
        const double d=j==11?.185:j==8?.59:.318;
        const bool light=j==6||j==3||j==10;
        const RGB board=light?ivory:paint,ink=light?paint:ivory;
        b.box(0,d*.5,4.047,w,d,1.108,board);
        if(j==8 || j==1)for(int k=0;k<6;k++)b.rect(solid,0,d+.007,3.593+.173*k,w,.018,flora::tint(board,.68));
        for(int s:{-1,1})b.box(0,d*.53,4.04+.508*s,w,d+.111,.084,j==11?charcoal:metal);
        const auto font=j==6?print::Round:j==3?print::Slab:j==10?print::Narrow:print::faceFor(title);
        const double cap=j==11?.473:j==1?.531:.638,tracking=j==11?.31:.087;
        print::relief(printLayer,b.pos(0,d+.016,4.061),b.axis,title,w-.65,cap,ink,j==1||j==5,
                      font,tracking,j==11?.043:.079,&solid);
    }
    if(j==7 || j==6 || j==3 || j==0){
        const int n=j==3?3:j==6?2:1;
        for(int k=0;k<n;k++)b.canopy((k-(n-1)*.5)*(w-.25)/n,(w-.25)/n-.086,1.163+.077*j,paint);
    }else if(j!=9 && j!=2){
        for(int k=-1;k<=1;k++)shopLight(b,k*w*.323,j==8?.582:.284,4.529);
    }
    if(j==9 || j==8 || j==1 || j==4 || j==10){
        // Cantilevered enamel blade with independent front/back text.
        double u=w*.5-.558,mid=j==8?6.944:3.782;
        const double wide=j==8?2.241:1.456,tall=j==8?2.61:1.242;
        for(int s:{-1,1}){
            b.box(u,.806,mid+s*tall*.343,.113,1.417,.09,charcoal);
            auto pt=b.pos(u,wide*.5+.563,0.);
            auto blade=elevation(pt.x,pt.y,turn*s);
            if(s==1)blade.box(0,0,mid,wide,.232,tall,charcoal);
            blade.rect(solid,0,.127,mid,wide-.081,tall-.081,ivory);
            blade.rect(solid,0,.139,mid,wide-.137,tall-.137,paint);
            const char* first=j==9?"SUPREME":j==10?"CAMERA":j==1?"TATTOO":title;
            const char* next=j==9?"CRAB":j==10?"HOUSE":j==1?"PIERCING":j==4?"TICKETS":"SAN FRANCISCO";
            blade.lettering(lamps,first,0,.165,mid+.162,wide*.84,.219,ivory);
            blade.lettering(solid,next,0,.16,mid-.19,wide*.81,.153,ivory);
            if(j==8)for(int level:{-1,1})blade.rect(solid,0,.148,mid+level*.531,1.322,.035,metal);
        }
    }
    if(j==11){
        // Original freestanding abstract metal pieces on white plinths.
        for(int i=0;i<4;i++){
            double x=i==3?4.384:i*1.754-4.647;
            b.box(x,-1.022,.624,.68,.688,.889,ivory);
            b.box(x,-1.022,1.051,.742,.738,.055,charcoal);
            RGB enamels[]={0xc63428,0x267997,0xc78b32,0xdf622a};
            for(int k=0;k<22;k++){
                auto ribbon=[&](int n,double r){
                    double t=n*2.*pi/22.;
                    return b.pos(x+r*.356*std::sin(t),-.913+.221*std::cos(t*(2+i%2)),1.723+r*.641*std::cos(t));
                };
                solid.quad(ribbon(k,1),ribbon(k+1,1),ribbon(k+1,.684),ribbon(k,.684),enamels[i]);
                solid.quad(ribbon(k,1),ribbon(k,1)-b.face*.125,ribbon(k+1,1)-b.face*.125,ribbon(k+1,1),flora::tint(enamels[i],.66));
            }
            b.rect(solid,x,-.67,.947,.259,.086,metal);
        }
    }
}
// Side of the upper restaurant, visible above the shorter shops and
// across the Jones lot. This service work is inferred, not surveyed.
void westReturn(){
    const auto side=elevation(-77.,29.25,turn);
    constexpr RGB trim=0x837d6e,steelGrey=0x697570,zincGrey=0x90958b,cladding=0xb8aea0;
    side.box(0,.017,6.931,41.99,.063,4.346,cladding);
    side.box(0,.054,9.128,42.037,.285,.204,steelGrey);
    side.box(0,.076,5.204,41.936,.127,.146,trim);
    foldedMetal(side,-15.582,.127,10.337,10.637,2.344,zincGrey);
    side.box(-15.562,.051,11.594,10.904,.447,.193,steelGrey);
    for(int j=0;j<15;j++){
        const double x=-20.629+2.945*j;
        side.rect(solid,x,.065,7.046,.044,3.941,0x978c7f);
        side.rect(solid,x+.034,.067,7.046,.021,3.941,0xd9c6b6);
        for(int k=0;k<4;k++){
            double u=x+.197*k-.123,z=7.981+.577*std::sin(j*3.82+k);
            solid.tri(side.pos(u,.076,9.033),side.pos(u+.047,.076,z),
                      side.pos(u+.096+.022*k,.076,9.033),k%2?0xa89f90:0xaea497);
        }
        if(j%4==0){
            hardware.pole(side.pos(x,.179,4.83),side.pos(x,.179,9.125),.079,steelGrey,6);
            for(double z:{5.74,8.7})side.box(x,.124,z,.21,.287,.079,0x534c43);
            side.box(x,.113,9.029,.241,.247,.248,steelGrey);
        }else if(j%5==1 || j==2){
            side.box(x,.112,7.643,1.581,.269,1.037,0x343d3f);
            for(int k=-4;k<=4;k++)
                side.rect(solid,x,.261,7.65+.098*k,1.46,.048,zincGrey);
            side.box(x,.13,8.206,1.769,.497,.114,steelGrey);
        }
        if(j<6)continue;
        side.box(x,.063,2.391,.189,.311,4.771,cladding);
        side.rect(solid,x-1.479,.021,2.393,2.763,4.761,0xb4a992);
        side.rect(solid,x-1.479,.047,.627,2.778,1.238,0x877b6c);
        if(j%4==0){
            side.box(x-1.335,.108,1.302,1.413,.269,2.348,steelGrey);
            side.rect(solid,x-1.335,.258,1.311,1.302,2.213,zincGrey);
            side.rect(solid,x-1.77,.273,1.174,.071,.22,0x333739);
            side.box(x-1.335,.244,2.551,1.556,.527,.092,steelGrey);
        }
    }
    // Low ducts and weather hoods peeking out from the parapet.
    for(int i=0;i<4;i++){
        V p(-69.103+3.346*i,12.945+.346*(i%2),9.561);
        solid.box(p,2.815,1.65,.939,steelGrey);
        solid.box(p+V(0,0,.472),2.885,1.731,.099,zincGrey);
        for(int j=0;j<7;j++)solid.box(p+V(0,-.826,-.321+j*.104),2.419,.034,.038,0x343d3f);
    }
}
