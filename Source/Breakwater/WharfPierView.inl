// The west side of Pier 39 is visible along the eastern Jefferson axis.
// The DataSF survey merges its short, gabled waterfront buildings into
// the same ring as a garage. Dress that ring without displacing it. This
// is distant scenery based on the Embarcadero Historic District account,
// not a survey of the retail units or a live berthing plan.
namespace outlook {
inline void pier(Mesh& m){
    const V longAxis(-.2969,.9548),outside(-.9548,-.2969),up(0,0,1);
    const V base(474.22,0,.12);
    auto at=[&](double x,double y,double h){return base+longAxis*x+outside*y+up*h;};
    auto panel=[&](double u,double v,double z,double w,double h,RGB tone){
        m.quad(at(u-w*.5,v,z-h*.5),at(u-w*.5,v,z+h*.5),at(u+w*.5,v,z+h*.5),
               at(u+w*.5,v,z-h*.5),tone);
    };
    constexpr RGB wood[]={0x997159,0xab9073,0x836452,0x9c815d,0xc4af8d};
    constexpr RGB frame=0x4d4942,windows=0x374c54,darkRoof=0x535752;
    for(int i=0;i<7;i++){
        double u=-50.+15.01*i;
        const double d=1.416+.622*((i*5)%3);
        const double ridge=13.66+.949*(i%3),eave=11.89;
        RGB timber=wood[i%5];
        m.box(at(u,d-5.85,5.602),15.03,11.70,12.667,timber,1.87226);
        m.tri(at(u-7.5,d,eave),at(u,d,ridge),at(u+7.5,d,eave),timber);
        for(double dir:{-1.,1.}){
            double w=u+dir*7.68;
            V high=at(u,d+.45,ridge+.09),low=at(w,d+.45,eave);
            m.quad(high,low,low-outside*13.,high-outside*13.,darkRoof);
            strip(m,high,low,.31,0x514435);
        }
        panel(u,d+.08,.44,15.,1.48,0x514739);
        panel(u,d+.25,5.914,15.,.631,frame);
        for(int j=-2;j<=2;j++){
            double x=u+j*2.769;
            for(int k=0;k<2;k++){
                double z=3.45+k*5.15;
                panel(x,d+.045,z,2.591,3.383,0xd7cfb9);
                panel(x,d+.106,z,2.251,3.026,(k+j)%3?windows:0x52636a);
                panel(x,d+.169,z+.644,2.342,.126,frame);
                panel(x,d+.169,z,.142,3.126,frame);
            }
        }
        panel(u,d+1.441,6.328,15.,.199,frame);
        panel(u,d+1.441,5.157,15.,.423,0x6b5746);
        for(int j=-3;j<=3;j++){
            double x=u+j*2.12;
            panel(x,d+1.419,5.764,.136,1.391,frame);
            if(j%3==0)panel(x,d+1.419,2.46,.338,5.344,0x604938);
        }
        if(i%3==0){
            V high=at(u,d,ridge+5.284);
            strip(m,at(u,d,ridge-.085),high,.161,0xb6b2a7);
            m.tri(high,high+longAxis*2.717-up*.746,high-up*1.424,i%2?0xc3b299:0x9e463b);
        }
    }
    // Open bays of the garage on Beach. Keep all projection on the
    // building side of the sidewalk, and leave the Powell street gap.
    for(int i=0;i<3;i++){
        double z=1.968+3.777*i;
        m.box({301.34,62.46,z},.34,49.923,2.614,0x38434a);
        m.box({359.87,93.58,z},106.96,.377,2.614,0x3c4650);
        m.box({359.87,93.65,z+1.562},107.71,.574,.492,0x988b78);
    }
    for(int i=0;i<11;i++)m.box({301.102,38.142+i*4.832,6.23},.474,.514,12.1,0xb4a28c);
    for(int i=0;i<19;i++)m.box({307.86+i*5.772,93.801,6.16},.613,.491,12.01,0xaf9e89);
    // Layer a few sailboat masts between the palm line and the eastern
    // timber frontage. Hulls sit behind the distant plaza and seawall.
    for(int i=0;i<15;i++){
        V p(392.+std::sin(i*3.856)*16.,9.64-i*6.067,-.415);
        double h=10.74+3.574*std::sin(i*1.477)+.672*(i%5);
        V crown=p+up*h;
        strip(m,p,crown,.157,i%2?0x6e7471:0xb4b2a7);
        strip(m,crown-up*4.+V(0,-1.406),crown-up*4.+V(0,1.406),.161,0x777e7a);
        if(i%3==0)strip(m,crown,p+V(0,4.937,0),.083,0x675b51);
    }
}
} // namespace outlook
