"""Import the CC0 walker textures and create their lit materials on first open."""
from pathlib import Path
import unreal as ue

source = Path(__file__).resolve().parents[2] / "Build" / "Crowd"
folder = "/Game/Materials/Crowd"
assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
edit = ue.MaterialEditingLibrary
mp = ue.MaterialProperty


def import_missing(names):
    tasks = []
    for name in names:
        if assets.does_asset_exist(f"{folder}/{name}"):
            continue
        path = source / (name + (".tga" if name in ("T_Groom", "T_Cornea") else ".jpg"))
        if not path.is_file():
            if name == "T_Cornea":
                raise RuntimeError(f"Missing {path.name}. Generate it with Scripts/Cornea.cpp.")
            if name == "T_Groom":
                raise RuntimeError(f"Missing {path.name}. Generate it with Scripts/Groom.cpp.")
            raise RuntimeError(f"Missing {path.name}. Run python3 Scripts/extract-crowd.py first.")
        task = ue.AssetImportTask()
        task.set_editor_property("filename", str(path))
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    if tasks:
        tools.import_asset_tasks(tasks)


def texture(name, packed):
    tex = assets.load_asset(f"{folder}/{name}")
    if not tex:
        raise RuntimeError("Failed to import " + name)
    # Procedural characters lack the static mesh UV density metadata used
    # by texture streaming. Keep six shared color atlases resident so that
    # portrait mode never magnifies a distant mip onto the face.
    tc = ue.TextureCompressionSettings
    options = {"compression_settings": tc.TC_MASKS if packed else tc.TC_DEFAULT,
               "srgb": not packed, "never_stream": True, "max_texture_size": 512 if packed else 2048}
    if name.endswith("_N"):
        # glTF uses +Y normals. Unreal expects the opposite green direction.
        options.update(compression_settings=tc.TC_NORMALMAP, srgb=False,
                       flip_green_channel=True, max_texture_size=2048 if name == "T_Walker3_N" else 1024)
    changed = False
    for key, value in options.items():
        if tex.get_editor_property(key) != value:
            tex.set_editor_property(key, value)
            changed = True
    if changed and not assets.save_loaded_asset(tex):
        raise RuntimeError("Could not save " + name)
    return tex


def graph(mat, name):
    def node(cls, x, y, **props):
        ref = edit.create_material_expression(mat, cls, x, y)
        for key, value in props.items():
            ref.set_editor_property(key, value)
        return ref

    def link(a, b, pin, channel=""):
        if not edit.connect_material_expressions(a, channel, b, pin):
            raise RuntimeError(f"{name} invalid input {pin}")

    def lit(base, x, y):
        bounce = node(ue.MaterialExpressionVectorParameter, x, y+200,
                      parameter_name="PortIrradiance", default_value=ue.LinearColor(1., 1., 1., 1.))
        result = node(ue.MaterialExpressionMultiply, x+260, y)
        link(base, result, "A")
        link(bounce, result, "B")
        return result

    def reflection(label, x, y, code, **sources):
        pins = []
        for key in sources:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        result = node(ue.MaterialExpressionCustom, x, y, description=label, inputs=pins,
                      output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3, code=code)
        for key, source in sources.items():
            ref, channel = source if isinstance(source, tuple) else (source, "")
            link(ref, result, key, channel)
        return lit(result, x+260, y)

    return node, link, lit, reflection


