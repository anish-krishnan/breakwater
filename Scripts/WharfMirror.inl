// Orthographic strips of the opposite pavement traced through the *game*
// geometry. Each window reprojects its reflection ray to the other side of
// its street, so the reflection moves past each successive bay as you walk.
// Four full strips (Jefferson and Beach each looking north/south), three
// pairs of half strips (Jones, Taylor and Mason each looking west/east) and
// a final pair for nearby trees and lamps on the viewer's side of Jefferson.
// Transparent black represents open sky, not a gap to repeat the next street.
void bakeWharfMirror(){
    constexpr int width=4096,height=2048,strip=height/8;
    using Texel=std::array<uint8_t,4>;
    std::vector<Texel> pixels(width*height);
    parallel(width*height,[&](int i){
        const int x=i%width,y=i/width,row=y/strip;
        const bool near=row==7,side=row>=4 && !near;
        const int sign=(row>=4?x>=width/2:row%2!=0)?1:-1;
        const float axis=side?(row-5)*146.f:row==2 || row==3?105.f:0.f;
        const V across=side?V(sign,0,0):V(0,sign,0);
        V sum;
        int hits=0;
        for(double sub:{.25,.75}){
            const double u=row<4?(x+sub)/width:(x%(width/2)+sub)/(width/2);
            double station=side?u*180.-37.5:u*360.-180.;
            double z=21.5-22.5*(y%strip+sub)/strip;
            V start=side?V(axis,station,z):V(station,axis,z);
            // Near strips are seen looking from the glass to the curb.
            Ray ray(start+across*(near?7.6:.85),across*(near?-1.:1.),near?5.7f:115.f);
            ray.trace();
            if(ray.index<0)continue;
            SurfaceHit hit(ray);
            V fill(.26,.31,.403);
            if(ray.dist<30.f)fill=fill*.58+bounce(hit,cosineSample(i%17))*.42;
            V lit=mul(hit.albedo,fill+sunColor*(hit.sunlit()*1.68));
            if(hit.emissive)lit=hit.albedo*2.85;
            if(faces[ray.index].rgb&0x80000000U)lit=lit+V(.023,.037,.06);
            double mist=limit((ray.dist-14.)/180.,0.,.58);
            sum=sum+lit*(1.-mist)+V(.42,.52,.63)*mist;
            ++hits;
        }
        // Premultiplied linear RGB with headroom for sunlit signs. Unreal
        // samples these as sRGB, so filtering preserves fractional coverage.
        auto encode=[](double val){
            double a=limit(val*.25,0.,1.);
            return byte(a<.0031308?a*12.92:1.055*std::pow(a,1./2.4)-.055);
        };
        pixels[i]={encode(sum.z),encode(sum.y),encode(sum.x),byte(.5*hits)};
    });
    std::ofstream out("Build/Lighting/T_WharfMirror.tga",std::ios::binary);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    uint8_t header[18]={0,0,2};
    header[13]=width/256;header[15]=height/256;header[16]=32;header[17]=40;
    out.write(reinterpret_cast<const char*>(header),18);
    out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*4);
}
