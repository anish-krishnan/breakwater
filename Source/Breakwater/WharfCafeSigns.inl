// Blade signs are legible while walking under the arcade where the fascia
// overhead disappears from view. The artwork is drawn in local metres.
void breakfastBlade(const Elevation& b){
    constexpr RGB frame=0x422b27,cream=0xffedcd,blue=0x192647;
    double u=-.67;
    b.box(u,1.361,2.971,.213,2.064,.727,frame);
    for(int m:{-1,1}){
        b.box(u,1.361+.742*m,3.558,.052,.062,.488,0x594e3a);
        b.box(u,1.361+.742*m,3.742,.251,.172,.089,0x514e4a);
        V center=b.pos(u,1.361,0);
        auto side=elevation(center.x,center.y,b.yaw+m*turn);
        side.rect(solid,0,.116,2.972,1.993,.652,cream);
        print::text(printLayer,side.pos(.216,.129,3.098),side.axis,"Darren's Cafe",1.421,.172,blue,false,print::Script,.003);
        print::text(printLayer,side.pos(.216,.131,2.819),side.axis,"BREAKFAST & LUNCH",1.361,.076,frame,false,print::Roman,.006);
        auto line=[&](double x,double y,double a,double h){
            hardware.pole(side.pos(x-.724,.13,2.931+y),side.pos(a-.724,.13,2.931+h),.009,frame,5);
        };
        for(int k=0;k<20;k++){
            double a=pi*k*.1,d=pi*(k+1)*.1;
            line(.157*std::cos(a),.037*std::sin(a),.157*std::cos(d),.037*std::sin(d));
            line(.181*std::cos(a),.037*std::sin(a)-.15,.181*std::cos(d),.037*std::sin(d)-.15);
            line(-.169+.046*std::cos(a),.044*std::sin(a)-.058,-.169+.046*std::cos(d),.044*std::sin(d)-.058);
            line(.034*std::sin(a),a*.031+.036,.034*std::sin(d),d*.031+.036);
        }
        for(int k:{-1,1})line(.155*k,0,.038*k,-.146);
        line(-.037,-.144,.037,-.144);
    }
    // Centre the two signs on the left pane of the double doors.
    constexpr double pane=1.34;
    b.rect(solid,pane,.259,2.177,.717,.302,0x291e22);
    for(int s:{-1,1}){
        b.rect(lamps,pane,.271,2.177+.143*s,.697,.009,0x557dff);
        b.rect(lamps,pane+.349*s,.271,2.177,.009,.281,0x557dff);
    }
    print::text(printLayer,b.pos(pane,.281,2.17),b.axis,"OPEN",.631,.172,0xff4630,true,print::Gothic,.112);
    print::text(printLayer,b.pos(pane,.279,1.893),b.axis,"BREAKFAST & LUNCH",.757,.067,0xf7e0a8,false,print::Grotesk);
}
void chennaiLightbox(const Elevation& b,double w){
    constexpr RGB burgundy=0x912524,golden=0xffcd61,paper=0xfff2df,frame=0x2b2222;
    auto front=[&](const Elevation& f,double u,double v,double z,double width,double h,bool blade){
        f.rect(solid,u,v,z,width,h,paper);
        double x=blade?u:u-.393*width;
        double y=blade?z+.219*h:z;
        double r=blade?.164*h:h*.354;
        hardware.pole(f.pos(x,v+.006,y),f.pos(x,v+.026,y),r,burgundy,22);
        print::text(printLayer,f.pos(x,v+.034,y),f.axis,"CK",1.631*r,.848*r,golden,false,print::Roman,.037);
        print::text(printLayer,f.pos(u,v+.013,z+(blade?-.065:.145)*h),f.axis,"CHENNAI KINGS",
                    (blade?.901:.652)*width,h*(blade?.127:.367),burgundy,false,print::Book,.004);
        print::text(printLayer,f.pos(u,v+.013,z+(blade?-.241:-.258)*h),f.axis,"SOUTH INDIAN - CHENNAI FOOD",
                    width*(blade?.929:.568),h*(blade?.057:.17),0x251c1d,false,print::Grotesk,.024);
        if(blade){
            f.rect(solid,u,v+.019,z-.389*h,width,.209*h,burgundy);
            print::text(printLayer,f.pos(u,v+.027,z-.389*h),f.axis,"BANQUET HALL    |    CATERING",
                        width*.91,.054*h,paper,false,print::Narrow,.061);
        }else{
            x=u+width*.4;
            hardware.pole(f.pos(x,v+.005,y),f.pos(x,v+.024,y),r,burgundy,24);
            for(int j=-1;j<=1;j++)print::text(printLayer,f.pos(x,v+.034,y-.144*h*j),f.axis,
                j<0?"Banquet Hall":j>0?"Catering":"Corporate Events",1.642*r,h*.082,paper,false,print::Italic,.005);
        }
    };
    b.box(0,.415,3.463,w*.611,.142,.997,frame);
    front(b,0,.493,3.464,w*.603,.931,false);
    auto hub=b.pos(-w*.426,1.352,4.078);
    b.box(-w*.426,1.352,4.078,.324,2.231,1.69,frame);
    for(int s:{-1,1}){
        b.box(-w*.426,.384,4.088+.696*s,.114,.769,.086,frame);
        front(elevation(hub.x,hub.y,b.yaw+s*turn),0,.173,4.078,2.157,1.617,true);
    }
}
