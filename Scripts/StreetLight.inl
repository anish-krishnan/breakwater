// Included by the port baker to share its world BVH, sky and shadow rays.
void bakeStreet(){
    auto write=[](const char* name,int width,int height,const std::vector<Light>& pixels){
        std::ofstream out(std::string("Build/Lighting/")+name+".tga",std::ios::binary);
        uint8_t header[18]={0,0,2};
        header[13]=width/256;header[15]=height/256;header[16]=24;header[17]=32;
        out.write(reinterpret_cast<const char*>(header),18);
        out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*3);
        if(!out)std::abort();
    };
    constexpr int w=2048,h=512;
    std::vector<Light> bed(w*h);
    parallel(w*h,[&](int i){
        const auto p=runoff::survey((i%w+.5)*runoff::repeat/w,((i/w+.5)/h-.5)*13.);
        bed[i]={byte(p.ripple),byte(p.dirt),byte(p.level)};
    });
    write("T_Depressions",w,h,bed);
    // Hemisphere octahedral projection. Four guard texels on every side
    // keep bilinear and low mip samples inside the same patch of sky.
    constexpr int size=128,columns=16,width=size*columns,height=size*runoff::count/columns;
    std::ifstream file("Build/T_Sunset.tga",std::ios::binary);
    std::vector<uint8_t> sky(3072*1024*3);
    file.seekg(18);file.read(reinterpret_cast<char*>(sky.data()),sky.size());
    if(!file)std::abort();
    std::vector<Light> image(width*height);
    parallel(width*height,[&](int i){
        const int x=i%width,y=i/width;
        const auto center=route((x/size+columns*(y/size))*runoff::spacing);
        const V origin(center.x,center.y,.15);
        V result;
        for(double du:{.25,.75})for(double dv:{.25,.75}){
            const double a=limit((x%size+du-64.)/60.,-1.,1.);
            const double b=limit((y%size+dv-64.)/60.,-1.,1.);
            const V d=V(.5*(a+b),.5*(a-b),1.-std::max(std::abs(a),std::abs(b))).unit();
            Ray r(origin,d,460);
            r.trace();
            V light;
            if(r.index<0){
                const double u=.5+std::atan2(d.y,d.x)/(2*pi);
                const double v=(turn-std::asin(limit(d.z,0.,1.)))/(turn+.2);
                const int pixel=(int(v*1024)*3072+int(u*3072)%3072)*3;
                light=V(sky[pixel+2],sky[pixel+1],sky[pixel])*(1./255.);
                light=mul(light,light)*1.85+V(.08,.105,.145);
            }else{
                const auto& t=faces[r.index];
                V n=t.a.cross(t.b).unit();
                if(dot(n,d)>0)n=n*(-1.);
                Ray shadow(origin+d*r.dist+n*.018,sun,110);
                shadow.trace();
                const double key=shadow.index<0?std::max(0.f,dot(n,sun)):0.;
                const V c=color(t.rgb);
                const V diffuse=mul(c,c);
                light=mul(diffuse,V(.22,.26,.34)+V(1.,.78,.49)*(key*1.45));
                if(t.emissive)light=diffuse*3.6;
                light=light+V(.45,.5,.57)*limit(r.dist/440.,0.,.6);
            }
            result=result+light*.25;
        }
        // Square-root encoding of linear radiance up to 4.0.
        image[i]={byte(.5*std::sqrt(result.z)),byte(.5*std::sqrt(result.y)),byte(.5*std::sqrt(result.x))};
    });
    write("T_StreetSky",width,height,image);
    printf("Baked %d street hemispheres and drainage field\n",runoff::count);
}
