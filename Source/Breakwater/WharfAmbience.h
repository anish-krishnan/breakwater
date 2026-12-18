#pragma once
#include "Drive.h"

// One game-thread voice mixed alongside footsteps, before MotorSound's
// soft clipper. Coordinates in metres. No assets, audio callbacks or shared
// random state. Timers and smoothing advance only for rendered samples.
namespace bw {
struct WharfAmbience {
    static constexpr int rate=48000;

    void listen(const Drive& d){
        walking=d.wharf && d.parked && !d.demo && !d.race.active;
        if(!walking)return;
        listenAt(d,d.driver);
    }
    void listenAt(const Drive& d,const Pose& p){
        walking=true;
        auto range2=[&](double x,double y){
            const double dx=p.x-x,dy=p.y-y;
            return dx*dx+dy*dy;
        };
        // The buildings shelter Beach. Air and water are more exposed
        // beyond the north curb and on the open side of Taylor.
        const double gap=1./(1.+p.x*p.x/289.);
        shoreTarget=limit((10.-p.y)/47.+.23*gap,0.,1.);
        // Centre the clang on the cab end of the two parked F-line cars
        // from WharfWorld.inl. Suppressed outside their immediate blocks.
        double r2=std::min(range2(wharfPath::platform-5.8,wharfPath::track),
                           range2(-149.6,90.8));
        bellTarget=std::max(0.,1.-r2/1156.)/std::sqrt(1.+r2/169.);
        // Add energies, not amplitudes, so a convoy does not drown out
        // the heel strikes. Idle and parked vehicles make no tire noise.
        double energy=0.,loudest=0.;
        for(int i=0;i<d.activeTraffic();++i){
            const auto& q=d.cars[i].pose;
            const double distance2=range2(q.x,q.y);
            if(distance2>=6400.)continue;
            const auto& v=d.cars[i].velocity;
            const double speed2=std::min(v.dot(v),13.5*13.5);
            const double amount=.01*speed2*(1.-distance2/6400.)/(1.+distance2/52.);
            energy+=amount;
            if(amount>loudest){
                loudest=amount;
                const double radial=((q.x-p.x)*v.x+(q.y-p.y)*v.y)/std::sqrt(1.+distance2);
                const double hz=(d.tallCar(i+1)?72.:86.)+std::sqrt(speed2)*5.8;
                exhaustTarget=(2.*pi/rate)*hz*(1.-limit(radial/343.,-.08,.08));
            }
        }
        passTarget=std::sqrt(std::min(energy,1.96));
    }

