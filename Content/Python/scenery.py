"""Mobile materials for ambientCG surface scans and Poly Haven evening sky."""
from pathlib import Path
import unreal as ue

edit=ue.MaterialEditingLibrary
assets=ue.EditorAssetLibrary
tools=ue.AssetToolsHelpers.get_asset_tools()
mp=ue.MaterialProperty
folder="/Game/Materials/Surfaces"
source=Path(__file__).resolve().parents[2]/"Build"/"Surfaces"
tasks=[]
refreshed=[]
for path in sorted(source.glob("T_*.jpg"))+sorted((source.parent/"Lighting").glob("T_*.tga")):
    exists=assets.does_asset_exist(folder+"/"+path.stem)
    # Only the generated reflection maps depend on the district.
    # Reuse the original asset paths so cooked road and glass shaders see
    # the same bake. Leave artist-authored scans and overrides alone.
    baked=path.stem in ("T_StreetSky","T_Marina","T_Bay","T_CarSky")
    package=source.parents[1]/"Content"/"Materials"/"Surfaces"/(path.stem+".uasset")
    if exists and (not baked or not package.is_file() or path.stat().st_mtime_ns<=package.stat().st_mtime_ns):
        continue
    t=ue.AssetImportTask()
    if exists:
        t.set_editor_property("replace_existing",True)
        refreshed.append(path.stem)
    t.set_editor_property("filename",str(path))
    t.set_editor_property("destination_path",folder)
    t.set_editor_property("automated",True)
    t.set_editor_property("save",True)
    tasks.append(t)
if tasks:
    tools.import_asset_tasks(tasks)

def get(name):
    t=assets.load_asset(folder+"/"+name)
    if not t:
        raise RuntimeError("Missing surface map " + name)
    ct=ue.TextureCompressionSettings
    normal=name.endswith(("NormalDX","_N"))
    street=name in ("T_Depressions","T_StreetSky","T_CarSky")
    rough=street or name.endswith(("Roughness","_AO"))
    size=4096 if name=="T_Rosendal" else 2048 if street or "PavingStones" in name or "Road" in name or "Gravel" in name else 1024
    opts={"compression_settings":ct.TC_NORMALMAP if normal else ct.TC_MASKS if rough else ct.TC_DEFAULT,
          "srgb":not (normal or rough),"max_texture_size":size}
    if name in ("T_StreetSky","T_CarSky"):
        opts["never_stream"]=True
    for k,v in opts.items():
        if t.get_editor_property(k)!=v:
            t.set_editor_property(k,v)
    assets.save_loaded_asset(t)
    return t

for key in refreshed:
    get(key)

