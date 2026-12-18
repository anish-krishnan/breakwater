// Print UVs occupy separate quarters of the sheet. Inset by two pixels
// within the paper border to keep tones from the adjacent tile out.
void lithograph(V centre,V right,V top,int design,RGB tint=0xe2ded4){
    const V normal=craft::normal(top.cross(right));
    auto corner=[&](double u,double v){
        const double s=((design%4)*256+2.+252.*u)/1024.,t=((design/4)*256+254.-252.*v)/1024.;
        return Vertex{centre+right*(u-.5)+top*(v-.5),normal,tint,packedUV(s,t)};
    };
    auto a=corner(0,0),b=corner(0,1),c=corner(1,1),d=corner(1,0);
    prints.data.insert(prints.data.end(),{a,b,c,a,c,d});
}
void cardStand(){
    const V up(0,0,1),origin(wharfCards.x,wharfCards.y,.14);
    constexpr RGB matte=0x79243339,wire=0x83565853,trim=0x55a4997c;
    craft::turn(fittings,origin,up,24,{{0,.241,matte},{.016,.251,matte},{.029,.246,trim},
        {.032,.235,matte},{.044,.224,matte},{.059,.077,matte},{.082,.039,trim},{.091,.031,matte},
        {.267,.028,matte},{.279,.042,trim},{.296,.042,matte},{.311,.032,wire},{1.553,.029,trim},
        {1.563,.045,matte},{1.574,.045,matte},{1.58,0}});
    for(int k=0;k<4;k++){
        const double yaw=turn*k+.21;
        auto bay=elevation(origin.x,origin.y,yaw);
        auto pt=[&](double u,double d,double z){return bay.pos(u,d,z+.14);};
        auto bar=[&](V a,V b,double r=.003){craft::rod(fittings,a,b,r,wire,5);};
        for(double z:{.337,1.531}){
            bar(pt(0,0,z),pt(0,.174,z),.009);
            bar(pt(-.175,.175,z),pt(.175,.175,z),.006);
        }
        for(double x:{-.175,0.,.175})bar(pt(x,.175,.34),pt(x,.175,1.531),.0056);
        bay.box(0,.169,1.756,.34,.022,.147,0x273335);
        bay.rect(solid,0,.182,1.756,.328,.135,0x9e3526);
        for(int s:{-1,1})bay.rect(solid,0,.183,1.756+s*.059,.311,.003,0xedd594);
        print::text(printLayer,pt(0,.185,1.637),bay.axis,"POSTCARDS",.29,.046,0xffedd4,false,print::Narrow);
        print::text(printLayer,pt(0,.185,1.584),bay.axis,"SAN FRANCISCO",.242,.018,0xf5e4c9,false,print::Book);
        for(int row=0;row<9;row++){
            const double base=.354+.129*row;
            bar(pt(-.163,.221,base+.039),pt(.163,.221,base+.039),.0024);
            for(double x:{-.163,0.,.163}){
                bar(pt(x,.173,base-.006),pt(x,.221,base-.006));
                bar(pt(x,.221,base-.006),pt(x,.221,base+.039));
            }
            for(int s:{-1,1}){
                // A few empty bins and independent print runs. Sheets lean
                // backward, supported at their lower and upper edges.
                const int key=(row*7+k*11+(s>0?5:0));
                if(key%13==0)continue;
                const double u=s*.081+.002*(key%3-1),depth=.196+.002*(key%5);
                const V top=up*.105-bay.face*.014,across=bay.axis*.152;
                const V center=pt(u,depth,base+.048);
                auto a=center+across*.5+top*.5,b=a-across;
                const V back=bay.face*(.011+.002*(key%4));
                hardware.quad(a,b,b-back,a-back,0xc4b89e);
                hardware.quad(a,a-top,a-back-top,a-back,0xad9e85);
                hardware.quad(b,b-back,b-back-top,b-top,0xc6b998);
                hardware.quad(b-back,b-back-top,a-back-top,a-back,0xb19f87);
                lithograph(center,across,top,(key+3*(row/3)+(s>0?1:0))%16,0xcfc8bc);
            }
        }
    }
}
