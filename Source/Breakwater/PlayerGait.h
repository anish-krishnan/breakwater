#pragma once
#include "Life.h"
#include "OnFoot.h"

namespace bw {

// The third-person player has a world-space stance independent of the camera.
// Foot.phase advances from distance travelled and is shared with heel sounds.
struct PlayerGait {
    using XY=physics::XY;
    struct Sole {
        XY anchor{};
        double yaw=0.,lastPhase=0.,tilt=0.,lift=0.;
        bool planted=true;
    } soles[2];
    double yaw=0.,run=0.,travel=0.,turnRate=0.,glance=0.,pitch=0.;
    bool ready=false,reverse=false;
    double wavePose=-1.;

    static double angle(double x){return std::remainder(x,2.*pi);}
    static double response(double rate,double dt){return 1.-std::exp(-rate*dt);}
    static XY facing(double heading){return {std::cos(heading),std::sin(heading)};}

    // Match a sole contact patch to the ground on either side of a curb.
    // A rising toe is free to leave the surface, the opposite edge stays put.
    static life::Goal ankle(const Sole& sole,XY root,double heading){
        const auto axis=facing(sole.yaw);
        const auto local=life::yaw(-heading);
        const auto roll=life::pitch(sole.tilt);
        double height=-1.;
        const auto centre=sole.anchor-root;
        for(const double edge:{-.076,.168}){
            const V rel=roll.apply({edge,0.,-life::ankle});
            const auto point=sole.anchor+axis*edge;
            height=std::max(height,OnFoot::floorAt(point)-rel.z);
        }
        const double pivot=sole.tilt>0.?-.076:.168;
        const double shift=pivot-roll.apply({pivot,0.,-life::ankle}).x;
        const XY p=centre+axis*shift;
        return {local.apply({p.x,p.y,height+sole.lift}),life::yaw(sole.yaw-heading)*roll};
    }

    void stepSole(int leg,const OnFoot& foot,double dt,double phase){
        auto& shoe=soles[leg];
        const double flank=leg?1.:-1.;
        const XY origin=physics::at(foot.pose);
        const auto forward=facing(yaw),lateral=forward.right();
        const XY stance=origin+lateral*(flank*(.112-.028*travel-.018*run));
        const double duty=reverse?.511:.573-.273*run;
        const double stride=1.53+1.23*run;
        const double ahead=stride*(reverse?.247:.232-.126*run);
        const XY motion=forward*(reverse?-1.:1.);
        const double sign=reverse?-1.:1.;
        if(!ready){
            shoe.anchor=stance+forward*(.034*flank);
            shoe.yaw=yaw+.085*flank;
        }
        const bool idle=foot.speed<.085;
        const double swing=limit((phase-duty)/(1.-duty),0.,1.);
        const bool crossed=phase<shoe.lastPhase-.5;
        // During swing, predict the landing in world space. Interpolate from
        // the previous planted position. Only a missed reach or a sharp
        // change in travel direction can move an already planted foot.
        if(!idle && (swing>0. || crossed)){
            const double u=crossed?1.:swing;
            const double previous=shoe.lastPhase>duty?(shoe.lastPhase-duty)/(1.-duty):0.;
            const double a=life::smooth(previous),b=life::smooth(u);
            const double fraction=limit((b-a)/std::max(1.e-7,1.-a),0.,1.);
            const XY target=stance+motion*((ahead+stride*(1.-u)*(1.-duty))*travel);
            shoe.anchor=shoe.anchor+(target-shoe.anchor)*fraction;
            shoe.yaw+=angle(yaw+flank*.056-shoe.yaw)*fraction;
        }
        shoe.planted=swing==0.;
        shoe.lastPhase=phase;
        // Settle the last half-step, then hold both soles through breathing
        // and camera orbit. Do not freeze an elevated trailing foot mid-air.
        if(idle){
            const XY rest=stance+forward*(.034*flank);
            shoe.anchor=shoe.anchor+(rest-shoe.anchor)*response(12.,dt);
            shoe.yaw+=angle(yaw+flank*.085-shoe.yaw)*response(12.,dt);
        }
        // Do not let the legs cross during rapid pivots and collisions.
        const XY rel=shoe.anchor-origin;
        const double sideOffset=limit(flank*rel.dot(lateral),.064,.216);
        const double fore=limit(rel.dot(forward)*sign,reverse?-.423:-.553,.392)*sign;
        shoe.anchor=origin+lateral*(sideOffset*flank)+forward*fore;
        shoe.yaw=yaw+limit(angle(shoe.yaw-yaw),-.40,.40);
        const double heel=reverse?-19.:12.-6.*run;
        const double toe=reverse?26.:-42.-10.*run;
        // Starting from both feet together can stretch the trailing leg
        // before its usual toe-off. Roll over the sole as reach runs out.
        const double reach=life::smooth((-fore*sign-.156)/(reverse?.25:.35));
        const double toeOff=std::max(reach,life::smooth((phase-duty*.64)/(duty*.36)));
        const double landing=1.-life::smooth(phase/(duty*.187));
        const double tilt=phase<=duty?heel*landing*(1.-reach)+toe*toeOff:
            toe+(heel-toe)*life::smooth((swing-.15)/.78);
        const double lift=std::sin(pi*std::pow(swing,.84));
        if(idle){
            shoe.lift*=std::exp(-18.*dt);
            shoe.tilt*=std::exp(-18.*dt);
        }else{
            shoe.tilt=tilt*travel/life::degrees;
            shoe.lift=(.065+.129*run)*lift*lift*travel;
        }
    }

