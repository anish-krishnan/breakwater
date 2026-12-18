// Counter stock interprets the outdoor Alioto's Plaza pop-up described
// by the Port in September 2026. The menu art is original. Woods also
// lists a service location inside No. 9 at www.woodsbeer.com/grotto.
// Use the existing sill, stopping the display behind the counter edge.
{
    constexpr double level=1.2345;
    constexpr RGB rim=0x46bdbab1,brightMetal=0x35ebe5d9,slate=0x202c29,
                  paper=0xf0e2c0,chardonnay=0xd7b850;
    const V up(0,0,1),out=kiosk.face,right=kiosk.axis;
    auto place=[&](double x,double d,double h){return kiosk.pos(x,d,level+h);};
    auto block=[&](double x,double d,double z,double w,double depth,double h,RGB hue){
        kiosk.box(x,d,level+z,w,depth,h,hue);
    };
    auto letter=[&](V center,std::string_view label,double width,double cap,RGB hue,print::Face font,double tracking=.051){
        print::text(printLayer,center,right,label,width,cap,hue,false,font,tracking);
    };
    // Small wood-framed specials slate with a foot rail and a chalk
    // border. Omit prices and temporary promotions from this prop.
    auto board=[&](double x,double d){
        auto line=[&](double z,const char* name,double w,double h,RGB rgb,print::Face face){
            letter(place(x,d+.017,z),name,w,h,rgb,face);
        };
        block(x,d,.257,.369,.023,.452,slate);
        block(x,d-.043,.018,.41,.159,.036,0x71462a);
        for(int edgeSign:{-1,1}){
            block(x+edgeSign*.187,d,.257,.022,.044,.45,0x88522b);
            block(x+edgeSign*.182,d+.023,.257,.004,.004,.45,0xbe9462);
            kiosk.rect(solid,x+edgeSign*.169,d+.014,level+.257,.002,.418,0xb3a883);
            for(double z:{.058,.458})
                craft::nut(solid,place(x+edgeSign*.187,d+.023,z),out,.005,rim,6);
        }
        for(int edgeSign:{-1,1}){
            block(x,d,.257+edgeSign*.216,.397,.046,.023,0xa76a39);
            kiosk.rect(solid,x,d+.014,level+.257+edgeSign*.209,.341,.002,0xb3a883);
        }
        line(.399,"Woods",.232,.071,paper,print::Script);
        line(.341,"BEER & WINE CO.",.216,.019,0xd6b672,print::Grotesk);
        line(.267,"ON TAP",.132,.026,paper,print::Display);
        line(.206,"IPA    /    PILSNER",.278,.027,paper,print::Gothic);
        line(.152,"RED   +   WHITE",.251,.024,paper,print::Grotesk);
        line(.094,"COCKTAILS",.195,.019,0xd9c38d,print::Book);
        for(int s:{-1,1})for(double z:{.26,.271})
            kiosk.rect(solid,x+s*.111,d+.015,level+z,.063,.003,chardonnay);
        kiosk.rect(solid,x,d+.015,level+.309,.217,.003,0xc7b58d);
    };
    board(-1.067,1.316);
    // Curved paper and ink follow the circumference. The left and
    // right margins roll away on the small cans at an oblique view.
    auto wrap=[&](V base,double bendRadius,double h,std::string_view name,double w,double cap,RGB hue,print::Face face){
        const auto first=printLayer.data.size();
        letter(base+out*bendRadius+up*h,name,w,cap,hue,face);
        for(size_t k=first;k<printLayer.data.size();k++){
            auto& vertex=printLayer.data[k];
            const double angle=craft::dot(vertex.pos-base,right)/bendRadius;
            const V normal=right*std::sin(angle)+out*std::cos(angle);
            vertex.pos=base+normal*bendRadius+up*(vertex.pos.z-base.z);
            vertex.n=normal;
        }
    };
    auto can=[&](double x,double d,double h,int item){
        constexpr RGB coat[]={0x31767a,0xcc662d,0xd2a442,0xce8175,0x235169};
        constexpr RGB band[]={0xedb258,0xe4c990,0x347772,0x962e37,0xe67343};
        const RGB ink=coat[item],stripe=band[item];
        const V base=place(x,d,h);
        craft::turn(solid,base,up,10,{{0,.028,rim},{.004,.032,rim},{.011,.034,ink},
            {.028,.034,stripe},{.042,.034,ink},{.097,.034,stripe},{.108,.034,ink},
            {.139,.034,rim},{.146,.029,rim},{.15,.03,brightMetal},{.152,.03,rim},{.15,.026,rim},{.15,0}});
        craft::turn(solid,base+up*.15,up,7,{{0,.008,0x576163},{.002,.008,brightMetal},{.002,0}});
        wrap(base,.036,.079,"WOODS",.061,.015,paper,print::Grotesk);
        wrap(base,.036,.058,item==3?"MORPHO":item==4?"CRUSOE":item==2?"RETRO":item==1?"MATEVEZA":"LOCAL HONEY",.058,.009,paper,print::Gothic);
    };
    // Two rows of cans sitting on a pressed zinc tray.
    auto flight=[&](double x,int start){
        block(x,1.268,.015,.333,.192,.029,0x534838);
        block(x,1.268,.031,.337,.195,.009,rim);
        for(int i=0;i<3;i++)can(x+(i-1)*.074,1.303,.0355,(start+i)%5);
        for(int i=0;i<2;i++)can(x+(i-.5)*.074,1.303,.1875,(start+i+3)%5);
    };
    flight(-.607,0);
    can(1.358,1.217,0.,2);
    can(1.246,1.295,0.,3);
    // Wine bottles with paper labels and rolled metal capsule seams.
    auto bottle=[&](double x,double d,int item){
        const RGB tint=item%2?0x4b403c1b:0x551c241c,foil=item%2?0xa78946:0x6a2a24;
        const V base=place(x,d,0.);
        craft::turn(solid,base,up,12,{{0,.031,tint},{.007,.038,tint},{.042,.038,paper},
            {.143,.038,tint},{.191,.038,tint},{.214,.035,tint},{.226,.028,tint},{.242,.015,tint},
            {.253,.013,tint},{.274,.013,foil},{.303,.013,foil},{.304,.015,foil},
            {.312,.015,foil},{.314,.013,foil},{.314,0}});
        wrap(base,.04,.113,"Woods",.068,.017,slate,print::Script);
        wrap(base,.04,.083,item%2?"WHITE":"RED",.039,.013,foil,print::Roman);
        wrap(base,.04,.059,"CALIFORNIA",.055,.007,slate,print::Gothic);
    };
    bottle(-1.445,1.185,1);
    bottle(-1.324,1.242,0);
    bottle(-1.538,1.311,0);
    bottle(.279,1.213,1);
    bottle(.38,1.256,0);
    // Short nested stacks, leaving the rims visible above the sleeve.
    for(double x:{-1.893,-.142,-.038,1.809}){
        V foot=place(x,1.249+.048*std::sin(x*7.3),.0);
        craft::turn(solid,foot,up,12,{{0,.032,paper},{.017,.034,0xb68653},{.091,.043,paper},
                {.116,.045,paper},{.119,.047,rim},{.122,.046}});
        wrap(foot,.045,.061,"WOODS",.062,.014,0x2f433f,print::Grotesk);
        const int count=3+int(std::abs(x)*7.)%6;
        for(int k=0;k<count;k++)
            craft::turn(solid,foot+up*(.122+k*.009),up,10,
                       {{0,.043,0xb99c7e},{.006,.047,paper},{.009,.047}});
        const double lip=.122+.009*count;
        craft::turn(solid,foot,up,10,{{lip,.047,paper},{lip,.043,0xa88664},{lip-.042,.037,0x796047},{lip-.042,0}});
    }
}
