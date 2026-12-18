// Indirect lighting for dynamic subjects. Sample a full sphere with the same
// ray directions in every cell to keep noise stationary as a subject moves.
V actorIrradiance(V point,const std::vector<Direction>& directions){
    constexpr float range=15.f;
    V reference,loss;
    for(auto& path:directions){
        V d=path.primary;
        // Downward rays see a darker source. Do not inject artificial blue
        // sky through the asphalt, which is a separate runtime road surface.
        const float w=1.f+.43f*d.z;
        V sky=d.z<0 ? environment(d)*(.46+.54*(1.+d.z)) : environment(d);
        reference=reference+sky*w;
        Ray ray(point,d,range);
        ray.trace();
        if(ray.index>=0)loss=loss+blockedLight(ray,sky,range,path.secondary)*w;
        else if(d.z<0 && point.z<-d.z*range){
            loss=loss+(sky-V(.17,.18,.19))*(w*falloff(point.z/(-d.z),range));
        }
    }
    // Unreal still supplies dynamic direct light. Keep part of its energy
    // unmodulated, even beneath a roof. Shadow tests for the second bounce
    // and fixture visibility are evaluated at the probe, never on the phone.
    V blocked(loss.x/reference.x,loss.y/reference.y,loss.z/reference.z);
    V lit=V(1.09,1.09,1.09)-blocked*.66+practicals(lights,point,{},true);
    return min3(max3(lit,V(.45,.45,.45)),V(1.54,1.54,1.54));
}
void bakeActors(bool sf=false){
    using Probes=LightProbes;
    std::vector<Direction> directions;
    constexpr int rays=48;
    for(int j=0;j<rays;++j){
        double z=1.-2.*(j+.5)/rays,r=std::sqrt(1.-z*z),angle=j*2.3999632297;
        directions.push_back({V(r*std::cos(angle),r*std::sin(angle),z),cosineSample(j)});
    }
    std::vector<uint8_t> pixels(3*Probes::cells);
    parallel(Probes::cells,[&](int i){
        V lit=actorIrradiance(Probes::center(i,sf),directions)*(Probes::white/255.);
        pixels[i*3]=byte(lit.x);
        pixels[i*3+1]=byte(lit.y);
        pixels[i*3+2]=byte(lit.z);
    });
    std::ofstream out(sf?"Content/Lighting/WharfActors.bwp":"Content/Lighting/Actors.bwp",std::ios::binary);
    for(uint32_t q:{Probes::version,Probes::checksum(pixels.data(),pixels.size())})
        for(int i=3;i>=0;i--)out.put(char(q>>(8*i)));
    out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
    out.close();
    if(!out)std::abort();
    printf("%d moving-subject probes x %d rays\n",Probes::cells,rays);
    fflush(stdout);
}
