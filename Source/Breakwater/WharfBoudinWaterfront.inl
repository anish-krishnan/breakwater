// Pier-side elevation. Keep the balcony inscription, scored loaf mural,
// folded metal apron and double-height entry visible from the waterfront.
{
    auto back=[&](double x,double d,double z,double w,double h,RGB ink){
        const V c=p(x,-depth-d,z),u=right*(w*.5*sx),v=up*(.5*h);
        solid.quad(c+u-v,c+u+v,c-u+v,c-u-v,ink);
    };
    auto fold=[&](double l,double r,double lower,double upper){
        const size_t begin=solid.data.size();
        ribs(l,r,lower,upper,.046);
        for(size_t j=begin;j<solid.data.size();j++){
            auto& v=solid.data[j];
            v.pos.y=2.*frontage-depth-v.pos.y;
            v.n.y=-v.n.y;
        }
        for(size_t j=begin;j<solid.data.size();j+=3)std::swap(solid.data[j],solid.data[j+1]);
    };
    for(int j=0;j<12;j++){
        const double x=(j+.5)*pitch;
        if(j==1||j==2||j==5||j==6)continue;
        box(x,-depth-.061,.278,pitch,.169,.526,edge);
        fold(x-.5*pitch,x+.5*pitch,.534,1.967);
        fold(x-.5*pitch,x+.5*pitch,4.03,5.793);
        back(x,.025,3.018,pitch,2.131,steel);
        back(x,.025,7.374,pitch,3.251,steel);
        for(int k=-3;k<=3;k++){
            double u=x+k*pitch/7.;
            for(int h=0;h<2;h++){
                back(u,.033,2.495+1.013*h,.779,.947,(j+k)%3?0x526570:0x4a6169);
                back(u,.033,6.589+1.552*h,.779,1.494,k%2?0x38474e:0x3e4e59);
            }
            if(k%3==0){
                back(u,.044,7.912,.036,.882,steel);
                back(u,.048,7.413,.225,.192,0x704436);
                back(u,.051,7.364,.218,.046,0xc48741);
            }
        }
        for(int s:{-1,1}){
            const V c=p(x,-depth-.079,s==-1?3.018:7.374);
            V u=right*(pitch*.489*sx),v=up*(s==-1?1.037:1.595);
            glassMesh.quad(c+u-v,c+u+v,c-u+v,c-u-v,window);
        }
        for(double z:{1.956,4.033,5.792,8.981})
            box(x,-depth-.103,z,pitch,.185,.081,steel);
    }
    for(int j=0;j<=12;j++){
        if(j==6||j==2)continue;
        const double x=j*pitch+(j==0?.18:j==12?-.18:0.);
        const double w=j==5||j==7?.737:.366;
        box(x,-depth-.043,4.717,w,.402,9.409,stone);
        box(x,-depth-.121,.334,w+.032,.294,.616,0x888a83);
    }
    // Rear mural on the return wall beside the large roundel.
    for(int s:{-1,1}){
        V center=p(12.1+3.919*s,-20.831,5.317);
        auto pt=[&](double x,double y,double z){return center+right*(s*y)+south*(s*x)+up*z;};
        auto skin=[&](int k,double r,double d){
            double a=pi*k/18.,x=r*.951*std::sin(a),z=r*3.141*std::cos(a);
            return pt(x+.061*std::sin(z*3.71),d,z);
        };
        for(int k=0;k<36;k++){
            solid.quad(skin(k,1.,.015),skin(k+1,1.,.015),skin(k+1,.779,.015),skin(k,.779,.015),0x8d4626);
            solid.tri(skin(k,.779,.015),skin(k+1,.779,.015),center+right*(s*.015),k%3?0xd28639:0xe49b48);
        }
        for(int k=-2;k<=2;k++){
            double h=k*.975,w=.711-.041*std::abs(k);
            for(int j=0;j<8;j++){
                auto slash=[&](int n,double sideShift){
                    double t=.125*n;
                    return pt((t-.5)*w*2.,.031,h-.933*(t-.5)+sideShift*(.022+.202*std::sin(pi*t)));
                };
                solid.quad(slash(j,-1),slash(j+1,-1),slash(j+1,1),slash(j,1),j%2?0xffcf76:0xf6c270);
            }
        }
    }
    // Cafe doors and bay view terrace.
    back(door,.017,4.54,11.228,8.974,steel);
    for(int j=-5;j<=5;j++){
        double x=door+j*.984;
        back(x,.026,2.196,.937,4.015,0x49616a);
        back(x,.026,6.872,.917,3.824,0x3b4a51);
        back(x,.033,7.672,.876,1.126,0x547480);
        back(x,.038,3.776,.911,.043,0x9f855e);
        if(std::abs(j)<2){
            back(x,.057,1.451,.882,2.414,0x33444c);
            back(x,.087,1.401,.787,.051,zinc);
        }
    }
    for(double z:{.33,2.773,5.008,7.098,8.796})
        box(door,-depth-.082,z,10.924,.154,.117,steel);
    for(int s:{-1,1}){
        const V c=p(door,-depth-.159,s==-1?2.236:6.863),u=right*(5.412*sx),v=up*(s==-1?2.071:1.933);
        glassMesh.quad(c+u-v,c+u+v,c-u+v,c-u-v,window);
    }
    box(door,-depth-.76,4.506,11.148,1.58,.55,steel);
    box(door,-depth-1.52,5.843,11.146,.08,.074,steel);
    for(int s:{-1,1})box(door+s*5.53,-depth-.811,5.84,.069,1.426,.084,steel);
    for(int j=-17;j<=17;j++)box(door+j*.325,-depth-1.52,5.309,.035,.036,1.119,steel);
    for(int j=-5;j<=5;j++)box(door+j*1.074,-depth-1.553,4.514,.077,.14,.569,0x283236);
    box(door,-depth-.471,9.196,10.374,.974,.227,steel);
    for(int j=-3;j<=3;j++){
        double u=door+j*1.488;
        box(u,-depth-.732,5.179,.083,.079,.779,steel);
        box(u,-depth-.732,5.565,.866,.772,.074,0x80482c);
        box(u,-depth-.732,8.798,.023,.028,.793,edge);
        solid.pole(p(u,-depth-.732,8.169),p(u,-depth-.732,8.448),.131,brass,10);
        glow.pole(p(u,-depth-.732,8.159),p(u,-depth-.732,8.225),.125,ivory,8);
    }
    box(door,-depth-1.623,5.153,10.598,.081,.617,0x9a2531);
    for(double z:{4.902,5.414})back(door,1.676,z,10.483,.019,brass);
    for(int s:{-1,1})for(int k=0;k<3;k++)back(door+4.769*s,1.677,5.159+(k-1)*.066,k==1?.411:.217,.019,ivory);
    wharf::print::text(printLayer,p(door,-depth-1.692,5.169),right*-1,"Restaurant & Bar Upstairs",
                       8.174,.267,ivory,false,wharf::print::Italic,.018);
}