    // Walker3's right hand is a single continuous surface. Bend its distal
    // strip along an arc in bind space, keeping the back of the knuckles
    // outside the curl. Rotate the shading frame along with the fingers.
    struct HandPose { V point; life::Basis rotation; };
    static HandPose hand(V p,double curl,double turnPalm){
        auto fingers=life::roll(0.);
        if(curl>0.){
            const double d=std::max(0.,.829-p.z);
            const double bend=36.*curl;
            const auto r=life::roll(bend*d);
            // The relaxed fingertips already slope inward on the scan.
            const double fingerOffset=p.y-.188+curl*.022*life::smooth(d/.075);
            const double reach=d>0.?std::sin(bend*d*.5):0.;
            p.y=float(.188+.011*curl*life::smooth((.884-p.z)/.055)
                      -2.*reach*reach/bend+fingerOffset*r.y.y);
            if(d>0.)p.z=float(.829+r.y.z*(1./bend+fingerOffset));
            if(turnPalm==0.)return {p,r};
            fingers=r;
        }
        // Spread the palm rotation along the forearm. The wave faces the
        // listener even when the elbow is raised high beside the head.
        const auto r=life::yaw(-1.24*turnPalm*life::smooth((1.046-p.z)/.162));
        const V pivot(.003,.19,.90);
        return {pivot+r.apply(p-pivot),r*fingers};
    }

