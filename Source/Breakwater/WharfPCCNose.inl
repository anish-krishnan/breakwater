// Original profile work from the restored Boston-colour car, including the
// dark gong, black rub rails and a fleet stencil just below the headlight.
// https://www.streetcar.org/wp-content/uploads/1059-Orpheum-might-Frozen-ad-Costa-Panagopoulos-2022-1024x737.jpeg
const V ahead(1,0,0),across(0,1,0),vertical(0,0,1);
constexpr RGB bright=0xd8d3bc, nickelled=0xb1afa1, backing=0x231e19;
#include "WharfPCCBlind.inl"
for(int s:{-1,1}){
    // Gasketed side indicators sit tangent to the nose at shoulder height.
    const double angle=s*.424;
    const V tangent(-std::sin(angle),std::cos(angle),0), out=tangent.cross(vertical);
    const V indicator(6.857,.996*s,1.243);
    craft::shell(solid,indicator,tangent,vertical,.257,.081,.031,
                 {{-.063,0,rubber},{.012,0,nickelled},{.023,.009,sill},{.024,.015,0xa4511f}},2,false);
    craft::shell(glow,indicator,tangent,vertical,.207,.046,.021,
                 {{.023,0,0xdf7724},{.031,.005,0xe98629}},2,false);
    for(int k:{-1,1})craft::nut(solid,indicator+tangent*(k*.114)+out*.02,out,.006,iron,4);

    // Outer end of the spindle sits forward of the pitched windshield.
    // The blade follows its rake. The curved yoke and spring arm have
    // separate attachment points to the flexible rubber.
    auto blade=[&](double f){
        const double y=s*(.674-.401*f),z=1.564+.596*f;
        const double v=(z-1.46)/.84;
        return V(end+.033+(.66-.205*v)*std::sqrt(1.-y*y/(half*half)),y,z);
    };
    const V pivot(7.014,.679*s,1.418), knuckle=blade(.5)+ahead*.042;
    craft::turn(solid,pivot,ahead,10,{{-.109,.039,rubber},{-.044,.039,sill},{-.035,.031,iron},
                {0,.022,iron},{0,0}});
    craft::nut(solid,pivot,ahead,.017,nickelled);
    craft::rod(solid,pivot-ahead*.014,knuckle,.012,rubber,5);
    craft::rod(solid,pivot+V(.001,s*.013,0),knuckle+V(0,s*.018,0),.005,sill,4);
    craft::wire(solid,blade,.009,rubber,5,5);
    craft::wire(solid,[&](double f){return blade(.09+.82*f)+ahead*(.009+.033*std::sin(f*pi));},.0075,iron,5,5);
    craft::nut(solid,knuckle,ahead,.014,nickelled);
    // Cast mirror bracket, rolled rear edge, smoked reflective inset.
    const V mirror(6.562,s*1.532,2.107);
    craft::rod(solid,{6.347,1.364*s,2.269},mirror+vertical*.089,.017,iron,6);
    craft::rod(solid,{6.339,1.364*s,2.106},mirror+vertical*.074,.011,iron,5);
    craft::shell(solid,mirror,across,vertical,.147,.263,.052,
                 {{-.035,.016,iron},{-.019,0,sill},{.009,0,trim},{.021,.012,0x323b3b}},2);
}

// A recessed reflector, lens gasket, rim screws and shallow fluted glass
// leave the cast surround unlit. Only the optical centre uses emission.
const V optic(7.032,0,1.03);
craft::turn(solid,optic,ahead,24,{{-.031,.157,iron},{.009,.159,sill},
            {.039,.153,nickelled},{.055,.145,bright},{.058,.13,iron},
            {.051,.12,rubber},{.043,.115,0x897449},{.041,.097,0xcfb370},{.036,.084,0}});
craft::turn(glow,optic,ahead,24,{{.036,.086,0xb67735},{.045,.081,0xe7bc6b},
            {.051,.061,lamp},{.055,0}});
for(int i=0;i<4;i++){
    const double t=turn*(i+.5);
    craft::nut(solid,optic+V(.056,.138*std::cos(t),.138*std::sin(t)),ahead,.007,sill,5);
}
for(int i=-5;i<=5;i++){
    const double dy=i*.018,dz=std::sqrt(.111*.111-dy*dy);
    craft::rod(solid,optic+V(.058,dy,-dz),optic+V(.058,dy,dz),.0017,0xf3cf8c,4);
}
// Shallow convex gong bolted to the waist. The lacquer on 1059 is dark.
const V gong(7.037,0,1.365);
craft::turn(solid,gong,ahead,18,{{-.024,.119,rubber},{.029,.119,iron},
            {.036,.126,boston?0x221d1e:enamel},{.058,.122,boston?0x191719:enamel},
            {.086,.086,boston?0x272123:enamel},{.101,.032,sill},{.101,0}});
craft::nut(solid,gong+ahead*.099,ahead,.022,nickelled);
// The towing eye has a captive pin and a pair of welded mounting ears.
solid.box({7.117,0,.609},.037,.188,.114,iron);
for(int s:{-1,1}){
    solid.box({7.147,0,.609+s*.04},.113,.078,.014,sill);
    craft::nut(solid,{7.133,.072*s,.615},ahead,.013,trim,5);
}
craft::rod(solid,{7.176,0,.535},{7.176,0,.691},.015,nickelled,8);
craft::hoop(solid,{7.176,0,.509},across*.029,vertical*.029,.006,sill,8,4);
