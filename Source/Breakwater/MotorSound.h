#pragma once
#include "MotorState.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundWaveProcedural.h"

static void MotorSound(UAudioComponent* Audio, double Rpm, double Pedal, double SpeedMS,
                       double SlipRadians, double Handbrake, double ShiftRemaining, bw::MotorState& S,
                       double Impact=0.,double ImpactSpeed=0.,const bw::Drive* Sim=nullptr,
                       TArray<uint8>* RecordedPCM=nullptr,int32 FrameSamples=0){
    auto* Wave=IsValid(Audio)?Cast<USoundWaveProcedural>(Audio->GetSound()):nullptr;
    if(!RecordedPCM && !Wave)return;
    // Fill only what was consumed. No render-thread callback holds a pointer to the pawn.
    constexpr int32 Chunk=1024, Target=4608;
    int32 Needed=RecordedPCM?FrameSamples:Target-Wave->GetAvailableAudioByteCount()/int32(sizeof(int16));
    const bool Changing=ShiftRemaining>0.;
    if(Changing&&!S.shifting)S.thump=1.;
    S.shifting=Changing;
    // Latch frame impulses even if the procedural queue is currently full.
    if(Impact>S.contactLevel){

        const double Level=FMath::Clamp(Impact,0.,1.);
        const double Hard=FMath::Clamp(FMath::Abs(ImpactSpeed)/17.,0.,1.);
        S.hit=FMath::Max(S.hit,Level*(.58+.42*Hard));
        S.metal=FMath::Max(S.metal,Level*(.25+.75*Hard));
        S.chips=FMath::Max(S.chips,Level*Hard*Hard);
        S.velocity=FMath::Clamp(S.velocity+S.hit,-1.3,1.3);
    }
    S.contactLevel=Impact;
    double Dirt=0.,Drag=0.;
    if(Sim){
        for(double Amount:Sim->ride.loose)Dirt+=.25*Amount;
        Drag=Sim->scrape;
        S.body=FMath::Max(S.body,FMath::Max(Sim->ride.bump,.52*Sim->personImpact));
        S.pebble=FMath::Max(S.pebble,.82*Sim->clatter);
    }
    const int Light=Sim && Sim->race.active?Sim->race.countdown():-1;
    if(Light!=S.startLight){
        S.startLight=Light;
        S.signalSamples=Light<0?0:bw::MotorState::rate/(Light?8:3);
    }
    if(Needed<=0)return;
    const double Revs=FMath::Clamp(Rpm,650.,10000.);
    const double Load=FMath::Clamp(Pedal,0.,1.);
    const double Speed=FMath::Abs(SpeedMS);
    const double Roll=FMath::Clamp(Speed/33.,0.,1.);
    const double Skid=FMath::Clamp((FMath::Abs(SlipRadians)-.065)*5.+Handbrake*.88,0.,1.)
                     *FMath::Clamp((Speed-1.5)/7.,0.,1.);
    int16 Buffer[Chunk];
    while(Needed>0){
        int32 Count=FMath::Min(Needed,Chunk);
        for(int32 J=0;J<Count;++J){
            S.revs+=(Revs-S.revs)*.001;
            S.load+=(Load-S.load)*.0012;
            S.speed+=(Roll-S.speed)*.00065;
            S.slip+=(Skid-S.slip)*.00084;
            S.cut+=((Changing?1.:0.)-S.cut)*.003;
            S.gain+=(1.-S.gain)*.002;
            S.seed=S.seed*1664525u+1013904223u;
            const double Noise=double(S.seed>>8)/8388608.-1.;
            S.slow+=(Noise-S.slow)*.002;
            S.intake+=(Noise-S.intake)*.16;
            S.rumble+=(Noise-S.rumble)*.018;
            S.hiss+=(Noise-S.hiss)*.38;

            // One crank revolution. A four-stroke V8 fires four times per
            // turn. Unequal exhaust-bank pulses bring out the lower orders.
            S.cycle+=S.revs*(1.+.12*S.slow)/(60.*bw::MotorState::rate);
            if(S.cycle>=1.)S.cycle-=1.;
            double A=0.,B=0.;
            FMath::SinCos(&A,&B,6.283185307179586*S.cycle);
            const double A2=2.*A*B,B2=2.*B*B-1.;
            const double A4=2.*A2*B2,B4=2.*B2*B2-1.;
            const double A8=2.*A4*B4,B8=2.*B4*B4-1.;
            const double A12=A8*B4+B8*A4;
            const double Burn=(.105+.215*S.load+.000014*S.revs)*(1.-.66*S.cut);
            const double Exhaust=.22*A2+.55*A4+.29*A8+.18*A12+.12*A*A4;
            const double Engine=Burn*(Exhaust*(1.+.37*S.rumble)+S.load*.42*S.intake);
            const double Road=S.speed*(S.rumble*.57+S.intake*.076);
            const double Shift=S.thump*(.46*S.intake+.19*A2);
            S.thump*=.9986;

            // Two narrow, slightly wandering resonances excited by road
            // noise. The slip envelope fades the squeal out as grip returns.
            const double Freq=.136+.022*S.slip+.06*S.slow;
            S.low+=Freq*S.band;
            S.band+=Freq*(Noise-S.low-.089*S.band);
            S.low2+=.258*S.band2;
            S.band2+=.258*(Noise-S.low2-.15*S.band2);
            const double Tires=S.slip*(.215*S.band+.098*S.band2+.08*S.hiss);
            double Collision=0.;
            if(S.hit+S.chips+S.metal>.0005){
                // A low panel resonance bends down in pitch after contact.
                // The impulse drives this independently of the engine phase.
                const double Tune=.013+.012*S.hit;
                S.mode+=Tune*S.velocity;
                S.velocity+=Tune*(S.hit*.21*Noise-S.mode-.032*S.velocity);
                // Sparse high-frequency snaps excite a second, much smaller
                // resonator as plastic and glass fragments settle.
                if(Noise>.996)S.tick=S.chips;
                S.rattle+=.41*(Noise-S.rattle);
                Collision=.88*S.mode*S.hit+S.metal*(1.07*S.intake+.34*Noise)
                         +S.tick*(Noise-S.rattle)*.49;
                S.hit*=.99973;
                S.metal*=.99937;
                S.chips*=.99986;
                S.tick*=.991;
            }
            // The two rear tires lose their squeal on loose aggregate.
            // Gravel adds broadband rumble and short irregular wheel-well taps.
            S.rough+=(Dirt*FMath::Clamp(Speed/11.,0.,1.)-S.rough)*.0014;
            S.scuff+=(Drag-S.scuff)*.002;
            if(Noise>.995)S.pebble=FMath::Max(S.pebble,S.rough*(.4+.6*S.intake));
            const double Surface=S.rough*(.72*S.rumble+.21*S.hiss)
                +S.pebble*(.4*Noise-.22*S.hiss)+S.scuff*(.21*S.band2+.24*S.hiss)
                +S.body*(1.31*S.rumble+.26*S.intake);
            S.pebble*=.994;
            S.body*=.99928;
            // A low heel impact followed by a slower scuff. Distance from the
            // parked car affects only its sound, keeping the footfalls close.
            S.distanceGain+=(S.carGain-S.distanceGain)*.00075;
            double StepSound=0.;
            if(S.heel+S.toe>.0001){
                S.footLow+=.014*S.footVelocity;
                S.footVelocity+=.014*(S.heel*Noise-S.footLow-.18*S.footVelocity);
                S.toe+=(S.heel-S.toe)*.00044;
                StepSound=.52*S.footLow+.12*S.heel*S.intake+S.sole*S.toe*(.19*S.hiss+.075*Noise);
                S.heel*=.99885;
            }else S.footVelocity=S.footLow=0.;
            double Signal=0.;
            if(S.signalSamples){
                const double T=double(--S.signalSamples)/bw::MotorState::rate;
                const double Duration=S.startLight?.125:1./3.;
                const double Envelope=FMath::Min3(1.,T*22.,(Duration-T)*120.);
                Signal=.24*Envelope*FMath::Sin(2.*bw::pi*(S.startLight?660.:990.)*T);
            }
            const double Mix=Signal+S.gain*(S.distanceGain*(Engine+Road+Surface+Shift+Tires*(1.-.9*Dirt)+Collision)+StepSound+S.ambience.sample());
            Buffer[J]=int16(32000.*Mix/(1.+FMath::Abs(Mix)));
        }
        const uint8* Bytes=reinterpret_cast<const uint8*>(Buffer);
        const int32 Size=Count*int32(sizeof(int16));
        if(RecordedPCM)RecordedPCM->Append(Bytes,Size);
        else Wave->QueueAudio(Bytes,Size);
        Needed-=Count;
    }
}

static UAudioComponent* StartMotorSound(AActor* Car,bw::MotorState& S){
    auto* Audio=NewObject<UAudioComponent>(Car);
    Audio->SetupAttachment(Car->GetRootComponent());
    Audio->SetAutoActivate(false);
    Audio->bAutoDestroy=false;
    Audio->bAllowSpatialization=false;
    auto* Wave=NewObject<USoundWaveProcedural>(Audio);
    Wave->SetSampleRate(bw::MotorState::rate);
    Wave->NumChannels=1;
    Wave->Duration=10000.f;
    Wave->bLooping=true;
    Audio->SetSound(Wave);
    Audio->RegisterComponent();
    MotorSound(Audio,850.,0.,0.,0.,0.,0.,S);
    Audio->Play();
    return Audio;
}