def ocular():
    name = "M_Cornea"
    if assets.does_asset_exist(f"{folder}/{name}"):
        return
    mat = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + name)
    node, link, lit, reflection = graph(mat, name)
    iris = node(ue.MaterialExpressionTextureSample, -950, -280,
                texture=texture("T_Cornea", False))
    color = node(ue.MaterialExpressionVertexColor, -950, 120)
    # Vertex alpha separates moist cornea from the surrounding skin.
    # Eyelids cover the texture geometrically and use their own roughness.
    optical = node(ue.MaterialExpressionLinearInterpolate, -610, -280, const_a=1.)
    link(iris, optical, "B")
    link(color, optical, "Alpha", "A")
    base = node(ue.MaterialExpressionMultiply, -370, -175)
    link(optical, base, "A")
    link(color, base, "B")
    rough = node(ue.MaterialExpressionLinearInterpolate, -380, 260, const_a=.51, const_b=.174)
    link(color, rough, "Alpha", "A")
    # The little sky reflection should survive in shadow. Integrate the
    # highlight over a pixel and dim it as the lids converge.
    uv = node(ue.MaterialExpressionTextureCoordinate, -920, 460)
    ray = node(ue.MaterialExpressionReflectionVectorWS, -920, 660)
    glint = reflection("Corneal window", -420, 530, """
        float2 mm = (LensUV - 0.5) * float2(40.0,-20.0);
        float2 pixel = fwidth(mm);
        float2 window = mm - float2(-1.88,1.63 + 0.86*Reflected.z);
        float2 radii = float2(1.29,0.94) + min(pixel,2.0)*0.36;
        float2 q = window / radii;
        float spot = saturate(1.0-dot(q,q));
        float sky = smoothstep(-0.05,0.34,Reflected.z);
        float front = 1.0-smoothstep(4.2,7.0,length(mm));
        float coverage = saturate(1.65/max(0.01,pixel.x+pixel.y));
        return Moisture * (sky * front * float3(.023,.033,.050)
            + spot * spot * coverage * float3(1.9,1.88,1.77));
    """, LensUV=uv, Moisture=(color, "A"), Reflected=ray)
    for src, prop in ((lit(base, -170, -180), mp.MP_BASE_COLOR), (rough, mp.MP_ROUGHNESS),
                      (glint, mp.MP_EMISSIVE_COLOR)):
        if not edit.connect_material_property(src, "", prop):
            raise RuntimeError(f"{name} output failed at {prop}")
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError("Could not save " + name)
    ue.log("Breakwater saved " + name)


