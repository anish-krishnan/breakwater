// Pastry case and the inclined souvenir loaves. Make a curved skin with
// continuous crust normals. The bottom is always set into a board or body.
auto dough=[&](V c,V u,V v,V normal,RGB darkCrust,RGB golden){
    const double seed=c.x*11.1+c.z*12.67;
    const double u2=craft::dot(u,u),v2=craft::dot(v,v),h2=craft::dot(normal,normal);
    const int count=u2>.014?14:u2>.004?10:7;
    const int rows=u2>.014?4:u2>.004?3:2;
    auto ring=[&](int k,int row){
        const double phi=(k%count)*2.*pi/count;
        const double t=.5*pi*row/rows;
        const double a=std::cos(phi)*std::cos(t),b=std::sin(phi)*std::cos(t),d=std::sin(t);
        const double r=1.+.046*std::sin(seed+3.7*a-5.23*b)+.023*std::cos(seed+6.256*a+3.17*b);
        const double dust=std::sin(a*12.1+b*3.99+seed)+.685*std::cos(b*14.-a*2.68);
        V pos=c+(u*a+v*b)*r+normal*(d*(.956+.036*r+.043*a*b));
        const V n=craft::normal(u*(a/u2)+v*(b/v2)+normal*(d/h2));
        const RGB color=row?golden:darkCrust;
        return Vertex{pos,n,flora::tint(color,.952+.114*dust)};
    };
    for(int k=0;k<count;k++){
        auto a=ring(k,0),b=ring(k+1,0);
        for(int j=1;j<rows;j++){
            auto e=ring(k+1,j),f=ring(k,j);
            solid.data.insert(solid.data.end(),{a,b,e,a,e,f});
            a=f;b=e;
        }
        solid.data.insert(solid.data.end(),{a,b,ring(0,rows)});
    }
};
// A plump seated sourdough bear assembled out of risen rounds and rolls,
// with scorched ears and raisin eyes. Scale from a sandwich to a family loaf.
auto bearBread=[&](V bottom,V horizontal,V incline,V outwardBread,double size){
    auto part=[&](double u,double v,double d,double rx,double ry,double h,RGB bakedColor){
        dough(bottom+(horizontal*u+incline*v+outwardBread*d)*size,
              horizontal*(rx*size),incline*(-ry*size),outwardBread*(h*size),0x904022,bakedColor);
    };
    for(int s:{-1,1}){
        part(.237*s,.861,.045,.129,.142,.124,0xc77f36);
        part(.286*s,.301,.075,.142,.196,.167,0xc57733);
    }
    part(0,.336,0,.314,.296,.259,0xe0a056);
    part(-.02,.681,.046,.323,.256,.241,0xd99042);
    for(int s:{-1,1}){
        part(.198*s,.125,.122,.146,.137,.161,0xe1a356);
        part(.113*s-.017,.728,.255,.021,.025,.025,0x492919);
    }
    part(0,.604,.233,.127,.101,.108,0xf3bb72);
    part(.005,.626,.324,.054,.036,.041,0x643221);
};
// Small cream letterpress stock tickets, with a two-colour mill initial.
// Price fields deliberately absent; stock and ticket prices change.
auto stockCard=[&](double x,double y,double z,std::string_view name,std::string_view sub){
    box(x,y,z,.384,.017,.165,0x775442);
    face(solid,x,y+.012,z,.374,.157,0xf3dcac);
    face(solid,x,y+.015,z,.356,.142,0xb0593c);
    face(solid,x,y+.017,z,.349,.133,0xf8efd5);
    craft::rod(solid,p(x-.116,y+.018,z),p(x-.116,y+.021,z),.049,enamel,14);
    craft::rod(solid,p(x-.116,y+.022,z),p(x-.116,y+.024,z),.033,ivory,14);
    wharf::print::text(printLayer,p(x-.116,y+.029,z),right,"B",.052,.044,0x783624,false,wharf::print::Block);
    wharf::print::text(printLayer,p(x+.046,y+.026,z+.028),right,name,.235,.031,0x552b1c,false,wharf::print::Gothic,.038);
    face(solid,x+.046,y+.022,z-.001,.171,.003,0xa7744a);
    wharf::print::text(printLayer,p(x+.046,y+.026,z-.037),right,sub,.229,.025,0x533222,false,wharf::print::Italic,.019);
    box(x,y-.039,z+.064,.048,.049,.048,steel);
};
auto breadCase=[&](double x){
    // Shallow maple-slatted racks. Display bears and mill-stencilled
    // rounds against a deep bed of warm wood under the front pendant lights.
    const double cabinet=2.697;
    box(x,-1.167,.452,cabinet,.813,.588,0x6b422b);
    box(x,-1.481,1.439,cabinet,.185,1.574,0x855131);
    for(int sign:{-1,1}){
        double u=x+sign*.687;
        face(solid,u,-.745,.443,1.271,.457,0xb8875a);
        face(solid,u,-.738,.443,1.191,.396,0x93613b);
        craft::rod(solid,p(x+sign*.076,-.768,.593),p(x+sign*.076,-.702,.593),.031,brass,8);
    }
    for(int j=-1;j<=1;j++){
        double u=x+1.331*j;
        box(u,-.754,1.516,.039,.053,1.683,steel);
        box(u,-1.371,1.511,.041,.055,1.712,steel);
    }
    for(int j=0;j<3;j++){
        const double z=.748+j*.512;
        for(int k=0;k<6;k++)box(x,-1.339+k*.11,z,cabinet,.091,.033,k%2?0x926141:0x956943);
        box(x,-.727,z,cabinet,.067,.095,0x6a402d);
        box(x,-.685,z+.115,cabinet,.021,.022,steel);
        for(int sign:{-1,1}){
            const double u=x+.666*sign;
            if(j==2){
                bearBread(p(u+.198*sign,-1.137,z+.029),right,up,south,.493);
                bearBread(p(u-.199*sign,-.987,z+.035),right,up,south,.357);
                bearBread(p(u-.471*sign,-.988,z+.021),right,up,south,.248);
                stockCard(u,-.667,z-.008,"TEDDY BEAR","Sourdough");
            }else if(j==1){
                const V tilt=up*.953-south*.303,norm=up*.303+south*.953;
                for(int q=-1;q<=1;q++){
                    const V c=p(u+.417*q,-1.147+.064*std::cos(q*18.16+u),z+.217);
                    dough(c,right*.198,tilt*-.205,norm*.177,0x692d1c,q?0xa44f23:0xc88842);
                    dough(c+norm*.128,right*.132,tilt*-.139,norm*.053,0xdc9d59,0xeac281);
                    wharf::print::text(printLayer,c+norm*.185,right,"B",.182,.167,0x602a1d,false,wharf::print::Block,0.,tilt);
                }
                stockCard(u,-.667,z-.013,"SOURDOUGH","Round");
            }else{
                for(int k=-2;k<=2;k++){
                    const V q=p(u+.225*k,-1.135,z+.025);
                    loaf(q,right,.104,.151,.128,(k+3)%3,false);
                    loaf(q+up*.104+right*(.025*std::cos(u+7.*k)),right,.104,.145,.126,(k+4)%3,false);
                }
                stockCard(u,-.667,z+.026,sign<0?"DUTCH CRUNCH":"GARLIC","Rolls");
            }
        }
    }
    box(x,-1.112,2.361,cabinet,.828,.094,steel);
    box(x,-.676,2.403,cabinet,.106,.201,enamel);
    face(glow,x,-.765,2.309,2.566,.027,0xffc16e);
    for(int s:{-1,1})wharf::print::text(printLayer,p(x+s*.665,-.607,2.411),right,s<0?"San Francisco":"Sourdough",
                      1.239,.119,ivory,false,wharf::print::Italic,.013);
};
