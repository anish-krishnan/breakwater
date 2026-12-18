// Included by the port baker to share its world BVH, sky and shadow rays.
// Match the car paint's full octahedron. Fold each gutter through its
// neighbour on the sphere instead of duplicating the tile edge.
V carReflectionRay(double x,double y){
    if(std::abs(x)>1.){x=std::copysign(2.-std::abs(x),x);y=-y;}
    if(std::abs(y)>1.){y=std::copysign(2.-std::abs(y),y);x=-x;}
    double z=1.-std::abs(x)-std::abs(y);
    if(z<0.){
        double a=std::copysign(1.-std::abs(y),x),b=std::copysign(1.-std::abs(x),y);
        x=a;y=b;
    }
    return V(x,y,z).unit();
}
void bakeStreet(bool vehicle=false,bool sf=false){
    auto write=[](const char* name,int width,int height,const std::vector<Light>& pixels){
        std::ofstream out(std::string("Build/Lighting/")+name+".tga",std::ios::binary);
        uint8_t header[18]={0,0,2};
        header[13]=width/256;header[15]=height/256;header[16]=24;header[17]=32;
        out.write(reinterpret_cast<const char*>(header),18);
        out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*3);
        if(!out)std::abort();
    };
    if(!vehicle && !sf){
        constexpr int w=2048,h=512;
        std::vector<Light> bed(w*h);
        parallel(w*h,[&](int i){
            const auto p=runoff::survey((i%w+.5)*runoff::repeat/w,((i/w+.5)/h-.5)*13.);
            bed[i]={byte(p.ripple),byte(p.dirt),byte(p.level)};
        });
        write("T_Depressions",w,h,bed);
    }
    // Hemisphere octahedral projection. Four guard texels on every side
    // keep bilinear and low mip samples inside the same patch of sky.
    constexpr int size=128,columns=16,width=size*columns,height=size*runoff::count/columns;
    std::ifstream file(sf?"Build/Lighting/T_WharfSky.tga":"Build/T_Sunset.tga",std::ios::binary);
    std::vector<uint8_t> sky(3072*1024*3);
    file.seekg(18);file.read(reinterpret_cast<char*>(sky.data()),sky.size());
    if(!file)std::abort();
    std::vector<Light> image(width*height);
    parallel(width*height,[&](int i){
        const int x=i%width,y=i/width;
        const int view=x/size+columns*(y/size);
        const auto center=sf?wharfPath::capture(view):route(view*runoff::spacing);
        const V origin(center.x,center.y,(vehicle?1.05:.15)+(sf?wharfGrade(center.x,center.y):0.));
        V result;
        for(double du:{.25,.75})for(double dv:{.25,.75}){
            double a=(x%size+du-64.)/60.,b=(y%size+dv-64.)/60.;
            V d;
            if(vehicle)d=carReflectionRay(a,b);
            else{
                a=limit(a,-1.,1.);b=limit(b,-1.,1.);
                d=V(.5*(a+b),.5*(a-b),1.-std::max(std::abs(a),std::abs(b))).unit();
            }
            // The asphalt ribbon is built separately in the game. Intersect
            // it here so lower doors and sills see the actual worn road colour.
            const bool down=d.z<-.0001;
            float ground=down?-origin.z/d.z:460.f;
            V roadPoint=origin+d*ground;
            double offset=down?lateral(roadPoint.x,roadPoint.y):0.;
            bool asphalt=!sf && down && ground<460.f && std::abs(offset)<6.;
            Ray r(origin,d,asphalt?ground:460.f);
            r.trace();
            V light;
            if(r.index<0 && asphalt){
                auto p=road::sample(runoff::station(roadPoint.x,roadPoint.y),offset,{roadPoint.x,roadPoint.y,0});
                light=V(p.r,p.g,p.b)*(1./255.);
            }else if(r.index<0 && down){
                light=V(.042,.073,.093);
            }else if(r.index<0){
                const double u=.5+std::atan2(d.y,d.x)/(2*pi);
                const double v=(turn-std::asin(limit(d.z,0.,1.)))/(turn+.2);
                const int pixel=(int(v*1024)*3072+int(u*3072)%3072)*3;
                light=V(sky[pixel+2],sky[pixel+1],sky[pixel])*(1./255.);
                light=mul(light,light)*1.85+V(.08,.105,.145);
            }else{
                SurfaceHit hit(r);
                if(hit.emissive)light=hit.albedo*3.6;
                else{
                    // Give each subpixel a different diffuse direction. The
                    // quartet is symmetric in the local tangent frame.
                    V fill(.22,.26,.34);
                    if(r.dist<75.f){
                        V sample((du-.5)*2,(dv-.5)*2,std::sqrt(.5));
                        V local=bounce(hit,sample);
                        fill=fill+(local-fill)*(.7*falloff(r.dist,75.f));
                    }
                    light=mul(hit.albedo,fill+(sf?sunColor:V(1.,.78,.49))*(hit.sunlit()*1.45));
                }
                light=light+V(.45,.5,.57)*limit(r.dist/440.,0.,.6);
            }
            result=result+light*.25;
        }
        // Square-root encoding of linear radiance up to 4.0.
        image[i]={byte(.5*std::sqrt(result.z)),byte(.5*std::sqrt(result.y)),byte(.5*std::sqrt(result.x))};
    });
    write(sf?(vehicle?"T_WharfCarSky":"T_WharfStreetSky"):(vehicle?"T_CarSky":"T_StreetSky"),width,height,image);
    printf("Baked %d %s\n",runoff::count,vehicle?"vehicle reflection probes":"street hemispheres and drainage field");
}
