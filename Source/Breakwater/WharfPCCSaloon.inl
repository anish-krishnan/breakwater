// Only visible through the glazing. Closed car. The ceiling and recessed
// seats occlude one another in the moving view down the car's centre aisle.
constexpr RGB tusk=0xc1b697,steelBlue=0x495659,stainless=0x9b9a8c;
solid.box({0,0,.817},12.764,2.627,.065,0x34332f);
solid.box({0,0,2.491},12.764,2.627,.096,0x635d4e);
for(int flankSign:{-1,1}){
    const double y=flankSign*.789;
    solid.box({0,flankSign*1.327,1.15},12.775,.043,.569,0x625845);
    solid.box({0,flankSign*1.316,1.429},12.753,.077,.052,0x9c8a6a);
    solid.box({0,flankSign*1.307,2.264},12.744,.083,.208,tusk);
    solid.pole({-5.348,flankSign*.462,2.309},{4.835,flankSign*.462,2.309},.023,stainless,6);
    for(int j=0;j<12;++j){
        if(flankSign>0 && (j==5 || j==6))continue;
        const double x=-5.46+.798*j;
        const RGB hide=boston?(j%3?0x693a2a:0x774637):(j%3?0x27433a:0x3b5047);
        solid.box({x,y,1.176},.497,.848,.109,hide);
        solid.box({x-.249,y,1.398},.102,.846,.474,hide);
        solid.box({x-.249,y,1.654},.092,.822,.044,steelBlue);
        solid.pole({x-.249,y-.319,1.739},{x-.249,y+.319,1.739},.019,stainless,6);
        for(double off:{-.319,.319})
            solid.pole({x-.249,y+off,1.668},{x-.249,y+off,1.743},.019,stainless,5);
        if(j%3==2)solid.pole({x-.25,flankSign*.406,.85},{x-.25,flankSign*.406,2.427},.024,stainless,6);
    }
    for(int i=0;i<5;i++){
        const double x=-4.747+i*2.24;
        solid.box({x,flankSign*.684,2.432},1.94,.15,.065,steelBlue);
        glow.box({x,flankSign*.684,2.395},1.834,.092,.014,0xe2d09f);
    }
}
// Cab glass, operator's sun visor, padded seat, standee poles and fare box.
solid.box({5.164,-.131,1.679},.086,.074,1.588,tusk);
solid.box({5.164,-.73,1.481},.088,1.207,.391,steelBlue);
solid.box({5.503,-.63,1.537},.154,.536,.746,0x292721);
solid.box({5.503,-.63,1.936},.153,.481,.135,0x383631);
solid.box({5.682,-.63,1.137},.561,.525,.122,0x353632);
solid.box({6.267,-.535,1.386},.456,1.236,.131,iron);
solid.box({6.357,-.528,1.491},.218,1.084,.14,steelBlue);
solid.box({6.248,-.595,2.194},.072,.951,.207,0x353325);
solid.box({5.408,.294,1.174},.319,.343,.615,steelBlue);
solid.box({5.408,.294,1.606},.398,.319,.287,0x273236);
solid.box({5.404,.294,1.769},.421,.342,.044,0x817c6e);
solid.pole({5.115,.62,.847},{5.115,.62,2.42},.026,0xae8d4d,7);
solid.pole({4.732,1.116,.847},{4.732,1.116,2.448},.032,0xb99f64,7);
for(double y:{-.986,-.086,.512})
    solid.pole({6.302,y,1.424},{6.302,y,2.369},.021,0x4f5550,6);
if(signs){
    solid.box({6.56,.513,1.572},.051,.462,.227,0x232b2b);
    wharf::print::text(*signs,{6.592,.513,1.577},{0,-1},"F",.267,.165,0xe5ddc4,false,wharf::print::Narrow);
}
// Rivets sit below the rub strip. Both door sets interrupt the seam.
for(int s:{-1,1}){
    for(int i=0;i<13;++i){
        V at(-5.709+i*.869,s*1.369,1.317);
        if(s>0 && ((at.x>-1.6 && at.x<0) || at.x>4.68))continue;
        craft::nut(solid,at,{0,double(s),0},.012,sill,5);
    }
}