    Gait update(const OnFoot& foot,double time,double seconds,
                double punchPhase=-1.,double greetPhase=-1.,double aimYaw=0.){
        const double dt=limit(seconds,0.,.25);
        if(!ready)yaw=foot.pose.yaw;
        // Absolute phases share the gameplay clock. The shoulder leads the
        // arm, which reaches full extension exactly at the 40% contact cue.
        auto envelope=[](double t,double start,double peak,double release,double end){
            return life::smooth((t-start)/(peak-start))*(1.-life::smooth((t-release)/(end-release)));
        };
        const double strike=envelope(punchPhase,0.,.20,.60,1.);
        const double drive=envelope(punchPhase,.13,.37,.45,.74);
        const double extend=envelope(punchPhase,.17,.4,.425,.685);
        // A punch can interrupt a greeting. Keep the last raised-arm pose
        // as the source of the blend until the new animation takes over.
        if(punchPhase<0. || punchPhase>=.20)wavePose=greetPhase;
        const double wave=envelope(wavePose,0.,.26,.70,1.);
        const double focus=strike+wave*(1.-strike);
        const double speed=foot.speed;
        const double direction=std::atan2(foot.velocity.y,foot.velocity.x);
        const double intent=angle(direction-foot.pose.yaw);
        // Keep the torso forward for backpedalling. Hysteresis around the
        // diagonal avoids a half-turn every time the thumb crosses it.
        if(speed>.17)reverse=std::abs(intent)>(reverse?1.86:2.17) && speed<2.3;
        const double aim=direction+(reverse?pi:0.);
        const double walkStep=speed>.17?limit(angle(aim-yaw)*response(14.,dt),-7.*dt,7.*dt):0.;
        const double turnSpeed=punchPhase>=0.?17.:7.;
        const double faceStep=limit(angle(aimYaw-yaw),-turnSpeed*dt,turnSpeed*dt);
        const double rotationStep=walkStep+(faceStep-walkStep)*envelope(
            punchPhase>=0.?punchPhase:greetPhase,0.,.085,.63,1.);
        yaw=angle(yaw+rotationStep);
        turnRate+=((dt>0.?rotationStep/dt:0.)-turnRate)*response(10.,dt);
        run+=(life::smooth((speed-1.72)/2.63)-run)*response(13.,dt);
        travel+=(life::smooth(speed/.72)-travel)*response(14.,dt);
        const double orbit=angle(foot.pose.yaw-yaw);
        const double look=limit(orbit*life::degrees,-28.,28.)*(1.-life::smooth((std::abs(orbit)-1.16)/1.4));
        glance+=(look-glance)*response(6.,dt);
        pitch+=(limit(foot.pitch*20.,-13.,9.)-pitch)*response(6.,dt);
        const double phase=foot.phase;
        const double swing=std::cos(phase-.14)*travel*(reverse?-1.:1.);
        const double breath=std::sin(time*1.61);
        const double shift=std::sin(time*.67)*(1.-travel);
        const double sway=(-.025*std::sin(phase)*travel*(1.-.5*run)+.019*shift)*(1.-strike)
                         +.016*strike-.033*drive;
        const double twist=(4.7+3.3*run)*swing*(1.-focus)+5.*strike-17.*drive;
        // Transfer weight inside the existing support polygon before solving
        // either knee. The action never teleports the collision capsule.
        const double transfer=.089*drive-.018*strike;
        const double lean=limit(turnRate*speed*.72,-10.,10.);
        const auto pelvis=life::yaw(twist/life::degrees);
        Gait g{};
        g.root={foot.pose.x,foot.pose.y,yaw};
        g.ground=foot.floorZ;
        // A run compresses after heel strike and extends through flight.
        double height=g.ground+.899+.002*breath-travel*(.015+.019*run)-
            travel*(.019+.030*run)*std::cos(2.*phase-.38-run*1.12)-.027*strike+.011*drive;
        life::Goal goals[2];
        V hips[2],delta[2];
        for(int i=0;i<2;i++){
            const double t=phase/(2.*pi)+i*.5;
            stepSole(i,foot,dt,t-std::floor(t));
            goals[i]=ankle(soles[i],physics::at(foot.pose),yaw);
            hips[i]={0.,i?.089:-.089,0.};
            delta[i]=goals[i].position-pelvis.apply(hips[i])-V(transfer,sway,0.);
            const auto v=delta[i];
            const double reach=life::thigh+life::shin-.001;
            const double cap=v.z+std::sqrt(std::max(.001,reach*reach-v.x*v.x-v.y*v.y));
            const double soft=std::max(0.,.019-std::abs(height-cap));
            height=std::min(height,cap)-soft*soft/.076;
        }
        g.bones[0]={{transfer,sway,height-g.ground},0.,twist,0.};
        const double back=-1.3+.48*breath-(reverse?-1.:2.1)*travel-9.2*run;
        g.bones[11]={{0.,0.,.135+.002*breath},back,-2.1*twist+.21*glance,
                     lean-1.6*std::sin(phase)*travel-1.25*shift};
        g.lookYaw=.79*glance+twist*.91;
        g.lookPitch=pitch-back*.76;
        for(int i=0;i<2;i++){
            // Two-link IK in the current foot plane, then invert the hip
            // and shin frames to preserve the world-space sole orientation.
            const double a=life::thigh,b=life::shin;
            const V d=delta[i]-V(0.,0.,height);
            const double knee=-std::acos(limit((d.x*d.x+d.y*d.y+d.z*d.z-a*a-b*b)/(2.*a*b),-1.,1.));
            const double flex=std::atan2(d.x,std::hypot(d.y,d.z))-std::atan2(b*std::sin(knee),a+b*std::cos(knee));
            const auto upper=life::roll(std::atan2(-d.y,-d.z))*life::pitch(flex);
            g.bones[1+i]=(pelvis.inverse()*upper).local(hips[i]);
            g.bones[5+i]={{0.,0.,-a},knee*life::degrees,0.,0.};
            g.bones[9+i]=((upper*life::pitch(knee)).inverse()*goals[i].orientation).local({0.,0.,-b});
            const double flank=i?1.:-1.;
            const double arm=flank*swing;
            g.bones[3+i]={{.014,.185*flank,.379},-5.2-4.*travel-16.*run+arm*(16.+13.*run)+.87*breath,
                         -flank*(2.+5.*run),-flank*(6.8+1.2*travel+3.4*run)-.52*lean};
            g.bones[7+i]={{0.,0.,-.307},13.+9.*travel+51.*run+arm*(6.+5.*run),0.,0.};
        }
        // Use captured cycles during forward travel. Give the directional
        // pose control through backpedals, tight turns and gestures.
        const double balance=1.-life::smooth(std::abs(turnRate)/5.);
        capture::locomotion(g,phase,1,reverse?0.:.91*balance*travel*(1.-focus),run);
        if(focus>0.){
            auto blend=[](double& value,double target,double weight){value+=(target-value)*weight;};
            auto& spine=g.bones[11];
            auto& shoulder=g.bones[4];
            auto& elbow=g.bones[8];
            if(wave>0.){
                const double beat=2.*pi*(wavePose-.25)/.231;
                const double ripple=std::sin(beat)*envelope(wavePose,.18,.32,.59,.79);
                spine.yaw-=6.*wave;
                spine.roll-=3.*wave;
                blend(shoulder.pitch,82.+2.*std::sin(beat-.6),wave);
                blend(shoulder.yaw,13.,wave);
                blend(shoulder.roll,-32.-4.*ripple,wave);
                blend(elbow.pitch,94.+4.*ripple,wave);
                elbow.roll-=20.*ripple*(1.-strike);
                g.palmTurn=wave*(1.-strike);
            }
            if(strike>0.){
                blend(spine.yaw,9.-28.*drive,strike);
                blend(spine.pitch,-3.-10.*drive,strike);
                blend(spine.roll,3.-7.*drive,strike);
                blend(shoulder.pitch,15.+76.*extend,strike);
                blend(shoulder.yaw,-12.+31.*extend,strike);
                blend(shoulder.roll,-19.+14.*extend,strike);
                blend(elbow.pitch,98.-81.*extend,strike);
                // The left sleeve is joined to clothing on the source scan.
                // Keep its counter-swing small to avoid stretching the seam.
                blend(g.bones[3].pitch,7.-14.*drive,strike);
                blend(g.bones[7].pitch,31.,strike);
                g.handCurl=envelope(punchPhase,.015,.205,.61,.94);
                g.attention=.76*strike;
            }
            blend(g.lookYaw,limit(angle(aimYaw-yaw)*life::degrees-twist-spine.yaw,-43.,43.),focus);
            blend(g.lookPitch,-.78*spine.pitch-6.*envelope(wavePose,.09,.20,.22,.36)*(1.-strike),focus);
        }
        ready=true;
        return g;
    }
};
}
