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
        path = source / (name + (".tga" if name in ("T_Groom", "T_Cornea", "T_Tailor") else ".jpg"))
        if not path.is_file():
            if name == "T_Tailor":
                raise RuntimeError(f"Missing {path.name}. Generate it with Scripts/Tailor.cpp.")
            if name == "T_Cornea":
                raise RuntimeError(f"Missing {path.name}. Generate it with Scripts/Cornea.cpp.")
            if name == "T_Groom":
                raise RuntimeError(f"Missing {path.name}. Generate it with Scripts/Groom.cpp.")
            script = "wharf-cast.py path/to/GLBs" if name.startswith(tuple(f"T_Walker{i}" for i in range(6,10))) else "extract-crowd.py"
            raise RuntimeError(f"Missing {path.name}. Run python3 Scripts/{script} first.")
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
    # by texture streaming. Keep the original close-up atlases resident.
    # The additional four are street-only. Cap those colors at 1K.
    tc = ue.TextureCompressionSettings
    options = {"compression_settings": tc.TC_MASKS if packed else tc.TC_DEFAULT,
               "srgb": not packed, "never_stream": True, "max_texture_size": 512 if packed else 2048}
    if name in ("T_Tailor", "T_Walker6", "T_Walker7", "T_Walker8", "T_Walker9"):
        options["max_texture_size"] = 1024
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
    rough = node(ue.MaterialExpressionLinearInterpolate, -380, 260, const_a=.55, const_b=.209)
    link(color, rough, "Alpha", "A")
    # The little sky reflection should survive in shadow. Integrate the
    # highlight over a pixel and dim it as the lids converge.
    uv = node(ue.MaterialExpressionTextureCoordinate, -920, 460)
    ray = node(ue.MaterialExpressionReflectionVectorWS, -920, 660)
    glint = reflection("Corneal window", -420, 530, """
        float2 mm = (LensUV - 0.5) * float2(40.0,-20.0);
        float2 pixel = fwidth(mm);
        float2 window = mm - float2(-1.88,1.63 + 0.86*Reflected.z);
        float2 radii = float2(1.08,0.72) + min(pixel,2.0)*0.32;
        float2 q = window / radii;
        float spot = saturate(1.0-dot(q,q));
        float sky = smoothstep(-0.05,0.34,Reflected.z);
        float front = 1.0-smoothstep(4.2,7.0,length(mm));
        float coverage = saturate(1.65/max(0.01,pixel.x+pixel.y));
        // Under a hood or awning the white of the eye is never a light
        // source. Reserve the strongest catchlight for an upward reflection.
        float limbus = smoothstep(-0.16,0.18,Reflected.z);
        return Moisture * (sky * front * float3(.012,.018,.029)
            + spot * spot * coverage * (0.36+0.64*limbus) * float3(1.16,1.14,1.03));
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

    # The shirt colours on the source atlases differ. Retain hand,
    # neck and accessory pixels while varying the dye of repeated outfits.
    weights = [(0, 6, -2), (1.8, 1, -4), (-5, 1, 4),
               (4, -4, -2), (-7, 0, 8), (-3, -1, 5),
               (8, 2, -7), (-8, 6, -5), (-7, 5, 5), (0, 0, 0)]
    score = dot(weights[index], -680)
    if index == 8:
        # The teal knit is much darker than the neutral trousers. Isolate
        # it by chroma, excluding skin, then restore its luminance before
        # applying the shirt swatch. No additional texture lookup.
        knit = node(ue.MaterialExpressionSaturate, -120, -1150)
        link(dot((-31., -7., 32.), -1150), knit, "")
        both = node(ue.MaterialExpressionMax, 150, -1170)
        link(score, both, "A")
        link(knit, both, "B")
        score = both
    mask = node(ue.MaterialExpressionSaturate, 60, -680)
    link(score, mask, "")
    dye = node(ue.MaterialExpressionVertexColor, 30, -990)
    amount = node(ue.MaterialExpressionMultiply, 290, -690)
    link(mask, amount, "A")
    link(dye, amount, "B", "A")
    fabric = node(ue.MaterialExpressionMultiply, 250, -310)
    link(dye, fabric, "A")
    value = dot((.36, .53, .18), -390)
    if index == 8:
        gain = node(ue.MaterialExpressionLinearInterpolate, 200, -1390,
                    const_a=1.0, const_b=5.3)
        link(knit, gain, "Alpha")
        restored = node(ue.MaterialExpressionMultiply, 455, -1320)
        link(value, restored, "A")
        link(gain, restored, "B")
        value = restored
    link(value, fabric, "B")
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
                constant=ue.LinearColor(1.012, .935, .894, 1.0))
    tone = product(base, tint, 800, -255)
    pigment = blend(base, tone, face, 1040, -375)
    # Put some cavity contrast in diffuse too. Mobile direct illumination
    # ignores the ambient occlusion pin, especially in full sun.
    white = node(ue.MaterialExpressionConstant, 395, 600, r=1.0)
    diffuse = blend(white, visibility, node(ue.MaterialExpressionConstant, 395, 725, r=.87), 665, 620)
    shaded = product(pigment, diffuse, 1280, -340)
    ao = node(ue.MaterialExpressionMultiply, 750, 300)
    link(orm, ao, "A", "R")
    link(visibility, ao, "B")
    # The source's roughness is nearly uniform across skin and cloth.
    # Keep local texture variation and bring skin closer to a satin lobe.
    rough = blend(orm, node(ue.MaterialExpressionConstant, 625, 985, r=.502),
                  product(face, node(ue.MaterialExpressionConstant, 405, 1220, r=.82), 650, 1140),
                  960, 935, "G")
    spec = blend(node(ue.MaterialExpressionConstant, 670, 1390, r=.214),
                 node(ue.MaterialExpressionConstant, 670, 1520, r=.322), face, 940, 1395)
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

    # UV2.r is signed. Eye highlights live above zero, fabric below.
    # UV3 follows the shirt pattern over the torso and the hair on the
    # head. These coordinates are bound once and travel with the surface.
    uv = node(ue.MaterialExpressionTextureCoordinate, -940, 1780, coordinate_index=3)
    coords = node(ue.MaterialExpressionTextureCoordinate, -940, 2200, coordinate_index=2)
    region = component(True, 2180)
    silhouette = component(False, 2330)
    # Dark atlas pixels alone cannot distinguish eyebrows from scalp,
    # or a black garment from loose hair. Combine colour with bind masks.
    pigment_mask = node(ue.MaterialExpressionSaturate, 40, 2490)
    if index == 9:
        # The silver cut is cool and bright on the atlas. Reject both
        # warmer skin and the near-black navy jumper below its neckline.
        key = linear(dot((-3.6, 3.4, 2.2), 2530), "", 1.75, -.52, -350, 2430)
    elif index == 6:
        # Greying crew cut and beard have similar RGB values. The
        # underlying skin has a much warmer red-to-green ratio.
        key = linear(dot((-2., 2.7, 1.4), 2530), "", 3.2, -.43, -350, 2430)
    elif index == 7:
        # Reject warm skin and the saturated green shirt under the long cut.
        key = linear(dot((1.19, .28, .14), 2530), "", -35., 1.39, -350, 2430)
    else:
        key = linear(dot((.25, .65, .10), 2530), "", -14., 1.14, -350, 2430)
    link(key, pigment_mask, "")
    hair = product(silhouette, pigment_mask, 240, 2380)

    tailor = node(ue.MaterialExpressionTextureSample, -700, 3860,
                  texture=texture("T_Tailor", True),
                  sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    link(uv, tailor, "UVs")
    fabric_region = node(ue.MaterialExpressionSaturate, 150, 3750)
    link(linear(region, "", -1., 0., -295, 3750), fabric_region, "")
    cloth = product(fabric_region, inverse(hair, 485, 3740), 715, 3700)
    # Woven variation in B survives farther away than the thread relief.
    # A controls the checked overshirt. Other garments use the plain weave.
    weave = linear(tailor, "B", 1.42, .244, 120, 3910)
    if index in (1, 2):
        check = linear(tailor, "A", 2.82, -.365, 115, 4110)
        weave = product(weave, check, 495, 3970)
    strength = blend(white, weave, cloth, 936, 3870)
    shaded = product(shaded, strength, 1520, -345)
    matte = linear(tailor, "B", -.18, .835, 255, 4300)
    rough = blend(rough, matte, cloth, 1160, 945)
    spec = blend(spec, node(ue.MaterialExpressionConstant, 896, 4380, r=.167),
                 cloth, 1160, 1405)
    yarn = linear(pair(tailor, "R", "G", 365, 4600), "", .49, -.245, 655, 4600)
    garment_slope = product(yarn, cloth, 1060, 4520)
    if detailed:
        # Close residents also get facial pores and strand ridges.
        fibres = node(ue.MaterialExpressionTextureSample, -700, 1780,
                      texture=texture("T_Groom", True),
                      sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
        link(uv, fibres, "UVs")
        wet = node(ue.MaterialExpressionSaturate, 320, 2230)
        link(region, wet, "")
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
        strands = linear(fibres, "G", 1.44, .45, -390, 1870)
        detail = blend(white, strands, hair, 490, 1760)
        shaded = product(shaded, detail, 1970, -310)
        # Vary the lobe rather than painting highlights. A roughness floor
        # keeps the fine crests from sparkling as the handheld camera moves.
        zone = linear(dye, "B", -.177, .536, 1240, 2150)
        oil = add(zone, linear(fibres, "B", .117, -.0585, 1270, 2310), 1680, 2150)
        rough = blend(rough, oil, skin, 1680, 1060)
        hair_rough = linear(fibres, "G", -.165, .674, 1430, 1320)
        rough = blend(rough, hair_rough, hair, 1910, 1090)
        rough = blend(rough, node(ue.MaterialExpressionConstant, 1900, 1300, r=.235),
                      wet, 2140, 1100)
        spec = blend(spec, node(ue.MaterialExpressionConstant, 1600, 1540, r=.246),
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
        relief = add(relief, garment_slope, 2480, 3240)
        ray = node(ue.MaterialExpressionReflectionVectorWS, 3030, 2420)
        rim = node(ue.MaterialExpressionFresnel, 3030, 2590, exponent=2.8, base_reflect_fraction=0.)
        sheen = reflection("Sky sheen and soft skin return", 3390, 2340, """
            float sky = smoothstep(-0.15,0.84,Reflected.z);
            float band = saturate(1.0-abs(Reflected.z-0.55)*1.75);
            float3 sheen = sky * float3(.016,.018,.022)
                + band * band * float3(.018,.013,.010)
                + Edge * float3(.055,.047,.041);
            float3 scatter = float3(.029,.013,.009) * (0.36 + Edge);
            return OpenSky * (0.31 * HairAmount * sheen * StrandVariation + SkinAmount * scatter);
        """, Reflected=ray, Edge=rim, OpenSky=visibility, HairAmount=hair, SkinAmount=skin,
                           StrandVariation=strands)
        if not edit.connect_material_property(sheen, "", mp.MP_EMISSIVE_COLOR):
            raise RuntimeError(name + " failed to connect the portrait reflection")
    else:
        # Keep the broad locks, sheen and fine cross-strand ridges at
        # different frequencies. Reuse the portrait texture already in
        # memory. The two hairless or covered scans need no extra fetch.
        groom = None
        if index not in (4, 8):
            groom = node(ue.MaterialExpressionTextureSample, -697, 1780,
                         texture=texture("T_Groom", True),
                         sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
            strand_uv = linear(uv, "", 2.45, 0., -899, 1700) if index in (6, 7, 9) else uv
            link(strand_uv, groom, "UVs")
        if index in (6, 7, 9):
            # Stretched UV3 follows the locks. Use the same filtered noise
            # for clump value and roughness, even when the head turns.
            gain, bias = {6: (1.62, .012), 7: (3.62, .21), 9: (2.05, -.34)}[index]
            strand = linear(tailor, "B", gain, bias, 1380, 4570)
            floor = node(ue.MaterialExpressionMax, 1730, 4670, const_b=.22)
            link(strand, floor, "A")
            strand = floor
            strand_rough = linear(tailor, "B", -.35, .723, 1300, 1250)
            relief = add(garment_slope, product(yarn, hair, 1350, 4300), 1690, 4300)
        else:
            strand = linear(tailor, "B", .91, .48, 1380, 4570)
            strand_rough = node(ue.MaterialExpressionConstant, 1300, 1250, r=.615)
            relief = garment_slope
        if groom is not None:
            # G is the signed slope across a lock. An opposed pair of
            # slopes shades the two sides and cancels in distant mips.
            ridge = linear(groom, "G", 1.22, .39, -255, 1960)
            strand = product(strand, ridge, 1700, 4180)
            glint = linear(groom, "G", -.215, .1075, 1490, 1280)
            strand_rough = add(strand_rough, glint, 1660, 1210)
            # The tangent-space correction follows opposite directions
            # along and across a fibre. Limit the slope at grazing angles.
            axis = node(ue.MaterialExpressionConstant2Vector, 1450, 3580, r=.61, g=-.28)
            sweep = product(axis, linear(groom, "G", .83, -.415, 1410, 3700), 1700, 3590)
            relief = add(relief, product(sweep, hair, 1900, 3580), 2130, 3470)
        shaded = product(shaded, blend(white, strand, hair, 1650, 4600), 1930, -335)
        rough = blend(rough, strand_rough, hair, 1540, 1010)
        spec = blend(spec, node(ue.MaterialExpressionConstant, 1300, 1510, r=.226),
                     hair, 1540, 1410)
        # Restore skin detail on the lower resolution street scans. Reuse
        # the high-frequency slope pair already fetched for the garment.
        # The collar, hair and cloth masks keep this off collars and beards.
        skin = product(face, inverse(hair, 1770, 2050), 2010, 2030)
        skin = product(skin, linear(dye, "A", -1., 1., 1850, 2190), 2270, 2100)
        complexion = reflection("Socket depth, cheeks and lip colour", 2410, -430, """
            // R darkens the socket and mouth folds. A little more red
            // light reaches the bottom of a crease through living tissue.
            float3 shade = 1.0 - float3(.294,.371,.405) * Zones.r;
            float3 blood = 1.0 + Zones.g * float3(.115,-.185,-.182);
            float grain = clamp((Noise - .5) * .265, -.076, .076);
            float3 colour = blood * shade + grain * float3(.72,.94,1.);
            return Diffuse * lerp(float3(1.,1.,1.), colour, Amount);
        """, Zones=dye, Noise=(tailor, "B"), Amount=skin, Diffuse=shaded)
        shaded = complexion
        oil = linear(dye, "B", -.176, .563, 2180, 1200)
        lobe = add(oil, linear(tailor, "R", .11, -.055, 2120, 1340), 2590, 1170)
        rough = blend(rough, lobe, skin, 2840, 1100)
        if groom is not None:
            detail = linear(pair(groom, "B", "A", 1200, 3110), "", .21, -.105, 1560, 3130)
            pores = product(detail, skin, 2410, 3130)
        else:
            pores = product(yarn, linear(skin, "", .418, 0., 1980, 3160), 2410, 3130)
        relief = add(relief, pores, 2570, 3310)
    bump = node(ue.MaterialExpressionAppendVector, 2680, 3220)
    link(relief, bump, "A")
    link(node(ue.MaterialExpressionConstant, 2490, 3430, r=0.), bump, "B")
    total = add(normal, bump, 2890, 2970)
    normal = node(ue.MaterialExpressionNormalize, 3110, 2970)
    link(total, normal, "")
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


# Only Walker0..5 have the extra portrait pass.
# Run Scripts/wharf-cast.py to restore the source files for Walker6..9.
import_missing(["T_Tailor"])
import_missing(f"T_Walker{i}{suffix}" for i in range(10) for suffix in ("", "_ORM", "_N"))
for i in range(10):
    walker(i)

import_missing(["T_Groom", "T_Cornea"])
for i in range(6):
    walker(i, detailed=True)

ocular()
