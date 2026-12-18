// Upper level of the Sabella Building. The restaurant architect described
// a red exterior, floor-to-ceiling windows and a raised dining platform.
// Give the dining room a shallow return on each street with a common floor.
// Actual booth positions, finishes and lighting remain visual estimates.
void arcades(double width,int n,RGB redPaint,double depth) const {
    const double pitch=width/n;
    rect(wall,0,-depth,9.512,width,6.016,0x54322a);
    box(0,.14,6.61,width,.54,.24,0x85403b);
    box(0,.143,6.452,width,.349,.074,0x57211d);
    for(int i=0;i<n;++i){
        const double x=(i+.5-.5*n)*pitch;
        const double open=pitch-.56;
        // Inset veneer panels and ceiling beams. They are easiest to see
        // from the opposite pavement looking up through the curved panes.
        box(x,-depth*.5,12.272,.176,depth,.315,0x452920);
        rect(wall,x,-depth+.037,9.516,pitch-.139,4.94,i%3?0x62352e:0x3c2c28);
        for(int j:{-1,1}){
            double u=x+.931*j;
            rect(wall,u,-depth+.069,9.114,1.318,1.57,0x302827);
            rect(wall,u,-depth+.077,9.114,1.221,1.452,0xce9563);
            rect(wall,u,-depth+.09,9.114,1.061,1.312,(i+j)%3?0x763a29:0x345257);
            rect(wall,u,-depth+.101,8.871,1.061,.352,0x4d3531);
            box(u,-1.112,7.447,1.432,.883,.094,0x906447);
            box(u,-1.103,7.008,.109,.125,.694,frame);
            for(int k:{-1,1})
                box(u,-1.107+.585*k,7.154,1.46,.169,1.067,0xe07c3730);
            box(u+.47*j,-1.163,7.62,.166,.181,.269,0xe5d7b7);
        }
        rect(lit,x,-depth+.172,11.531,pitch-.184,.051,0xc8824b);
        const double drop=9.238+.164*((i+1)%3);
        // Brass shades with visible diffusers and open undersides.
        for(int j:{-1,1}){
            const double u=x+j*.85;
            const V c=pos(u,-1.34,drop);
            rect(wall,u,-1.34,(12.47+drop)*.5,.025,12.47-drop,iron);
            auto rim=[&](int k,double rad,double z){
                return c+V(rad*std::cos(k*pi/4.),rad*std::sin(k*pi/4.),z);
            };
            for(int k=0;k<8;k++){
                wall.quad(rim(k,.264,0),rim(k+1,.264,0),rim(k+1,.086,.262),rim(k,.086,.262),0xb16e36);
                lit.tri(c-V(0,0,.051),rim(k+1,.253,0),rim(k,.253,0),0xffcf89);
            }
        }
        rect(glazing,x,.095,8.16,open,2.94,0x8fa8b9);
        for(int j=-1;j<=1;++j)box(x+open*.25*j,.138,8.16,.063,.147,2.95,iron);
        box(x,.144,9.06,open,.152,.059,iron);
        for(int j:{-1,1}){
            const double u=x+j*(open*.5+.14);
            box(u,-.096,9.513,.28,.536,5.947,redPaint);
            box(u,.166,8.13,.232,.314,3.05,redPaint);
            box(u,.213,9.543,.307,.418,.188,0x873129);
            rect(wall,u,.326,8.089,.078,2.412,0x80251d);
        }
        const double rise=std::min(2.2,open*.48);
        arch(x,.34,9.63,open,rise,.227,redPaint);
        for(int k=0;k<20;++k){
            auto crown=[&](int j,double v,bool top){
                double a=pi*j/20.;
                return pos(x+open*.5*std::cos(a),v,top?12.45:9.616+rise*std::sin(a));
            };
            glazing.tri(pos(x,.095,9.592),crown(k+1,.095,false),crown(k,.095,false),0x8fa8b9);
            wall.quad(crown(k,.14,false),crown(k+1,.14,false),
                      crown(k+1,.14,true),crown(k,.14,true),0x8b3129);
        }
        for(int k=1;k<6;++k){
            double a=k*pi/6.;
            wall.pole(pos(x,.164,9.62),pos(x+open*.5*std::cos(a),.164,9.62+rise*std::sin(a)),.033,iron,4);
        }
        box(x,.205,9.616,open,.216,.114,redPaint);
    }
    box(0,.096,12.42,width+.09,.6,.27,redPaint);
    box(0,.115,12.62,width+.16,.71,.14,creamPaint);
    box(0,.126,12.773,width+.23,.774,.147,0x713630);
    box(0,.249,12.203,width,.336,.066,0x542425);
}
