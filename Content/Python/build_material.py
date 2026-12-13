"""Build ordinary cookable material graphs. Existing assets are left intact."""
import unreal as ue

edit = ue.MaterialEditingLibrary
assets = ue.EditorAssetLibrary
mp = ue.MaterialProperty


def build(name, graph):
    if assets.does_asset_exist("/Game/Materials/" + name):
        return
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, "/Game/Materials", ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + name)

    def node(cls, x, y, **attrs):
        result = edit.create_material_expression(mat, cls, x, y)
        for key, value in attrs.items():
            result.set_editor_property(key, value)
        return result

    def connect(src, dst, pin, channel=""):
        if not edit.connect_material_expressions(src, channel, dst, pin):
            raise RuntimeError(f"{name} connection failed at {pin}")

    def output(src, prop, channel=""):
        if not edit.connect_material_property(src, channel, prop):
            raise RuntimeError(f"{name} output failed at {prop}")

    if name == "M_Twilight":
        mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property("is_sky", True)
    if name in ("M_Contact", "M_Dust"):
        mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    graph(node, connect, output)
    mat.set_editor_property("two_sided", True)
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError("Could not save " + name)
    ue.log("Breakwater saved " + name)


def quay(node, connect, output):
    # UV0 carries surface roughness and lamp strength on the city mesh.
    color = node(ue.MaterialExpressionVertexColor, -760, 0)
    uv = node(ue.MaterialExpressionTextureCoordinate, -760, 350)
    rough = node(ue.MaterialExpressionComponentMask, -490, 290, r=True, g=False)
    glow = node(ue.MaterialExpressionComponentMask, -490, 490, r=False, g=True)
    light = node(ue.MaterialExpressionMultiply, -230, 500)
    connect(uv, rough, "")
    connect(uv, glow, "")
    connect(color, light, "A")
    connect(glow, light, "B")
    output(color, mp.MP_BASE_COLOR)
    output(rough, mp.MP_ROUGHNESS)
    output(light, mp.MP_EMISSIVE_COLOR)


