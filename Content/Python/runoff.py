"""Road shader helpers for the static and moving reflection finishes."""

# Inputs are relative to the current camera in metres. Reconstruct the
# crossing of the camera ray and the planar road so no large world positions
# or per-pixel depth texture reads enter the mobile material.
MOVING_REFLECTIONS = """
    [branch] if(Water>.08 && ToEye.z>.005 && Reflected.z>.002 &&
                (WetView.y+WetView.w)>0.0){
        float2 groundXY = -ToEye.xy * (WetView.x/max(.005,ToEye.z));
        float nearest = 26.;
        // The opaque probe represents the background. Composite in linear
        // light, before applying the water film's Fresnel term once.
        float3 background = sumRGB*4.;
        float3 incoming = background;
        [unroll] for(int j=0;j<2;j++){
            float amount = j==0 ? WetView.y : WetView.z;
            [branch] if(amount>0.){
                float4 frame = j==0 ? WetHullA : WetHullB;
                float2 delta = groundXY-frame.xy;
                float2 axle = j==0 ? WetAxles.xy : WetAxles.zw;
                // Reject rays outside a sphere enclosing body and tires.
                float3 toCenter = float3(-delta,axle.x+.79);
                float alongRay = max(0.,dot(Reflected,toCenter));
                [branch] if(dot(toCenter,toCenter)-alongRay*alongRay<7.5){
                    float2 side = float2(-frame.w,frame.z);
                    float2 q = float2(dot(delta,frame.zw),dot(delta,side));
                    float2 d = float2(dot(Reflected.xy,frame.zw),dot(Reflected.xy,side));
                    float2 inv = (step(float2(0.,0.),d)*2.-1.)/max(abs(d),.001);
                    float4 tint = j==0 ? WetTintA : WetTintB;
                    float wagon = step(1.54,tint.w);
                    float2 extent = float2(2.28,1.);
                    float2 enter = -q*inv-extent*abs(inv);
                    float2 leave = -q*inv+extent*abs(inv);
                    float first = max(enter.x,enter.y);
                    float last = min(leave.x,leave.y);
                    float dist = max(0.,first);
                    [branch] if(dist<nearest && last>dist-.1){
                        float2 hit = q+dist*d;
                        float z = Reflected.z*dist-axle.x;
                        float blur = .025+.017*dist;
                        float belt = .915+.096*wagon-.038*hit.x;
                        float sideView = step(enter.x,enter.y);
                        // The cabin is narrower and set back from the bumper.
                        float2 cabin = -(q+float2(.16,0.))*inv;
                        float2 halfSize = float2(1.23+.28*wagon,.835)*abs(inv);
                        float cabinNear = max(cabin.x-halfSize.x,cabin.y-halfSize.y);
                        float cabinFar = min(cabin.x+halfSize.x,cabin.y+halfSize.y);
                        float cabinZ = cabinNear*Reflected.z-axle.x;
                        float canopy = smoothstep(-blur,blur,cabinFar-cabinNear)
                                     * (1.-smoothstep(tint.w-blur,tint.w+blur,cabinZ));
                        float tyre = length(float2(abs(hit.x-.03)-1.32,z-.33));
                        float rubber = sideView*(1.-smoothstep(.32-blur,.36+blur,tyre));
                        float belowBelt = 1.-smoothstep(belt-blur,belt+blur,z);
                        float cover = max(belowBelt,canopy)*max(rubber,smoothstep(.14-blur,.14+blur,z));
                        cover *= smoothstep(-blur,blur,last-dist);
                        float3 paint = tint.rgb*(.19+.60*smoothstep(.22,belt,z))+.014;
                        float3 wheel = float3(.014,.016,.018)+.105*(1.-smoothstep(.18-blur,.21+blur,tyre));
                        paint = lerp(paint,wheel,rubber);
                        float3 panel = lerp(float3(.045,.078,.095),paint,belowBelt);
                        float frontEnd = step(0.,hit.x);
                        float2 lamp = float2(abs(hit.y)-.71,z-(.69+.078*wagon-.102*frontEnd));
                        float2 beam = lamp / (float2(.192,.068)+blur);
                        float lens = (1.-sideView)*saturate(1.-.64*dot(beam,beam));
                        float3 tail = float3(1.,.028,.009)*(.46+4.1*axle.y);
                        panel += lerp(tail,float3(1.65,1.59,1.39),frontEnd)*lens;
                        float opacity = amount*cover;
                        incoming = lerp(incoming,panel,opacity);
                        if(opacity>.45)nearest=dist;
                    }
                }
            }
        }
        // Intersect a vertical, eye-facing plane through the selected
        // walker. Project the two actual shoe contacts onto that plane.
        [branch] if(WetView.w>0.){
            float2 facing = normalize(WetFigure.xy);
            float2 acrossBody = float2(-facing.y,facing.x);
            float2 rel = groundXY-WetFigure.xy;
            float denom = dot(Reflected.xy,facing);
            float tBody = -dot(rel,facing)/max(.01,denom);
            float x = dot(rel+tBody*Reflected.xy,acrossBody);
            float height = tBody*Reflected.z-WetFigure.z;
            [branch] if(denom>.01 && tBody>0. && tBody<nearest && abs(x)<.82 && height<2.1){
                float blur = .016+.014*tBody;
                float y = height-WetFigure.w;
                float head = length(float2(x,(y-.765)*.81))-.108;
                float jacket = max(abs(x)-(.195+.062*smoothstep(.12,.41,y)),abs(y-.235)-.36);
                float torso = 1.-smoothstep(-blur,blur,min(head,jacket));
                float2 legMix = saturate((height-WetSoles.zw)/max(.1,WetFigure.w-WetSoles.zw));
                float2 legs = abs(x-lerp(WetSoles.xy,float2(-.094,.094),legMix))-.083;
                legs = max(legs,max(WetSoles.zw-height,y));
                float lower = 1.-smoothstep(-blur,blur,min(legs.x,legs.y));
                float3 coat = lerp(WetCloth*.72+.012,float3(.148,.083,.057),step(.60,y));
                float3 cloth = lerp(float3(.032,.042,.055),coat,torso);
                incoming = lerp(incoming,cloth,WetView.w*max(torso,lower));
            }
        }
        sumRGB = lerp(background,incoming,smoothstep(.08,.44,Water))*.25;
    }
"""


