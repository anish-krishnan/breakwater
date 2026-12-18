// First surface facing the sun, shared across every possible camera path.
void bakeSun(bool sf=false){
    using S=SolarVisibility;
    std::vector<uint8_t> map(2*S::texels);
    parallel(S::texels,[&](int k){
        Ray ray(S::origin(k,sf),S::axis(sf)*-1.,1016.f);
        ray.trace();
        const auto value=ray.index<0?0:S::encode(760.f-ray.dist);
        map[2*k]=uint8_t(value>>8);
        map[2*k+1]=uint8_t(value);
    });
    std::ofstream out(sf?"Content/Lighting/WharfSunset.bws":"Content/Lighting/Sunset.bws",std::ios::binary);
    for(uint32_t q:{S::version,LightProbes::checksum(map.data(),map.size())})
        for(int i=3;i>=0;i--)out.put(char(q>>(8*i)));
    out.write(reinterpret_cast<const char*>(map.data()),map.size());
    out.close();
    if(!out)std::abort();
    printf("Solar depth: %d x %d samples\n",S::width,S::height);
}