    double sample(){
        if(!walking && level==0.)return 0.;
        // Fade independently of the parked engine. Stop work completely
        // after re-entry, retaining the event cooldown between visits.
        level+=walking?(1.-level)*.000147:-level*.00039;
        if(!walking && level<.00002){
            level=shore=passing=proximity=0.;
            bellLeft=callLength=0;
            return 0.;
        }
        shore+=.00010*(shoreTarget-shore);
        passing+=.00043*(passTarget-passing);
        proximity+=.00023*(bellTarget-proximity);
        if(--driftLeft<=0){
            driftLeft=rate/3+int(unit()*rate*.72);
            windTarget=.55+unit()*.97;
            swellTarget=.57+unit()*.88;
        }
        gust+=.000037*(windTarget-gust);
        swell+=.000055*(swellTarget-swell);

        // Independent coloured-noise bands. The second pole takes the
        // digital edge off the rolling sound. Reject subsonic energy.
        const double roadNoise=noise(roadSeed),windNoise=noise(windSeed);
        const double rumble=low.pass(roadNoise,.022,.0053);
        const double rubber=tire.pass(roadNoise,.198,.056);
        exhaust+=.000195*(exhaustTarget-exhaust);
        const double growl=piston.tick(roadNoise,exhaust,.103);
        const double body=shaft.tick(roadNoise,exhaust*2.014,.162);
        const double tread=wheel.tick(roadNoise,.101,.52);
        // A single soft exhaust order follows the loudest traffic source.
        // The parabolic waveform stays continuous as its phase wraps.
        phase+=exhaust*(1.+.23*rumble)/pi;
        if(phase>=1.)phase-=2.;
        const double pulse=phase*(1.-std::abs(phase))*(.025+.074*rumble);
        const double moving=.098*rumble+.006*rubber+.009*growl+
            passing*(.104*rumble+.032*rubber+.036*growl+.014*body+.019*tread+passing*pulse);
        const double breath=air.pass(windNoise,.058,.012);
        const double rustle=spray.pass(windNoise,.283,.095);
        const double wind=(.034+.043*shore)*gust*breath+(.002+.014*shore*swell)*rustle;
        double scene=moving+wind;
        if(walking && --birdWait<=0){
            if(shore>.39){
                callLength=int((.35+.15*unit())*rate);
                callLeft=callLength;
                throat=beak={};
                callPitch=.104+.016*unit();
                birdWait=int((22.+unit()*26.)*rate);
            }else birdWait=int((2.+5.*unit())*rate);
        }
        if(callLength>0)scene+=call(windNoise,roadNoise);
        if(walking && --bellWait<=0){
            if(proximity>.12){
                strike();
                bellWait=int(rate*(38.+unit()*49.));
            }else bellWait=int(rate*(3.+unit()*4.));
        }
        if(bellLeft>0){
            --bellLeft;
            attack+=(1.-attack)*.006;
            clapper*=.997;
            double ring=0.;
            for(auto& partial:bell)ring+=partial.tick();
            scene+=proximity*attack*(ring+clapper*rubber);
        }
        return level*scene;
    }

private:
    // Damped, noise-excited resonances. Keep the frequency coefficients
    // in radians per sample and below .5, well within the stability limit.
    struct Resonance {
        double position=0.,velocity=0.;
        double tick(double excitation,double speed,double damping){
            position+=speed*velocity;
            velocity+=speed*(excitation-position-damping*velocity);
            return velocity;
        }
    };
    struct Band {
        double first=0.,second=0.,bass=0.;
        double pass(double value,double top,double bottom){
            first+=top*(value-first);
            second+=top*(first-second);
            bass+=bottom*(second-bass);
            return second-bass;
        }
    };
    // A few inharmonic modes of a small bronze bell. A close pair beats
    // slowly in the decay. Only the strike needs trigonometric functions.
    struct Mode {
        double a=0.,b=0.,k=0.,decay=0.;
        void start(double hz,double gain,double seconds){
            a=0.;
            b=gain;
            k=2.*std::sin(pi*hz/rate);
            decay=std::exp(-1./(seconds*rate));
        }
        double tick(){
            a+=k*b;
            b-=k*a;
            a*=decay;
            b*=decay;
            return a;
        }
    };
    static double noise(std::uint32_t& state){
        state=state*1664525u+1013904223u;
        return double(state>>8)/8388608.-1.;
    }
    double unit(){return .5+.5*noise(eventSeed);}
    void strike(){
        const double f=478.+unit()*13.;
        bell[0].start(f,.0097,.43);
        bell[1].start(f+3.68,.0055,.38);
        bell[2].start(f*1.773,.0071,.29);
        bell[3].start(f*2.137,.0058,.14);
        bell[4].start(f*3.761,.0046,.083);
        bell[5].start(f*5.637,.0039,.031);
        bellLeft=rate*3;
        attack=0.;
        clapper=.063;
    }
    // A distant gull's short, hoarse descending call. Both formants are
    // excited by noise with a little irregularity in their common pitch.
    double call(double windNoise,double roadNoise){
        const double t=1.-double(callLeft)/callLength;
        const double lift=std::min(1.,t*6.);
        const double shape=.79+.21*lift-.36*t*t-.14*t;
        const double frequency=callPitch*(shape+air.first*.15);
        const double body=throat.tick(windNoise,frequency,.012);
        const double rasp=beak.tick(roadNoise,frequency*1.976,.044);
        const double envelope=lift*std::min(1.,(1.-t)*2.31);
        if(--callLeft==0)callLength=0;
        return shore*envelope*(body*.00245+rasp*.0043);
    }
    Resonance throat,beak;
    int birdWait=rate*9,callLeft=0,callLength=0;
    double callPitch=.12;
    Band low,tire,air,spray;
    Resonance piston,shaft,wheel;
    double exhaust=.014,exhaustTarget=.014,phase=0.;
    Mode bell[6];
    bool walking=false;
    std::uint32_t roadSeed=0x418c53b1u,windSeed=0xc9916a69u,eventSeed=0x7321dba3u;
    int driftLeft=0,bellLeft=0,bellWait=rate*4;
    double level=0.,shoreTarget=0.,shore=0.,passTarget=0.,passing=0.;
    double bellTarget=0.,proximity=0.,clapper=0.,attack=0.;
    double windTarget=1.,gust=1.,swellTarget=1.,swell=1.;
};
} // namespace bw