def walker(index, detailed=False):
    name = f"M_Portrait{index}" if detailed else f"M_Inhabitant{index}"
    color = texture(f"T_Walker{index}", False)
    masks = texture(f"T_Walker{index}_ORM", True)
    surface = texture(f"T_Walker{index}_N", False)
    if assets.does_asset_exist(f"{folder}/{name}"):
        return
    mat = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + name)
    mat.set_editor_property("two_sided", True)
    albedo = edit.create_material_expression(mat, ue.MaterialExpressionTextureSample, -480, -240)
    albedo.set_editor_property("texture", color)
    orm = edit.create_material_expression(mat, ue.MaterialExpressionTextureSample, -480, 200)
    orm.set_editor_property("texture", masks)
    orm.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    normal = edit.create_material_expression(mat, ue.MaterialExpressionTextureSample, -480, 595)
    normal.set_editor_property("texture", surface)
    normal.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    # Use the original diffuse texture as a fabric mask. Vertex alpha limits
    # the effect to the shirt, even for hair or skin with a similar hue.
    node, link, lit, reflection = graph(mat, name)

    def dot(rgb, y):
        coeff = node(ue.MaterialExpressionConstant3Vector, -490, y,
                     constant=ue.LinearColor(*rgb, 1.0))
        result = node(ue.MaterialExpressionDotProduct, -170, y)
        link(albedo, result, "A")
        link(coeff, result, "B")
        return result

    # The shirt colours on the six source atlases differ. Retain hand,
    # neck and accessory pixels while varying the dye of repeated outfits.
    weights = [(0, 6, -2), (1.8, 1, -4), (-5, 1, 4),
               (4, -4, -2), (-7, 0, 8), (-3, -1, 5)]
    score = dot(weights[index], -680)
    mask = node(ue.MaterialExpressionSaturate, 60, -680)
    link(score, mask, "")
    dye = node(ue.MaterialExpressionVertexColor, 30, -990)
    amount = node(ue.MaterialExpressionMultiply, 290, -690)
    link(mask, amount, "A")
    link(dye, amount, "B", "A")
    fabric = node(ue.MaterialExpressionMultiply, 250, -310)
    link(dye, fabric, "A")
    link(dot((.36, .53, .18), -390), fabric, "B")
    base = node(ue.MaterialExpressionLinearInterpolate, 560, -350)
    link(albedo, base, "A")
    link(fabric, base, "B")
    link(amount, base, "Alpha")
    # UV1 stores the mesh's local visibility and a soft neckline mask. Use
    # both with the original atlas so that a red shirt cannot pick up the
    # face's warmer colour and narrower specular response.
    coords = node(ue.MaterialExpressionTextureCoordinate, -910, 980, coordinate_index=1)
    def component(red, y):
        part = node(ue.MaterialExpressionComponentMask, -670, y, r=red, g=not red, b=False, a=False)
        link(coords, part, "")
        return part

    def product(a, b, x, y):
        result = node(ue.MaterialExpressionMultiply, x, y)
        link(a, result, "A")
        link(b, result, "B")
        return result

    def blend(a, b, weight, x, y, channel=""):
        result = node(ue.MaterialExpressionLinearInterpolate, x, y)
        link(a, result, "A", channel)
        link(b, result, "B")
        link(weight, result, "Alpha")
        return result

    visibility = component(True, 935)
    neck = component(False, 1090)
    warmth = node(ue.MaterialExpressionSaturate, 45, 1310)
    link(dot((12., -4., -8.), 1310), warmth, "")
    face = product(neck, warmth, 245, 1130)
    tint = node(ue.MaterialExpressionConstant3Vector, 275, -90,
                constant=ue.LinearColor(1.025, .970, .933, 1.0))
    tone = product(base, tint, 800, -255)
    pigment = blend(base, tone, face, 1040, -375)
    # Put some cavity contrast in diffuse too. Mobile direct illumination
    # ignores the ambient occlusion pin, especially in full sun.
    white = node(ue.MaterialExpressionConstant, 395, 600, r=1.0)
    diffuse = blend(white, visibility, node(ue.MaterialExpressionConstant, 395, 725, r=.68), 665, 620)
    shaded = product(pigment, diffuse, 1280, -340)
    ao = node(ue.MaterialExpressionMultiply, 750, 300)
    link(orm, ao, "A", "R")
    link(visibility, ao, "B")
    # The source's roughness is nearly uniform across skin and cloth.
    # Keep local texture variation and bring skin closer to a satin lobe.
    rough = blend(orm, node(ue.MaterialExpressionConstant, 625, 985, r=.455),
                  product(face, node(ue.MaterialExpressionConstant, 405, 1220, r=.82), 650, 1140),
                  960, 935, "G")
    spec = blend(node(ue.MaterialExpressionConstant, 670, 1390, r=.245),
                 node(ue.MaterialExpressionConstant, 670, 1520, r=.36), face, 940, 1395)
    if detailed:
        # One extra linear texture sample for the close camera. The fabric,
        # hair and grain masks are band-limited by ordinary texture mipmaps.
        uv = node(ue.MaterialExpressionTextureCoordinate, -940, 1780, coordinate_index=3)
        fibres = node(ue.MaterialExpressionTextureSample, -700, 1780,
                      texture=texture("T_Groom", True),
                      sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
        link(uv, fibres, "UVs")
        coords = node(ue.MaterialExpressionTextureCoordinate, -940, 2200, coordinate_index=2)
        wet = component(True, 2180)
        silhouette = component(False, 2330)

        def linear(src, channel, gain, bias, x, y):
            scaled = node(ue.MaterialExpressionMultiply, x, y, const_b=gain)
            link(src, scaled, "A", channel)
            result = node(ue.MaterialExpressionAdd, x+180, y, const_b=bias)
            link(scaled, result, "A")
            return result

        def add(a, b, x, y):
            result = node(ue.MaterialExpressionAdd, x, y)
            link(a, result, "A")
            link(b, result, "B")
            return result

        def pair(src, a, b, x, y):
            result = node(ue.MaterialExpressionAppendVector, x, y)
            link(src, result, "A", a)
            link(src, result, "B", b)
            return result

        def inverse(src, x, y):
            result = node(ue.MaterialExpressionOneMinus, x, y)
            link(src, result, "")
            return result

        # Dark atlas pixels alone cannot distinguish eyebrows from scalp,
        # or a black garment from loose hair. Combine colour with bind masks.
        dark = node(ue.MaterialExpressionSaturate, 40, 2490)
        link(linear(dot((.25, .65, .10), 2530), "", -14., 1.14, -350, 2430), dark, "")
        hair = product(silhouette, dark, 240, 2380)
        skin = product(face, product(inverse(hair, 455, 2380), inverse(wet, 455, 2540),
                                    660, 2370), 855, 2250)
        # Vertex blue above the collar is 0 at the cheeks/ears, .5 on
        # ordinary skin and 1 at the nose, forehead and lower lip.
        flush = node(ue.MaterialExpressionSaturate, 1030, 1900)
        link(linear(dye, "B", -2., 1., 660, 1900), flush, "")
        rose = node(ue.MaterialExpressionConstant3Vector, 1230, 1690,
                    constant=ue.LinearColor(1.06, .931, .917, 1.))
        blush = product(skin, flush, 1260, 1910)
        shaded = blend(shaded, product(shaded, rose, 1520, -80), blush, 1750, -250)
        weave = linear(fibres, "R", .42, .79, -390, 1650)
        strands = linear(fibres, "G", 1.44, .45, -390, 1870)
        detail = blend(blend(weave, white, neck, 230, 1730), strands, hair, 490, 1760)
        shaded = product(shaded, detail, 1970, -310)
        # Vary the lobe rather than painting highlights. A roughness floor
        # keeps the fine crests from sparkling as the handheld camera moves.
        zone = linear(dye, "B", -.177, .536, 1240, 2150)
        oil = add(zone, linear(fibres, "B", .117, -.0585, 1270, 2310), 1680, 2150)
        rough = blend(rough, oil, skin, 1680, 1060)
        hair_rough = linear(fibres, "G", -.246, .565, 1430, 1320)
        rough = blend(rough, hair_rough, hair, 1910, 1090)
        rough = blend(rough, node(ue.MaterialExpressionConstant, 1900, 1300, r=.235),
                      wet, 2140, 1100)
        spec = blend(spec, node(ue.MaterialExpressionConstant, 1600, 1540, r=.409),
                     hair, 1840, 1490)
        spec = blend(spec, node(ue.MaterialExpressionConstant, 1900, 1670, r=.41),
                     wet, 2140, 1510)
        if index == 0:
            # The lower lip crosses two UV islands. The scan's baked tangent
            # normal has a spurious ridge along each cut. Feather both sides
            # to the continuous welded vertex normal within four atlas texels.
            atlas = node(ue.MaterialExpressionTextureCoordinate, -950, 2760)

            def cut(x, y, dx, dy, row):
                center = node(ue.MaterialExpressionConstant2Vector, -940, row,
                              r=x/2048., g=y/2048.)
                delta = node(ue.MaterialExpressionSubtract, -710, row)
                link(atlas, delta, "A")
                link(center, delta, "B")

                def projection(u, v, line):
                    axis = node(ue.MaterialExpressionConstant2Vector, -510, line, r=u*2048, g=v*2048)
                    dot_uv = node(ue.MaterialExpressionDotProduct, -310, line)
                    link(delta, dot_uv, "A")
                    link(axis, dot_uv, "B")
                    dist = node(ue.MaterialExpressionAbs, -100, line)
                    link(dot_uv, dist, "")
                    return dist
                across = linear(projection(-dy, dx, row), "", -.32, 1.44, 90, row)
                along = linear(projection(dx, dy, row+175), "", -.16, 4.5, 90, row+175)
                inner = node(ue.MaterialExpressionMin, 515, row)
                link(across, inner, "A")
                link(along, inner, "B")
                result = node(ue.MaterialExpressionSaturate, 730, row)
                link(inner, result, "")
                return result

            mask = node(ue.MaterialExpressionMax, 955, 3020)
            link(cut(783.2, 100.2, .998, .062, 2860), mask, "A")
            link(cut(1819.9, 1657.9, .53, -.848, 3280), mask, "B")
            flat = node(ue.MaterialExpressionConstant3Vector, 1090, 2740,
                        constant=ue.LinearColor(0., 0., 1., 1.))
            normal = blend(normal, flat, mask, 1340, 2770)
        # Signed pore slopes in BA. Green stores cross-strand slope,
        # rotated from the bind projection into the scan's tangent frame
        # by vertex RG. Both average to neutral as the mip level increases.
        pores = linear(pair(fibres, "B", "A", 1390, 3050), "", .18, -.09, 1600, 3050)
        axis = linear(pair(dye, "R", "G", 1390, 3300), "", 2., -1., 1600, 3300)
        ridges = product(axis, linear(fibres, "G", .96, -.48, 1590, 3480), 2000, 3300)
        relief = blend(product(skin, pores, 2000, 3060), ridges, product(hair, neck, 2010, 3550),
                       2250, 3210)
        bump = node(ue.MaterialExpressionAppendVector, 2480, 3220)
        link(relief, bump, "A")
        link(node(ue.MaterialExpressionConstant, 2250, 3430, r=0.), bump, "B")
        total = add(normal, bump, 2690, 2970)
        normal = node(ue.MaterialExpressionNormalize, 2910, 2970)
        link(total, normal, "")
        ray = node(ue.MaterialExpressionReflectionVectorWS, 3030, 2420)
        rim = node(ue.MaterialExpressionFresnel, 3030, 2590, exponent=2.8, base_reflect_fraction=0.)
        sheen = reflection("Sky sheen and soft skin return", 3390, 2340, """
            float sky = smoothstep(-0.15,0.84,Reflected.z);
            float band = saturate(1.0-abs(Reflected.z-0.55)*1.75);
            float3 sheen = sky * float3(.016,.018,.022)
                + band * band * float3(.018,.013,.010)
                + Edge * float3(.055,.047,.041);
            float3 scatter = float3(.029,.013,.009) * (0.36 + Edge);
            return OpenSky * (HairAmount * sheen * StrandVariation + SkinAmount * scatter);
        """, Reflected=ray, Edge=rim, OpenSky=visibility, HairAmount=hair, SkinAmount=skin,
                           StrandVariation=strands)
        if not edit.connect_material_property(sheen, "", mp.MP_EMISSIVE_COLOR):
            raise RuntimeError(name + " failed to connect the portrait reflection")
    for sample, channel, prop in ((lit(shaded, 2190, -310), "", mp.MP_BASE_COLOR),
                                  (normal, "", mp.MP_NORMAL),
                                  (rough, "", mp.MP_ROUGHNESS),
                                  (spec, "", mp.MP_SPECULAR),
                                  (orm, "B", mp.MP_METALLIC),
                                  (ao, "", mp.MP_AMBIENT_OCCLUSION)):
        if not edit.connect_material_property(sample, channel, prop):
            raise RuntimeError(f"{name} output failed at {prop}")
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError("Could not save " + name)
    ue.log("Breakwater saved " + name)


import_missing(f"T_Walker{i}{suffix}" for i in range(6) for suffix in ("", "_ORM", "_N"))
for i in range(6):
    walker(i)

import_missing(["T_Groom", "T_Cornea"])
for i in range(6):
    walker(i, detailed=True)

ocular()
