"""Cook the coupe finishes from the installed vehicle maps and street probes."""
import unreal as ue
from pathlib import Path

assets = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary
mp = ue.MaterialProperty
sampler = ue.MaterialSamplerType
folder = "/Game/Materials/Surfaces"
vehicle = "/Game/Vehicles/SportsCar/Materials"


class Graph:
    def __init__(self, mat):
        self.mat = mat

    def node(self, cls, x, y, **props):
        node = edit.create_material_expression(self.mat, cls, x, y)
        for key, value in props.items():
            node.set_editor_property(key, value)
        return node

    def sample(self, key, kind, y):
        texture = assets.load_asset(vehicle + "/Textures/T_SportsCar_" + key)
        return self.node(ue.MaterialExpressionTextureSample, -1540, y,
                         texture=texture, sampler_type=kind)

    def source(self, attr):
        return (edit.get_material_property_input_node(self.mat, attr),
                edit.get_material_property_input_node_output_name(self.mat, attr))

    def output(self, attr, node, pin=""):
        if not edit.connect_material_property(node, pin, attr):
            raise RuntimeError("Vehicle material output failed for " + str(attr))

    def shader(self, label, dim, y, code, **sources):
        pins = []
        for key in sources:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        result = self.node(ue.MaterialExpressionCustom, -470, y, description=label, inputs=pins,
                           output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(dim)),
                           code=code)
        for key, source in sources.items():
            node, name = source if isinstance(source, tuple) else (source, "")
            if not edit.connect_material_expressions(node, name, result, key):
                raise RuntimeError("Vehicle material input failed for " + key)
        return result

    def save(self):
        edit.recompile_material(self.mat)
        if not assets.save_loaded_asset(self.mat):
            raise RuntimeError("Could not save " + self.mat.get_name())
        ue.log("Breakwater saved " + self.mat.get_name())


