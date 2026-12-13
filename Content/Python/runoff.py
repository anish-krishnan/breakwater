"""Road shader helpers for scenery.py. All material inputs are local to M_Runoff."""

def street_material(ue, node, link, emit, get, paint, base_roughness, rough_scan, combined):
    def expression(name, kind, x, y, program, **sources):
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

    atlas = node(ue.MaterialExpressionTextureObject, -290, 2210, texture=get("T_StreetSky"),
                 sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    ray = node(ue.MaterialExpressionReflectionVectorWS, -290, 1770)
    radiance = expression("Street reflection", 3, 460, 1760, """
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
        float rim = 1.0 - saturate(Reflected.z);
        float fresnel = 0.021 + 0.979 * rim*rim*rim*rim*rim;
        return sumRGB * (4.0 * fresnel * Water * Water * 0.67);
    """, Along=forward, Reflected=ray, Road=place, Water=film, SkyMap=atlas)
    emit(radiance, mp.MP_EMISSIVE_COLOR)
