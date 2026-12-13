#pragma once
#include <cmath>
#include <algorithm>

namespace bw {
// Fixed control points across a bumper or along a door. Store permanent
// compression independently of the mesh so two strikes can leave two dents.
struct PanelDamage {
    static constexpr int intervals=8;
    double knots[4][intervals+1]={};
    double strongest[4]={},location[4]={};
    int revision=0;
    static double span(int panel){return panel<2?1.:1.75;}
    void stamp(int panel,double along,double energy){
        if(energy<.0001)return;
        const double half=span(panel);
        const double at=std::clamp(along,-half,half);
        const double width=(panel<2?.39:.46)+.54*std::min(1.,energy);
        if(energy>strongest[panel]){
            strongest[panel]=energy;
            location[panel]=at;
        }
        double delta=0.;
        for(int i=0;i<=intervals;i++){
            const double dx=(half*(2.*i/intervals-1.)-at)/width;
            const double amount=energy*std::exp(-1.35*dx*dx);
            double& value=knots[panel][i];
            const double before=value;
            value=std::min(1.,value+amount);
            delta=std::max(delta,value-before);
        }
        if(delta>=.004)++revision;
    }
    double sample(int panel,double x,double total)const{
        if(!strongest[panel])return total;
        const double u=(.5+.5*std::clamp(x/span(panel),-1.,1.))*intervals;
        const int i=std::min(int(u),intervals-1);
        const double t=u-i;
        // Cubic interpolation keeps normals continuous across each knot.
        const auto* p=knots[panel];
        const double a=p[i],b=p[i+1];
        const double m=.5*(b-p[std::max(0,i-1)]),n=.5*(p[std::min(intervals,i+2)]-a);
        const double value=a+t*(m+t*(3.*(b-a)-2.*m-n+t*(m+n-2.*(b-a))));
        return .08*total+.92*std::clamp(value,0.,total);
    }
};
}