def reflections(g, sky, masks, wharf=False):
    station = g.node(ue.MaterialExpressionVectorParameter, -1500, 2100,
                     parameter_name="PortStation", default_value=ue.LinearColor(0., 0., 1., 0.))
    atlas = g.node(ue.MaterialExpressionTextureObject, -1500, 2380,
                   texture=sky, sampler_type=sampler.SAMPLERTYPE_MASKS)
    ray = g.node(ue.MaterialExpressionReflectionVectorWS, -1500, 2660)
    # Subtract in Unreal's world coordinate space before converting to
    # ordinary material floats. Relative positions stay within the car.
    pixel = g.node(ue.MaterialExpressionWorldPosition, -1900, 3300)
    origin = g.node(ue.MaterialExpressionActorPositionWS, -1900, 3500)
    local = g.node(ue.MaterialExpressionSubtract, -1520, 3300)
    for source, pin in [(pixel, "A"), (origin, "B")]:
        if not edit.connect_material_expressions(source, "", local, pin):
            raise RuntimeError("Could not build vehicle-relative reflection origin")
    contacts = {}
    for index, key in enumerate(("AdjacentA", "FinishA", "AdjacentB", "FinishB")):
        param = g.node(ue.MaterialExpressionVectorParameter, -1750, 3750 + index * 250,
                       parameter_name=key, default_value=ue.LinearColor(0., 0., 0., 0.))
        contacts[key] = param
        contacts[key + "W"] = (param, "A")
    program = """
        float2 along = float2(Route.z, HeadingY);
        float2 rightAxis = float2(-along.y,along.x);
        float across = dot(Ray.xy,rightAxis);
        float lateral = clamp(Route.y,-8.8,8.8);
        float travel = min(32.0,(10.4 - sign(across)*lateral) / max(0.1,abs(across)));
        // For downward reflections the road acts as a distant diffuse plane.
        // Fade parallax near the nadir to avoid stretching the road texture.
        float shift = smoothstep(-0.46,0.02,Ray.z);
        float3 target = Ray * travel + float3(rightAxis * (shift*lateral),0.0);
        float t = frac(Route.x);
        float3 env = 0;
        [unroll] for(int ix=0;ix<2;ix++){
            float stationID = frac((floor(Route.x)+ix)/128.0)*128.0;
            float2 tile = float2(frac(stationID/16.0)*16.0,floor(stationID/16.0));
            float3 v = target + float3(along * (shift*(t-ix)*4.76742),0.0);
            v /= max(0.0001,dot(abs(v),float3(1,1,1)));
            float2 oct = (v.z>=0.0) ? v.xy : (1.0-abs(v.yx)) *
                         float2(v.x>=0.0 ? 1.0 : -1.0, v.y>=0.0 ? 1.0 : -1.0);
            float2 lookup = (tile + 0.5 + oct*0.46875)*float2(0.0625,0.125);
            float lod = min(2.0,0.22 + 1.58*Maps.g + 0.18*Maps.r);
            float3 enc = Texture2DSampleLevel(SkyMap,SkyMapSampler,lookup,lod).rgb;
            env += enc * enc * (ix==0 ? 1.0-t : t);
        }
        // Trace two oriented silhouettes in metres over the probe.
        // Intersect the nearer visible side or end of the bounding box,
        // then shape the roof and wheel openings in vehicle coordinates.
        float nearest = 21.0;
        [unroll] for(int j=0;j<2;j++){
            float roof = (j==0) ? FinishAW : FinishBW;
            [branch] if(roof>0.0){
                float3 frame = (j==0) ? AdjacentA : AdjacentB;
                float2 axis = float2(frame.z, (j==0) ? AdjacentAW : AdjacentBW);
                float2 sideAxis = float2(-axis.y,axis.x);
                float3 p = LocalCm*.01;
                float2 q = p.xy-frame.xy;
                float2 eye = float2(dot(q,axis),dot(q,sideAxis));
                float2 d = float2(dot(Ray.xy,axis),dot(Ray.xy,sideAxis));
                float2 r = float2(2.26,1.0);
                float2 inv = (step(0.0,d)*2.-1.)/max(abs(d),.0001);
                float2 entry = -eye*inv-r*abs(inv);
                float2 leave = -eye*inv+r*abs(inv);
                float range = max(entry.x,entry.y);
                float exitAt = min(leave.x,leave.y);
                [branch] if(range>0.0 && range<nearest && range<exitAt+.1){
                    float2 hit = eye+range*d;
                    float z = p.z+Ray.z*range;
                    float width = .026+range*(.008+.022*Maps.g);
                    float wagon = step(1.54,roof);
                    float belt = .933+.11*wagon-.026*hit.x;
                    float top = belt+(roof-belt)*(1.-smoothstep(.53+.47*wagon,1.59+.33*wagon,abs(hit.x+.14)));
                    float cover = smoothstep(.12-width,.12+width,z)*(1.-smoothstep(top-width,top+width,z));
                    cover *= smoothstep(-width,width,exitAt-range)*(1.-smoothstep(11.,18.,length(frame.xy)));
                    float3 tint = (j==0) ? FinishA : FinishB;
                    float3 body = tint*(.24+.51*smoothstep(.23,belt,z))+.025;
                    body = lerp(body,float3(.055,.09,.117),smoothstep(belt-width,belt+width,z));
                    float wheel = length(float2(abs(hit.x-.03)-1.32,z-.353));
                    body *= 1.-.88*(1.-smoothstep(.32-width,.35+width,wheel))*step(entry.x,entry.y);
                    env = lerp(env,body,cover);
                    if(cover>.35)nearest=range;
                }
            }
        }
        return 4.0*env;
    """
    if wharf:
        program = program.replace("frac((floor(Route.x)+ix)/128.0)*128.0",
            "(Route.x>=112.0 ? min(127.,floor(Route.x)+ix) : frac((floor(Route.x)+ix)/112.0)*112.0)")
        program = program.replace("4.76742","(Route.x>=112.0 ? 7.0 : 6.9360)")
        # Reproject before the moving-car intersections, so a passing
        # vehicle still occludes the reflected windows behind it.
        recipe = {}
        exec((Path(__file__).parent/"wharf_glass.py").read_text(),recipe)
        contacts["Fronts"] = g.node(ue.MaterialExpressionTextureObject,-1500,4830,
                                    texture=assets.load_asset(folder+"/T_WharfMirror"))
        contacts["Location"] = pixel
        reprojection = recipe["BODY"].replace("Reflected","Ray").replace("return max","env = .25*max")
        program = program.replace("float nearest = 21.0;", "{ float3 OldProbe = env*4.;"+reprojection+"} float nearest = 21.0;")
    radiance = g.shader("Street probes and nearby traffic", 3, 3150, program, Route=station, HeadingY=(station, "A"), Ray=ray, Maps=masks,
        SkyMap=atlas, LocalCm=local, **contacts)
    return radiance, ray