def street_material(ue, node, link, emit, get, paint, base_roughness, rough_scan, combined, live=False, wharf=False):
    def expression(name, kind, x, y, program, **sources):
        if wharf and name == "Street reflection":
            program = program.replace("frac((floor(Road.x)+ix)/128.0)*128.0",
                "(Road.x>=112.0 ? min(127.,floor(Road.x)+ix) : fmod(112.+floor(Road.x)+ix,112.))")
            program = program.replace("4.76742","(Road.x>=112.0 ? 7.0 : 6.9360)")
            program = program.replace("Water * Water * 0.67","Water * Water * 0.28")
        if wharf and name == "Water above the aggregate":
            program = program.replace("0.530 - feather, 0.614","0.585 - feather, 0.684")
        pins = []
        for key in sources:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        out = node(ue.MaterialExpressionCustom, x, y, description=name,
                   output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind)),
                   inputs=pins, code=program)
        for key, value in sources.items():
            link(value, out, key)
        return out

    coord = ue.MaterialExpressionTextureCoordinate
    mp = ue.MaterialProperty
    place = node(coord, -1110, 1800, coordinate_index=1)
    forward = node(coord, -1110, 1980, coordinate_index=2)
    bed_uv = node(coord, -1100, 1450, coordinate_index=3)
    bed = node(ue.MaterialExpressionTextureSample, -850, 1450, texture=get("T_Depressions"),
               sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    link(bed_uv, bed, "UVs")
    film = expression("Water above the aggregate", 1, 20, 1380, """
        float depth = Survey.r + (0.611 - Wear) * 0.65 - (Stone.r - 0.54) * 0.19;
        float feather = min(0.13, 0.035 + 0.48 * fwidth(depth));
        return smoothstep(0.530 - feather, 0.614 + feather, depth);
    """, Survey=bed, Wear=base_roughness, Stone=rough_scan)
    color = expression("Wet stone and sand", 3, 450, -160, """
        return SurfaceRGB * (0.79 + 0.42 * Survey.g) * (1.0 - 0.48 * Water);
    """, SurfaceRGB=paint, Survey=bed, Water=film)
    emit(color, mp.MP_BASE_COLOR)
    roughness = expression("Water film roughness", 1, 450, 140, """
        return lerp(clamp(Wear + 0.06 * (Survey.g - 0.5),0.29,0.96),
                    0.112 + 0.052 * Survey.g, Water);
    """, Wear=base_roughness, Survey=bed, Water=film)
    emit(roughness, mp.MP_ROUGHNESS)
    normal = expression("Submerged aggregate", 3, 450, 730, """
        float2 slope = GradientXY.xy * lerp(1.0, 0.076, Water);
        slope += (Survey.rb - 0.5) * (0.032 * Water);
        return normalize(float3(slope,1.0));
    """, GradientXY=combined, Water=film, Survey=bed)
    emit(normal, mp.MP_NORMAL)

    atlas = node(ue.MaterialExpressionTextureObject, -290, 2210, texture=get("T_WharfStreetSky" if wharf else "T_StreetSky"),
                 sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    ray = node(ue.MaterialExpressionReflectionVectorWS, -290, 1770)
    moving = {}
    if live:
        moving["ToEye"] = node(ue.MaterialExpressionCameraVectorWS, -1200, 2600)
        for i, key in enumerate(("WetView", "WetHullA", "WetHullB", "WetTintA", "WetTintB",
                                 "WetAxles", "WetFigure", "WetSoles", "WetCloth")):
            y = 2830 + 260*i
            param = node(ue.MaterialExpressionVectorParameter, -1200, y, parameter_name=key,
                         default_value=ue.LinearColor(0., 0., 0., 0.))
            if key == "WetCloth":
                moving[key] = param
            else:
                rgba = node(ue.MaterialExpressionAppendVector, -720, y)
                link(param, rgba, "A")
                link(param, rgba, "B", "A")
                moving[key] = rgba
    # Water and its filtered derivatives are evaluated before the branch.
    # Both panorama samples use explicit LOD and need no quad derivatives.
    skip_dry = "[branch] if(Water<=.001)return float3(0.,0.,0.);" if live else ""
    radiance = expression("Street reflection", 3, 460, 1760, skip_dry + """
        // Intersect the reflected ray with a proxy street canyon. Correct
        // the sightline to that same point from both neighbouring probes.
        float2 sideAxis = float2(-Along.y, Along.x);
        float across = dot(Reflected.xy,sideAxis);
        float rangeM = min(32.0,(10.4 - sign(across)*Road.y)/max(0.12,abs(across)));
        float3 target = Reflected * rangeM + float3(sideAxis * Road.y, -0.15);
        target.z = max(target.z,0.025);
        float t = frac(Road.x);
        float3 sumRGB = 0;
        [unroll] for(int ix=0;ix<2;ix++){
            float probe = frac((floor(Road.x)+ix)/128.0)*128.0;
            float2 tile = float2(frac(probe/16.0)*16.0,floor(probe/16.0));
            float3 v = target + float3(Along * ((t-ix)*4.76742),0);
            float2 uv = float2(v.x+v.y,v.x-v.y) / dot(abs(v),float3(1,1,1));
            float2 lookup = (tile + 0.5 + uv * 0.46875) * float2(0.0625,0.125);
            float3 encoded = Texture2DSampleLevel(SkyMap,SkyMapSampler,lookup,1.6-1.14*Water).rgb;
            sumRGB += encoded * encoded * (ix==0 ? 1.0-t : t);
        }
    """ + (MOVING_REFLECTIONS if live else "") + """
        float rim = 1.0 - saturate(Reflected.z);
        float fresnel = 0.021 + 0.979 * rim*rim*rim*rim*rim;
        return sumRGB * (4.0 * fresnel * Water * Water * 0.67);
    """, Along=forward, Reflected=ray, Road=place, Water=film, SkyMap=atlas, **moving)
    emit(radiance, mp.MP_EMISSIVE_COLOR)