def asphalt(node, connect, output):
    # World-aligned UVs, with longitudinal wear and damp patches in vertex alpha.
    bc = assets.load_asset("/Game/Building/Textures/T_PolishedConcrete01_BC")
    normal = assets.load_asset("/Game/Building/Textures/T_FineConcrete01_N")
    if not bc or not normal:
        raise RuntimeError("Missing road textures. Run Scripts/setup-art.sh first.")
    tint = node(ue.MaterialExpressionVertexColor, -1000, -280)
    grain = node(ue.MaterialExpressionTextureSample, -1000, 40, texture=bc)
    relief = node(ue.MaterialExpressionTextureSample, -420, 710, texture=normal,
                  sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    contrast = node(ue.MaterialExpressionMultiply, -680, 70, const_b=1.55)
    bias = node(ue.MaterialExpressionAdd, -470, 70, const_b=0.35)
    paint = node(ue.MaterialExpressionMultiply, -230, -70)
    connect(grain, contrast, "A")
    connect(contrast, bias, "A")
    connect(bias, paint, "B")
    connect(tint, paint, "A")
    sheen = node(ue.MaterialExpressionMultiply, -650, 410, const_b=0.26)
    rough = node(ue.MaterialExpressionAdd, -260, 420)
    connect(grain, sheen, "A", "R")
    connect(tint, rough, "A", "A")
    connect(sheen, rough, "B")
    output(paint, mp.MP_BASE_COLOR)
    output(rough, mp.MP_ROUGHNESS)
    output(relief, mp.MP_NORMAL)


build("M_Quay", quay)
build("M_Asphalt", asphalt)


def tidal_water(node, connect, output):
    ripples = assets.load_asset("/Game/Building/Textures/T_FineConcrete01_N")
    tint = node(ue.MaterialExpressionVertexColor, -400, -250)
    gloss = node(ue.MaterialExpressionConstant, -400, -60, r=0.175)
    output(tint, mp.MP_BASE_COLOR)
    output(gloss, mp.MP_ROUGHNESS)
    layers = []
    for i, (u, v, sx, sy) in enumerate(((1.0, 1.0, .023, .009), (1.67, .63, -.013, .019))):
        y = 250 + 390*i
        uv = node(ue.MaterialExpressionTextureCoordinate, -1200, y, u_tiling=u, v_tiling=v)
        pan = node(ue.MaterialExpressionPanner, -940, y, speed_x=sx, speed_y=sy)
        wave = node(ue.MaterialExpressionTextureSample, -710, y, texture=ripples,
                    sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        connect(uv, pan, "Coordinate")
        connect(pan, wave, "UVs")
        layers.append(wave)
    mix = node(ue.MaterialExpressionAdd, -360, 360)
    connect(layers[0], mix, "A")
    connect(layers[1], mix, "B")
    unit = node(ue.MaterialExpressionNormalize, -150, 360)
    connect(mix, unit, "")
    output(unit, mp.MP_NORMAL)


build("M_Tide", tidal_water)


def contact(node, connect, output):
    black = node(ue.MaterialExpressionConstant, -260, 0, r=0.0)
    color = node(ue.MaterialExpressionVertexColor, -260, 240)
    output(black, mp.MP_EMISSIVE_COLOR)
    output(color, mp.MP_OPACITY, "A")


def dust(node, connect, output):
    color = node(ue.MaterialExpressionVertexColor, -260, 240)
    output(color, mp.MP_EMISSIVE_COLOR)
    output(color, mp.MP_OPACITY, "A")


build("M_Contact", contact)
build("M_Dust", dust)

# Projected masonry grain uses UVs in metres. Keep the original vertex palette
# for clothes and metal, and break up large plaster faces under raking light.
def plaster(node, connect, output):
    tex = assets.load_asset("/Game/Building/Textures/T_PolishedConcrete01_BC")
    grain = node(ue.MaterialExpressionTextureSample, -900, 0, texture=tex)
    tint = node(ue.MaterialExpressionVertexColor, -640, -400)
    gain = node(ue.MaterialExpressionMultiply, -620, 0, const_b=0.93)
    bias = node(ue.MaterialExpressionAdd, -410, 0, const_b=0.69)
    paint = node(ue.MaterialExpressionMultiply, -170, -250)
    rough = node(ue.MaterialExpressionConstant, -130, 120, r=0.68)
    connect(grain, gain, "A")
    connect(gain, bias, "A")
    connect(tint, paint, "A")
    connect(bias, paint, "B")
    output(paint, mp.MP_BASE_COLOR)
    output(rough, mp.MP_ROUGHNESS)


def panes(node, connect, output):
    tint = node(ue.MaterialExpressionVertexColor, -720, -300)
    grazing = node(ue.MaterialExpressionFresnel, -720, 10)
    reflected = node(ue.MaterialExpressionMultiply, -360, 0)
    rim = node(ue.MaterialExpressionConstant3Vector, -670, 320,
               constant=ue.LinearColor(.26, .44, .54, 1))
    gloss = node(ue.MaterialExpressionConstant, -190, 270, r=.124)
    metal = node(ue.MaterialExpressionConstant, -190, 430, r=.46)
    connect(grazing, reflected, "A")
    connect(rim, reflected, "B")
    output(tint, mp.MP_BASE_COLOR)
    output(reflected, mp.MP_EMISSIVE_COLOR)
    output(gloss, mp.MP_ROUGHNESS)
    output(metal, mp.MP_METALLIC)


def horizon(node, connect, output):
    env = node(ue.MaterialExpressionTextureSample, -540, 0,
               texture=assets.load_asset("/Game/Materials/T_Sunset"))
    intensity = node(ue.MaterialExpressionMultiply, -230, 0, const_b=2.2)
    connect(env, intensity, "A")
    output(intensity, mp.MP_EMISSIVE_COLOR)


build("M_Plaster", plaster)
build("M_Glazing", panes)
if not assets.does_asset_exist("/Game/Materials/T_Sunset"):
    from pathlib import Path
    task = ue.AssetImportTask()
    task.set_editor_property("filename",str(Path(__file__).resolve().parents[2]/"Build"/"T_Sunset.tga"))
    task.set_editor_property("destination_path","/Game/Materials")
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
if assets.does_asset_exist("/Game/Materials/T_Sunset"):
    build("M_Twilight", horizon)