def glazing(sky, wharf=False):
    name = "M_WharfTouringGlass" if wharf else "M_TouringGlass"
    if assets.does_asset_exist(folder + "/" + name):
        return
    tools = ue.AssetToolsHelpers.get_asset_tools()
    g = Graph(tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew()))
    g.mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    g.mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    g.mat.set_editor_property("two_sided", False)
    maps = g.node(ue.MaterialExpressionConstant3Vector, -1600, 2900,
                  constant=ue.LinearColor(0., .068, 1., 1.))
    surface = g.node(ue.MaterialExpressionTextureCoordinate, -1640, 1300)
    radiance, ray = reflections(g, sky, maps, wharf)
    view = g.node(ue.MaterialExpressionCameraVectorWS, -1550, 1100)
    fresnel = g.shader("Laminated glass", 1, 120, """
        float f = 1.-sqrt(saturate(.5+.5*dot(Ray,ToEye)));
        return .064+.936*f*f*f*f*f;
    """, Ray=ray, ToEye=view)
    opacity = g.shader("Tint and rear heater", 1, 420, """
        // Surface.x identifies the pane, y is height in undamaged local space.
        float rear = step(2.5,Surface.x);
        float density = .215+.082*step(1.5,Surface.x)+.096*rear;
        float track = Surface.y*56.;
        float conductor = 1.-smoothstep(.008,.035,abs(frac(track)-.5));
        density += rear*.28*conductor*(1.-smoothstep(.06,.3,fwidth(track)));
        density += .115*(1.-step(1.5,Surface.x))*smoothstep(1.035,1.097,Surface.y);
        return lerp(density,1.,Reflectance);
    """, Surface=surface, Reflectance=fresnel)
    g.output(mp.MP_OPACITY, opacity)
    # Unreal applies the alpha after emissive. Compensate once so normal
    # incidence retains its dielectric reflectance even on the clear screen.
    g.output(mp.MP_EMISSIVE_COLOR, g.shader("Glass reflection", 3, 740, """
        return float3(.012,.021,.024) + Light*float3(.89,.975,1.)*Reflectance/max(.2,Coverage);
    """, Light=radiance, Reflectance=fresnel, Coverage=opacity))
    g.save()