def build(label,scan,scale,bias,variant=""):
    name="M_"+label+variant
    if assets.does_asset_exist(folder+"/"+name):
        return
    mat=tools.create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    mat.set_editor_property("two_sided",True)
    def node(cls,x,y,**kwargs):
        ref=edit.create_material_expression(mat,cls,x,y)
        for k,v in kwargs.items():
            ref.set_editor_property(k,v)
        return ref
    def link(a,b,pin,out=""):
        if not edit.connect_material_expressions(a,out,b,pin):
            raise RuntimeError(name+" invalid connection "+pin)
    def emit(a,attr,out=""):
        if not edit.connect_material_property(a,out,attr):
            raise RuntimeError(name+" invalid output")
    def save_material():
        edit.recompile_material(mat)
        if not assets.save_loaded_asset(mat):
            raise RuntimeError("Failed saving "+name)
        ue.log("Breakwater saved "+name)
    mc=ue.MaterialSamplerType
    def expression(description,dimensions,x,y,code,**sources):
        pins=[]
        for pin_name in sources:
            pin=ue.CustomInput()
            pin.set_editor_property("input_name",pin_name)
            pins.append(pin)
        out=node(ue.MaterialExpressionCustom,x,y,description=description,
                 output_type=getattr(ue.CustomMaterialOutputType,"CMOT_FLOAT"+str(dimensions)),
                 inputs=pins,code=code)
        for pin_name,value in sources.items():
            link(value,out,pin_name)
        return out
    if label in ("Fan","Fronds","SmokeFilm","Shopfront","Enamel","Smoked","Curtain","ApartmentGlass"):
        def constant(value):
            return node(ue.MaterialExpressionConstant,-290,10,r=value)
        def vector(x,y,z):
            return node(ue.MaterialExpressionConstant3Vector,-950,360,constant=ue.LinearColor(x,y,z,1.))
        def binary(cls,a,b):
            result=node(cls,-600,110)
            link(a,result,"A")
            link(b,result,"B")
            return result
        def scale_v(a,b):
            return binary(ue.MaterialExpressionMultiply,a,b)
        def add_v(a,b):
            return binary(ue.MaterialExpressionAdd,a,b)
        tint=node(ue.MaterialExpressionVertexColor,-1450,-210)
        def reflection():
            # Sample the local reflection panorama with a fast longitude /
            # latitude projection. Orientation follows the normal in world space.
            direction=node(ue.MaterialExpressionReflectionVectorWS,-1980,840)
            def component(k):
                part=node(ue.MaterialExpressionComponentMask,-1830,760+k*150,
                          r=k==0,g=k==1,b=k==2,a=False)
                link(direction,part,"")
                return part
            az=node(ue.MaterialExpressionArctangent2Fast,-1510,750)
            link(component(0),az,"X")
            link(component(1),az,"Y")
            el=node(ue.MaterialExpressionArcsineFast,-1510,1060)
            link(component(2),el,"")
            u=add_v(constant(.5),scale_v(az,constant(.15915494)))
            v=add_v(constant(.5),scale_v(el,constant(-.31830989)))
            uv=binary(ue.MaterialExpressionAppendVector,u,v)
            atlas=node(ue.MaterialExpressionTextureSample,-680,955,texture=get("T_Marina"))
            link(uv,atlas,"UVs")
            return atlas
        if label in ("Fan","Fronds"):
            emit(tint,mp.MP_BASE_COLOR)
            # Gusts travel east across the avenue, with smaller eddies
            # bending individual groups of pinnae.
            position=node(ue.MaterialExpressionWorldPosition,-1700,120)
            time=node(ue.MaterialExpressionTime,-1460,720)
            def dot(v):
                return binary(ue.MaterialExpressionDotProduct,position,v)
            def gust(v,speed):
                wave=node(ue.MaterialExpressionSine,-560,650)
                link(add_v(dot(v),scale_v(time,constant(speed))),wave,"")
                return wave
            if label=="Fronds":
                flex=node(ue.MaterialExpressionMultiply,-1050,-640,const_b=1.)
                link(tint,flex,"A","A")
                broad=scale_v(gust(vector(-.00057,.00018,.00013),.22),vector(9.8,-2.2,2.4))
                flutter=scale_v(gust(vector(-.0026,.0011,.0017),.94),vector(1.8,-1.6,2.1))
                emit(scale_v(flex,add_v(broad,flutter)),mp.MP_WORLD_POSITION_OFFSET)
                # The two-sided opaque pass handles direct and indirect
                # lighting. Add thin-leaf transmission only towards the sun.
                normal=node(ue.MaterialExpressionPixelNormalWS,-1250,-1040)
                view=node(ue.MaterialExpressionCameraVectorWS,-1250,-850)
                light=expression("Leaf transmission",3,-450,-950,"""
                    float3 sunDir = float3(0.899666,0.400558,0.173648);
                    float through = saturate(-dot(LeafNormal,sunDir));
                    float alignment = saturate(-dot(ToEye,sunDir));
                    float tissue = saturate(Compliance * 9.0);
                    float scatter = tissue * through * (0.26 + 0.72*alignment*alignment);
                    return Albedo * (0.05 + float3(1.17,0.92,0.42)*scatter);
                """,LeafNormal=normal,ToEye=view,Compliance=flex,Albedo=tint)
                emit(light,mp.MP_EMISSIVE_COLOR)
                emit(add_v(constant(.65),scale_v(flex,constant(-.21))),mp.MP_ROUGHNESS)
                emit(constant(.31),mp.MP_SPECULAR)
            else:
                emit(constant(.54),mp.MP_ROUGHNESS)
                emit(scale_v(tint,constant(.115)),mp.MP_EMISSIVE_COLOR)
                height=node(ue.MaterialExpressionSaturate,-1000,420)
                link(add_v(dot(vector(0,0,.00285)),constant(-1.27)),height,"")
                a=scale_v(gust(vector(.00042,.00024,.00043),.18),vector(3.2,1.62,.76))
                b=scale_v(gust(vector(.0007,-.00085,.0012),.38),vector(1.1,-.93,.74))
                emit(scale_v(height,add_v(a,b)),mp.MP_WORLD_POSITION_OFFSET)
        elif label=="ApartmentGlass":
            # A thin clear pane, distinct from opaque windows and tinted
            # vehicle glass. Use one panorama fetch, no screen refraction.
            mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT)
            mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
            mat.set_editor_property("two_sided",False)
            rim=node(ue.MaterialExpressionFresnel,-1150,-300,
                     exponent=4.4,base_reflect_fraction=.088)
            # Unreal alpha blending supplies the Fresnel weight once.
            emit(add_v(scale_v(reflection(),vector(.86,.95,1.03)),vector(.006,.01,.012)),
                 mp.MP_EMISSIVE_COLOR)
            emit(rim,mp.MP_OPACITY)
        elif label in ("Smoked","SmokeFilm"):
            mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT)
            mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
            rim=node(ue.MaterialExpressionFresnel,-1150,-300)
            glint=scale_v(reflection(),add_v(constant(.28),scale_v(rim,constant(.66))))
            emit(add_v(vector(.013,.026,.033),glint),mp.MP_EMISSIVE_COLOR)
            emit(add_v(constant(.48),scale_v(rim,constant(.46))),mp.MP_OPACITY)
        else:
            glass=label in ("Curtain","Shopfront")
            emit(scale_v(tint,constant(.71)) if glass else tint,mp.MP_BASE_COLOR)
            emit(constant(.125 if glass else .201),mp.MP_ROUGHNESS)
            emit(constant(.04 if glass else .34),mp.MP_METALLIC)
            emit(constant(.55),mp.MP_SPECULAR)
            if glass:
                rim=node(ue.MaterialExpressionFresnel,-930,110)
                emit(scale_v(reflection(),add_v(constant(.092),scale_v(rim,constant(.24)))),mp.MP_EMISSIVE_COLOR)
    elif label in ("Inlet","Swell","Breakers","Seas"):
        # Two crossing wind directions perturb the reflection vector. The
        # low sun and blue sky remain visible without screen-space reflections.
        bay=label in ("Breakers","Seas")
        def color(x,y,r,g,b):
            return node(ue.MaterialExpressionConstant3Vector,x,y,constant=ue.LinearColor(r,g,b,1.0))
        if label!="Seas":
            emit(color(-260,-620,*( (.007,.036,.045) if bay else (.014,.073,.085) )),mp.MP_BASE_COLOR)
            emit(node(ue.MaterialExpressionConstant,-260,-480,r=.18 if bay else .24),mp.MP_ROUGHNESS)
        waves=[]
        bands=((1.63,.66,.024,.006),(5.1,2.12,-.036,.012)) if bay else ((2.15,.79,.017,.008),(4.32,1.85,-.027,.015))
        if label=="Seas":
            # Longer crests outrun the short wind chop. Use one normal map
            # with independent periods to avoid a repeating interference grid.
            bands=((1.21,.62,-.030,.004),(4.87,1.94,-.047,-.018),(10.11,3.69,.033,-.027))
        for i,(u,v,sx,sy) in enumerate(bands):
            y=100+i*350
            uv=node(ue.MaterialExpressionTextureCoordinate,-1680,y,u_tiling=u,v_tiling=v)
            move=node(ue.MaterialExpressionPanner,-1450,y,speed_x=sx,speed_y=sy)
            ripple=node(ue.MaterialExpressionTextureSample,-1190,y,
                        texture=get("T_Sea_N"),sampler_type=mc.SAMPLERTYPE_NORMAL)
            link(uv,move,"Coordinate")
            link(move,ripple,"UVs")
            waves.append(ripple)
        if label=="Seas":
            uv=node(ue.MaterialExpressionTextureCoordinate,-1650,-790)
            # UV0 encodes world metres / (48,14). Shade the water under
            # the island and gravel apron separately from the exposed bay.
            shelter=expression("Distance from the quay",1,-1070,-720,"""
                float2 p = SurfaceUV * float2(48.0,14.0) - float2(60.0,-50.0);
                float2 quay = abs(p) - float2(112.0,60.0);
                float2 yard = abs(p + float2(0.0,69.5)) - float2(35.0,10.5);
                float dist = min(max(quay.x,quay.y),max(yard.x,yard.y));
                return 1.0 - smoothstep(0.0,7.5,dist);
            """,SurfaceUV=uv)
            slope=expression("Crossing wave slopes",3,-670,460,"""
                float2 n = Swell.xy * float2(0.198,0.31);
                n += float2(Chop.x-Chop.y*0.35,Chop.y+Chop.x*0.35)*0.137;
                n += Ripple.xy * 0.077;
                return normalize(float3(n * (1.0 - 0.31*Shelter),1.0));
            """,Swell=waves[0],Chop=waves[1],Ripple=waves[2],Shelter=shelter)
            emit(slope,mp.MP_NORMAL)
            water=expression("Suspended sediment",3,-400,-640,"""
                float3 deep = float3(0.006,0.032,0.047);
                float3 shallows = float3(0.014,0.071,0.074);
                float3 body = lerp(deep,shallows,Shelter) * (1.0 + 0.36*Swell.y);
                return body * (1.0 - 0.77*Shelter*Shelter*Shelter);
            """,Shelter=shelter,Swell=waves[0])
            emit(water,mp.MP_BASE_COLOR)
            emit(node(ue.MaterialExpressionConstant,-410,-400,r=.255),mp.MP_SPECULAR)
            finish=expression("Wind roughness",1,-400,-200,"""
                return 0.144 + 0.077*saturate(abs(Chop.x)+abs(Chop.y)) + 0.03*Shelter;
            """,Shelter=shelter,Chop=waves[1])
            emit(finish,mp.MP_ROUGHNESS)
            reflected=node(ue.MaterialExpressionReflectionVectorWS,-1100,-1300)
            fresnel=node(ue.MaterialExpressionFresnel,-1100,-1510,base_reflect_fraction=.0204)
            atlas=node(ue.MaterialExpressionTextureObject,-1100,-1790,texture=get("T_Bay"))
            shine=expression("Port skyline and solar glitter",3,-440,-1280,"""
                // Intersect the real four coast planes in Coast.h, then
                // project the hit from BakePort's central probe. Normalise
                // distances before doing the dot products on mobile GPUs.
                float2 p = (SurfaceUV * float2(48.0,14.0)-float2(60.0,-50.0))/340.0;
                float2 wall = lerp(float2(-305.0,-276.0),float2(290.0,373.0),
                                   step(0.0,Reflected.xy))/340.0;
                float2 travel = abs(wall-p)/max(abs(Reflected.xy),0.001);
                float d = min(min(travel.x,travel.y),4.0);
                float3 ray = normalize(float3(p,0.0) + Reflected*d);
                float2 lookup = 0.5 + ray.xy*(0.47/(1.0+abs(ray.z)));
                float blur = saturate(16.0*fwidth(lookup.y) + 16.0*fwidth(lookup.x));
                float3 sky = Texture2DSampleLevel(BayMap,BayMapSampler,lookup,0.75+2.5*blur).rgb;
                // Hide the reflected sky on wave faces that see the water.
                float visibility = smoothstep(-0.14,0.035,Reflected.z);
                float3 delta = Reflected - float3(0.899666,0.400558,0.173648);
                float r2 = dot(delta,delta);
                float core = 1.0/(1.0+740.0*r2);
                float halo = 1.0/(1.0+59.0*r2);
                float glint = (4.1*core*core + 0.36*halo*halo)*saturate(4.5*sky.r);
                float3 reflectedLight = sky*(0.77*Rim) + float3(1.0,0.67,0.38)*glint;
                return reflectedLight * (0.22+0.78*visibility) * (1.0-0.55*Shelter);
            """,SurfaceUV=uv,Reflected=reflected,Rim=fresnel,BayMap=atlas,Shelter=shelter)
            emit(shine,mp.MP_EMISSIVE_COLOR)
            return save_material()
        mix=node(ue.MaterialExpressionAdd,-870,210)
        link(waves[0],mix,"A")
        link(waves[1],mix,"B")
        swell=node(ue.MaterialExpressionMultiply,-630,210)
        link(mix,swell,"A")
        link(color(-875,480,.32 if bay else .24,.56,1.),swell,"B")
        unit=node(ue.MaterialExpressionNormalize,-390,210)
        link(swell,unit,"")
        emit(unit,mp.MP_NORMAL)
        eye=node(ue.MaterialExpressionReflectionVectorWS,-1740,-1080)
        def lobe(y,direction,exponent,tint):
            cosine=node(ue.MaterialExpressionDotProduct,-1250,y)
            link(eye,cosine,"A")
            link(color(-1560,y+140,*direction),cosine,"B")
            limit=node(ue.MaterialExpressionSaturate,-1050,y)
            link(cosine,limit,"")
            power=node(ue.MaterialExpressionPower,-854,y,const_exponent=exponent)
            link(limit,power,"Base")
            light=node(ue.MaterialExpressionMultiply,-630,y)
            link(power,light,"A")
            link(color(-850,y+140,*tint),light,"B")
            return light
        sun=lobe(-1390,(.8997,.4006,.1736),300. if bay else 100.,(1.48,.79,.41))
        if bay:
            # One additional texture lookup. The stereographic map from
            # BakePort avoids a longitude seam, pole singularities and trig.
            # Correct first-order parallax by projecting the water hit onto a
            # 340 m sphere at the centre of the bay. UV0 holds metres / (48,14).
            def op(cls,x,y,a,b):
                result=node(cls,x,y)
                link(a,result,"A")
                link(b,result,"B")
                return result
            def unary(cls,x,y,source_node,**options):
                result=node(cls,x,y,**options)
                link(source_node,result,"")
                return result
            def scalar(x,y,v):
                return node(ue.MaterialExpressionConstant,x,y,r=v)
            add=ue.MaterialExpressionAdd
            mul=ue.MaterialExpressionMultiply
            uv=node(ue.MaterialExpressionTextureCoordinate,-3520,-640)
            xyz=op(ue.MaterialExpressionAppendVector,-3330,-640,uv,scalar(-3520,-450,0.))
            scaled=op(mul,-3100,-640,xyz,color(-3330,-450,48/340,14/340,0.))
            origin=op(add,-2880,-640,scaled,color(-3100,-450,-60/340,50/340,0.))
            dot=op(ue.MaterialExpressionDotProduct,-2660,-640,origin,eye)
            t=op(ue.MaterialExpressionSubtract,-2450,-640,scalar(-2650,-450,1.),dot)
            t=unary(ue.MaterialExpressionSaturate,-2260,-640,t)
            point=op(add,-1880,-640,origin,op(mul,-2080,-640,t,eye))
            ray=unary(ue.MaterialExpressionNormalize,-1670,-640,point)
            xy=unary(ue.MaterialExpressionComponentMask,-1460,-640,ray,r=True,g=True,b=False,a=False)
            z=unary(ue.MaterialExpressionComponentMask,-1460,-380,ray,r=False,g=False,b=True,a=False)
            elevation=unary(ue.MaterialExpressionAbs,-1270,-380,z)
            denom=op(add,-1090,-380,elevation,scalar(-1250,-230,1.))
            radius=op(ue.MaterialExpressionDivide,-890,-380,scalar(-1090,-230,.47),denom)
            sample_uv=op(add,-675,-640,op(mul,-900,-640,xy,radius),scalar(-865,-800,.5))
            coast=node(ue.MaterialExpressionTextureSample,-490,-1010,texture=get("T_Bay"))
            link(sample_uv,coast,"UVs")
            # Preserve the sky and boat highlights in the standard lit pass.
            # Blend in the far shore only at grazing angles.
            fresnel=node(ue.MaterialExpressionFresnel,-1080,-1930,base_reflect_fraction=.0204)
            weight=op(mul,-860,-1930,fresnel,scalar(-1050,-1700,.65))
            sky=op(mul,-590,-1780,weight,coast)
        else:
            sky=lobe(-960,(0.,0.,1.),.68,(.115,.233,.36))
        shine=node(ue.MaterialExpressionAdd,-315,-1020)
        link(sun,shine,"A")
        link(sky,shine,"B")
        emit(shine,mp.MP_EMISSIVE_COLOR)
    elif label in ("Evening","CoastalSky"):
        mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property("is_sky",True)
        old=node(ue.MaterialExpressionTextureSample,-840,-400,texture=assets.load_asset("/Game/Materials/T_Sunset"))
        uv=node(ue.MaterialExpressionTextureCoordinate,-1120,120,coordinate_index=1)
        sky=node(ue.MaterialExpressionTextureSample,-840,120,texture=get("T_Rosendal"))
        link(uv,sky,"UVs")
        if label=="Evening":
            blend=node(ue.MaterialExpressionLinearInterpolate,-510,-130,const_alpha=.38)
            link(old,blend,"A")
            link(sky,blend,"B")
            light=node(ue.MaterialExpressionMultiply,-250,-100,const_b=2.12)
            link(blend,light,"A")
        else:
            # Both LDR inputs clip at the sun. Restore radiance in a small
            # forward lobe, with a 0.535 degree disc. Compute chord distance
            # in vector space to avoid subtracting two fp16 values near 1.
            eye=node(ue.MaterialExpressionCameraVectorWS,-850,400)
            pins=[]
            for key in ("CloudBank","ClearSky","ToEye"):
                pin=ue.CustomInput()
                pin.set_editor_property("input_name",key)
                pins.append(pin)
            light=node(ue.MaterialExpressionCustom,-380,-130,
                description="Low sun over the breakwater",
                output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,inputs=pins,code="""
                float3 delta = ToEye + float3(0.899666,0.400558,0.173648);
                float r2 = dot(delta,delta);
                float disc = 1.0 - smoothstep(0.000014,0.000031,r2);
                float aureole = 0.53 / (1.0 + r2 * 76.0)
                               + 1.65 / (1.0 + r2 * 1220.0);
                float high = smoothstep(0.04,0.55,-ToEye.z);
                float3 skyLight = lerp(CloudBank,ClearSky,0.23 + 0.30*high);
                return skyLight * lerp(float3(1.63,1.68,1.79),float3(2.24,2.10,1.97),high)
                     + float3(1.0,0.694,0.401)*(aureole + disc*15.0);
                """)
            link(old,light,"CloudBank")
            link(sky,light,"ClearSky")
            link(eye,light,"ToEye")
        emit(light,mp.MP_EMISSIVE_COLOR)
    elif label=="Linen":
        # One already resident linear fabric map. Let the view angle lift
        # the weave at grazing incidence, like soft upholstery.
        cloth=node(ue.MaterialExpressionTextureSample,-990,-120,
                   texture=assets.load_asset("/Game/Materials/Crowd/T_Groom"),
                   sampler_type=mc.SAMPLERTYPE_MASKS)
        edge=node(ue.MaterialExpressionFresnel,-990,290,exponent=3.8,base_reflect_fraction=.025)
        fibre=node(ue.MaterialExpressionMultiply,-745,-160,const_b=.42)
        link(cloth,fibre,"A","R")
        weave=node(ue.MaterialExpressionAdd,-540,-190,const_b=.79)
        link(fibre,weave,"A")
        surface=node(ue.MaterialExpressionMultiply,-285,-250)
        link(weave,surface,"A")
        link(node(ue.MaterialExpressionVertexColor,-560,-370),surface,"B")
        velvet=node(ue.MaterialExpressionLinearInterpolate,20,-205,const_b=.68)
        link(surface,velvet,"A")
        lift=node(ue.MaterialExpressionMultiply,-305,90,const_b=.19)
        link(edge,lift,"A")
        link(lift,velvet,"Alpha")
        emit(velvet,mp.MP_BASE_COLOR)
        emit(node(ue.MaterialExpressionConstant,15,275,r=.82),mp.MP_ROUGHNESS)
    else:
        base="T_"+scan
        tint=node(ue.MaterialExpressionVertexColor,-850,-400)
        grain=node(ue.MaterialExpressionTextureSample,-1200,-130,texture=get(base+"_Color"))
        gain=node(ue.MaterialExpressionMultiply,-870,-50,const_b=scale)
        lift=node(ue.MaterialExpressionAdd,-610,-50,const_b=bias)
        paint=node(ue.MaterialExpressionMultiply,-270,-180)
        link(grain,gain,"A")
        link(gain,lift,"A")
        link(tint,paint,"A")
        link(lift,paint,"B")
        if label in ("Brickwork","PalmBark","Portico"):
            # Matched cavity scan in linear space. Apply to indirect light only.
            ao=node(ue.MaterialExpressionTextureSample,-850,1200,texture=get(base+"_AO"),
                    sampler_type=mc.SAMPLERTYPE_MASKS)
            visibility=node(ue.MaterialExpressionLinearInterpolate,-300,1150,const_a=1.,const_alpha=.79)
            link(ao,visibility,"B","R")
            emit(visibility,mp.MP_AMBIENT_OCCLUSION)
        if label!="Runoff":
            emit(paint,mp.MP_BASE_COLOR)
        normal=node(ue.MaterialExpressionTextureSample,-820,580,texture=get(base+"_NormalDX"),
                    sampler_type=mc.SAMPLERTYPE_NORMAL)
        rough=node(ue.MaterialExpressionTextureSample,-1100,220,texture=get(base+"_Roughness"),
                   sampler_type=mc.SAMPLERTYPE_MASKS)
        gloss=node(ue.MaterialExpressionMultiply,-740,240,const_b=.34 if label in ("Tar","Roadbed","Tideway","Runoff") else .18 if label=="Footway" else .72)
        link(rough,gloss,"A","R")
        finish=node(ue.MaterialExpressionAdd,-340,260,const_b=.23)
        link(gloss,finish,"A")
        if label in ("Tar","Roadbed","Tideway","Runoff","Footway"):
            link(tint,finish,"B","A")
        if label in ("Tideway","Runoff"):
            uncoated=finish
            if label=="Tideway":
                # The gutter film is smoother than the underlying scan. Break up
                # its shoreline with the same aggregate as the dry surface, then
                # flatten the normal only where the film has filled the pores.
                depth=node(ue.MaterialExpressionSubtract,-120,380,const_a=.55)
                link(finish,depth,"B")
                ramp=node(ue.MaterialExpressionMultiply,50,380,const_b=3.25)
                link(depth,ramp,"A")
                mask=node(ue.MaterialExpressionSaturate,220,380)
                link(ramp,mask,"")
                wet=node(ue.MaterialExpressionLinearInterpolate,400,250,const_b=.135)
                link(finish,wet,"A")
                link(mask,wet,"Alpha")
                finish=wet
            # A second, smaller scale of aggregate breaks up the rectangular
            # fracture network in close walking and low grazing views.
            detailUV=node(ue.MaterialExpressionTextureCoordinate,-1180,1040,u_tiling=4.73,v_tiling=4.73)
            detail=node(ue.MaterialExpressionTextureSample,-890,1010,texture=get(base+"_NormalDX"),
                        sampler_type=mc.SAMPLERTYPE_NORMAL)
            link(detailUV,detail,"UVs")
            def scaled(source,amount,y):
                amp=node(ue.MaterialExpressionConstant3Vector,-740,y+140,constant=ue.LinearColor(amount,amount,0.,1.))
                slope=node(ue.MaterialExpressionMultiply,-470,y)
                link(source,slope,"A")
                link(amp,slope,"B")
                return slope
            combined=node(ue.MaterialExpressionAdd,-250,810)
            link(scaled(normal,.398,590),combined,"A")
            link(scaled(detail,.196,1000),combined,"B")
            if label=="Tideway":
                level=node(ue.MaterialExpressionLinearInterpolate,0,710,const_b=0.)
                link(combined,level,"A")
                link(mask,level,"Alpha")
                up=node(ue.MaterialExpressionConstant3Vector,20,930,constant=ue.LinearColor(0.,0.,1.,1.))
                surface=node(ue.MaterialExpressionAdd,230,740)
                link(level,surface,"A")
                link(up,surface,"B")
                normal=node(ue.MaterialExpressionNormalize,440,740)
                link(surface,normal,"")
        if label=="Runoff":
            import runpy
            shader=runpy.run_path(str(Path(__file__).with_name("runoff.py")))
            shader["street_material"](ue,node,link,emit,get,paint,uncoated,rough,combined,live=variant=="Live")
        else:
            emit(finish,mp.MP_ROUGHNESS)
        if label in ("Roadbed","Footway"):
            damped=node(ue.MaterialExpressionMultiply,-520,590)
            amplitude=node(ue.MaterialExpressionConstant3Vector,-760,820,constant=ue.LinearColor(.53,.53,1.,1.) if label=="Roadbed" else ue.LinearColor(.31,.31,1.,1.))
            link(normal,damped,"A")
            link(amplitude,damped,"B")
            normal=node(ue.MaterialExpressionNormalize,-285,580)
            link(damped,normal,"")
        if label!="Runoff":
            emit(normal,mp.MP_NORMAL)
    save_material()

for args in (("Tar","Road015C",13.2,.25),("Stucco","Plaster001",1.26,.13),
             ("Quarry","PavingStones149",1.58,.16),("Trunk","Bark015",3.7,.18),
             ("Timber","Planks001",2.5,.18),("Clay","Bricks094",3.4,.17),
             ("Ballast","Gravel022",1.15,.018),("Evening","",0,0)):
    build(*args)

build("Brickwork","Bricks094",3.4,.17)
build("PalmBark","Bark015",3.7,.18)
build("Portico","PavingStones149",1.58,.16)
build("Roadbed","Road015C",13.45,.24)
build("Tideway","Road015C",12.65,.265)
# Fine exposed aggregate in the promenade panels. Use the existing scan so
# the road and pavement share mip residency and normal convention.
build("Footway","Road015C",7.9,.32)
for name in ("Swell","Breakers","Seas","Shopfront","SmokeFilm","Enamel","Fan","Fronds","ApartmentGlass","CoastalSky"):
    build(name,"",0,0)

build("Runoff","Road015C",12.65,.265)
# Keep the original static material available as the runtime fallback.
build("Runoff","Road015C",12.65,.265,variant="Live")

build("Linen","",0,0)