def paint(wharf=False):
    prefix = "Wharf" if wharf else ""
    path = folder + "/M_" + prefix + "TouringPaint"
    if not assets.does_asset_exist(folder + "/T_" + prefix + "CarSky"):
        ue.log_warning("Vehicle probe atlas missing, retaining the installed body finish.")
        return
    sky = assets.load_asset(folder + "/T_" + prefix + "CarSky")
    for key, value in {"compression_settings": ue.TextureCompressionSettings.TC_MASKS,
                       "srgb": False, "max_texture_size": 2048, "never_stream": True}.items():
        if sky.get_editor_property(key) != value:
            sky.set_editor_property(key, value)
    assets.save_loaded_asset(sky)
    glazing(sky, wharf)
    if assets.does_asset_exist(path):
        return
    # Retain the template's normal map, tint, light mask, brake gain and AO.
    # Change only the duplicate. Its R mask selects the tintable body panels.
    g = Graph(assets.duplicate_asset(vehicle + "/M_SportsCarBase", path))
    base = g.source(mp.MP_BASE_COLOR)
    lights = g.source(mp.MP_EMISSIVE_COLOR)
    masks = g.sample("Body_MRA", sampler.SAMPLERTYPE_MASKS, 1610)
    bounce = g.node(ue.MaterialExpressionVectorParameter, -1500, 1850,
                    parameter_name="PortIrradiance", default_value=ue.LinearColor(1., 1., 1., 1.))
    view = g.node(ue.MaterialExpressionCameraVectorWS, -1500, 2820)
    uv = g.node(ue.MaterialExpressionTextureCoordinate, -1500, 2980)
    # Flakes live in UV space through suspension travel and panel deformation.
    # Integrate back to the mean once a pixel spans the grain.
    grain = g.shader("Metal flake coverage", 1, 1420, """
        float2 cell = PaintUV * 2370.0;
        float2 footprint = fwidth(cell);
        float resolved = 1.0 - smoothstep(0.26,1.55,max(footprint.x,footprint.y));
        float3 seed = frac(floor(cell).xyx * float3(.1031,.1030,.0973));
        seed += dot(seed,seed.yzx + 19.19);
        float sparkle = frac((seed.x + seed.y)*seed.z);
        return (sparkle - 0.5) * resolved * Maps.r;
    """, PaintUV=uv, Maps=masks)
    g.output(mp.MP_BASE_COLOR, g.shader("Pearl basecoat", 3, 1640, """
        float3 enamel = Colour * float3(0.97,0.94,0.92) * (1.0 + Fleck*0.14);
        return lerp(Colour,enamel,Maps.r) * BounceRGB;
    """, Colour=base, Maps=masks, Fleck=grain, BounceRGB=bounce))
    g.output(mp.MP_METALLIC, g.shader("Metal pigment", 1, 1830, """
        return saturate(Maps.r * 0.36 + Fleck * 0.18);
    """, Maps=masks, Fleck=grain))
    g.output(mp.MP_ROUGHNESS, g.shader("Polished finish", 1, 2030, """
        return lerp(max(0.105,Maps.g),0.145 + 0.16 * Maps.g,Maps.r) - 0.065 * Fleck;
    """, Maps=masks, Fleck=grain))
    # A dielectric lobe over the lit base, evaluated in the mobile forward
    # pass. Keep native shadowed sun highlights. The probes supply only the
    # district reflection, including the lower hemisphere on the doors.
    env, ray = reflections(g, sky, masks, wharf)
    g.output(mp.MP_EMISSIVE_COLOR, g.shader("Dielectric clear coat", 3, 2300, """
        float edge = 1.0 - sqrt(saturate(0.5 + 0.5*dot(Ray,ToEye)));
        float fresnel = 0.044 + 0.956*edge*edge*edge*edge*edge;
        // Dark glass can share the metallic mask with painted trim.
        // Cavity AO should attenuate paint without blacking out the pane.
        float dark = 1.0 - smoothstep(0.025,0.11,max(Colour.r,max(Colour.g,Colour.b)));
        float glass = dark * (1.0 - smoothstep(0.15,0.52,Maps.g));
        float3 coat = fresnel * lerp(0.76*Maps.r, float3(1.35,1.47,1.52), glass);
        return Lamps + env * max(Maps.b,0.68*glass) * coat;
    """, Ray=ray, ToEye=view, Maps=masks, env=env, Lamps=lights, Colour=base))
    g.save()


def tires():
    name = "M_CoachTire"
    if assets.does_asset_exist(folder + "/" + name):
        mat = assets.load_asset(folder + "/" + name)
        if not mat.get_editor_property("used_with_nanite"):
            mat.set_editor_property("used_with_nanite", True)
            Graph(mat).save()
        return
    tools = ue.AssetToolsHelpers.get_asset_tools()
    g = Graph(tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew()))
    # The editor renders the template wheel via Nanite. iOS uses the
    # fallback wheel mesh with the same rubber material.
    g.mat.set_editor_property("used_with_nanite", True)
    masks = g.sample("Tire_M_TGA", sampler.SAMPLERTYPE_MASKS, 20)
    normal = g.sample("Tire_N", sampler.SAMPLERTYPE_NORMAL, 400)
    # Use the tread normals to trap dusty residue on the moulded edges and
    # protect the darker recesses. Limit specular so sunlit walls stay rubber.
    g.output(mp.MP_NORMAL, normal)
    g.output(mp.MP_BASE_COLOR, g.shader("Carbon black and road dust", 3, 0, """
        float slope = saturate(dot(Bump.xy,Bump.xy)*2.8);
        float3 compound = float3(0.022,0.023,0.025) * (0.74 + 0.26*Rubber.g);
        return (compound + float3(0.018,0.014,0.010)*slope) * (0.30 + 0.70*Rubber.r);
    """, Bump=normal, Rubber=masks))
    g.output(mp.MP_ROUGHNESS, g.shader("Vulcanised surface", 1, 240, """
        return clamp(0.51 + 0.21*Rubber.g + 0.11*(1.0-Rubber.r),0.5,0.84);
    """, Rubber=masks))
    g.output(mp.MP_SPECULAR, g.node(ue.MaterialExpressionConstant, -460, 470, r=0.31))
    g.save()


paint()
if assets.does_asset_exist(folder + "/T_WharfCarSky"):
    paint(True)
tires()
