"""Build the two meadow materials in a disposable GrassLab checkout."""

import unreal as u

assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = "/OpenGrass/Meadow"
props = u.MaterialProperty


class Graph:
    def __init__(self, name, **settings):
        path = folder + "/" + name
        self.mat = (assets.load_asset(path) if assets.does_asset_exist(path) else
                    tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew()))
        edit.delete_all_material_expressions(self.mat)
        if settings:
            self.mat.set_editor_properties(settings)
        self.y = 0

    def node(self, kind, **fields):
        value = edit.create_material_expression(self.mat, getattr(u, "MaterialExpression" + kind), -700, self.y)
        self.y += 200
        if fields:
            value.set_editor_properties(fields)
        return value

    def shader(self, title, code, size, **inputs):
        names = []
        for key in inputs:
            item = u.CustomInput()
            item.set_editor_property("input_name", key)
            names.append(item)
        output = getattr(u.CustomMaterialOutputType, "CMOT_FLOAT" + str(size))
        result = self.node("Custom", description=title, inputs=names, code=code, output_type=output)
        for key, expr in inputs.items():
            if not edit.connect_material_expressions(expr, "", result, key):
                raise RuntimeError(key)
        return result

    def channels(self, expr, rgba):
        mask = self.node("ComponentMask", **{channel: channel in rgba for channel in "rgba"})
        if not edit.connect_material_expressions(expr, "", mask, ""):
            raise RuntimeError("Invalid channel mask")
        return mask

    def finish(self, pins):
        for expr, prop in pins:
            if not edit.connect_material_property(expr, "", prop):
                raise RuntimeError(prop)
        edit.layout_material_expressions(self.mat)
        edit.recompile_material(self.mat)
        if not assets.save_loaded_asset(self.mat, False):
            raise RuntimeError(self.mat.get_name())


def wire(source, target, pin="", output=""):
    if not edit.connect_material_expressions(source, output, target, pin):
        raise RuntimeError(f"Could not wire {pin}")
    return target


def point(g, x):
    source = u.MaterialPositionTransformSource
    return wire(g.node("Constant3Vector", constant=u.LinearColor(x, 0, 0, 0)),
                g.node("TransformPosition", transform_source_type=source.TRANSFORMPOSSOURCE_INSTANCE,
                       transform_type=source.TRANSFORMPOSSOURCE_WORLD))


def wear(g, position):
    # Optional field contract shared with OpenFootpaths. A zero extent leaves plain grass.
    bounds = g.node("VectorParameter", parameter_name="FootpathBounds", default_value=u.LinearColor(0, 0, 0, 0))
    full = wire(bounds, g.node("AppendVector"), "A")
    wire(bounds, full, "B", "A")
    mask = g.node("TextureObjectParameter", parameter_name="FootpathMask",
                  texture=assets.load_asset("/Engine/EngineResources/WhiteSquareTexture"),
                  sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    return g.shader("Wear within field bounds", """
float2 uv = (P.xy - Bounds.xy) * Bounds.zw;
float2 inside = step(0,uv)*(1-step(1,uv));
float mask = Texture2DSampleLevel(Trail, TrailSampler, saturate(uv), 0).r;
return smoothstep(.025,.64,mask*inside.x*inside.y*step(1e-12,min(Bounds.z,Bounds.w)));
""", 1, P=position, Bounds=full, Trail=mask)


def meadow(card):
    options = dict(two_sided=True, tangent_space_normal=False, used_with_instanced_static_meshes=True)
    if card:
        options.update(blend_mode=u.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.38)
    g = Graph("M_MeadowCard" if card else "M_MeadowTuft", **options)
    root, edge = point(g, 0), point(g, 64)
    world = g.node("WorldPosition", world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    uv = g.node("TextureCoordinate")
    time = g.node("Time")
    wind = g.node("ScalarParameter", parameter_name="Wind", default_value=1.0)
    wave = g.shader("Breeze in centimetres", """
float a = sin(Root.x*.010 + Root.y*.0061 + Seconds*1.95);
float b = sin(Root.y*.013 - Root.x*.002 + Seconds*2.6);
return Wind * float2(2.1 + 1.8*a + .9*b, 1.2*b);
""", 2, Root=root, Seconds=time, Wind=wind)
    hue = g.shader("Meadow color variation", """
float patch = sin(Root.x * .0028 + sin(Root.y*.004)) * cos(Root.y*.0032);
float dry = saturate(.38 + patch*.52 + .17*sin(Root.x*.24 + Root.y*.37));
return lerp(float3(.38,.56,.44),float3(.89,.65,.58),dry);
""", 3, Root=root)
    tint = wire(hue, g.node("VertexInterpolator"))
    pins = []
    if card:
        camera = g.node("CameraPositionWS")
        # Instance space supplies the yaw and scale. Frame selection runs at the four corners.
        basis = """
float3 axis = Edge - Root;
float radius = max(.001, length(axis));
float3 center = Root + float3(0,0,radius * (26.0/64.0));
float3 eye = Camera - center;
float3 right = dot(eye.xy,eye.xy) < 1e-6 ? float3(0,1,0) : normalize(float3(-eye.y,eye.x,0));
float3 face = normalize(eye + float3(0,0,.0001));
"""
        tile = g.shader("OpenImpostor upper hemisphere nearest frame", basis + """
float2 local = float2(dot(face.xy,axis.xy),dot(face.xy,float2(-axis.y,axis.x))) / radius;
float2 xy = local / max(.0001,abs(local.x)+abs(local.y)+max(0,face.z));
float2 atlas = saturate(.5 + .5*float2(xy.x-xy.y,-xy.x-xy.y));
return floor(atlas * 7 + .5);
""", 2, Root=root, Edge=edge, Camera=camera)
        tile = wire(tile, g.node("VertexInterpolator"))
        surface = g.shader("Sample one padded view", """
float2 uv = (Tile*64.0 + 4.5 + UV*55.0) / 512.0;
float mip = clamp(log2(max(1.0,55.0*max(length(ddx(UV)),length(ddy(UV))))),0,2);
float4 c = Texture2DSampleLevel(Atlas, AtlasSampler, uv, mip);
return float4(c.rgb/max(.02,c.a),c.a);
""", 4, UV=uv, Tile=tile, Atlas=g.node("TextureObject", texture=atlas,
                                      sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))
        color = g.channels(surface, "rgb")
        pins.append((g.channels(surface, "a"), props.MP_OPACITY_MASK))
        wpo = g.shader("Face the eye and settle at the root", basis + """
float3 up = cross(face,right);
float3 corner = center + radius*(right*(UV.x*2-1) + up*(1-UV.y*2));
corner.xy += Wave*saturate((corner.z-Root.z)/52.0);
return lerp(corner, Root - float3(0,0,5), Wear) - P;
""", 3, Root=root, Edge=edge, Camera=camera, UV=uv, Wave=wave, Wear=wear(g, root), P=world)
        show = g.node("ScalarParameter", parameter_name="Highlight", default_value=0.0)
        pins.append((g.shader("Inspect impostor coverage", "return Amount*float3(.10,.6,.94);", 3,
                              Amount=show), props.MP_EMISSIVE_COLOR))
    else:
        color = g.node("VertexColor")
        wpo = g.shader("Bend tips and lower worn blades", """
float scale = length(Edge-Root)/64.0;
float2 sway = Wave*UV.y*UV.y*(1.0-Wear);
return float3(sway + float2(6,1)*UV.y*Wear,-(UV.x*scale+4.0)*Wear);
""", 3, Root=root, Edge=edge, UV=uv, Wave=wave, Wear=wear(g, world))
    # World-space normals are not auto-flipped on back faces. Give every side the same light.
    normal = g.node("Constant3Vector", constant=u.LinearColor(0, 0, 1, 0))
    # Unreal stores authored static mesh vertex colours in sRGB. The atlas is linear.
    shading = "Leaf.rgb" if card else "pow(saturate(Leaf.rgb),2.2)"
    base = g.shader("Leaf color", "return " + shading + " * Tint;", 3, Leaf=color, Tint=tint)
    g.finish(pins + [(base, props.MP_BASE_COLOR), (wpo, props.MP_WORLD_POSITION_OFFSET),
                     (normal, props.MP_NORMAL), (g.node("Constant", r=.86), props.MP_ROUGHNESS)])


if "-GrassLabSoil" in u.SystemLibrary.get_command_line().split():
    folder = "/Game/GrassLab"
    if not assets.does_directory_exist(folder):
        assets.make_directory(folder)
    soil = Graph("M_Sward", two_sided=True)
    soil.finish([(soil.node("VertexColor"), props.MP_BASE_COLOR),
                 (soil.node("Constant", r=.93), props.MP_ROUGHNESS)])
else:
    # A fresh commandlet can start before the registry has indexed plugin packages.
    u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([folder], True)
    atlas = u.load_object(None, folder + "/T_Meadow.T_Meadow")
    if not atlas:
        raise RuntimeError("Run OpenGrassBake first")
    meadow(False)
    meadow(True)
u.log("Meadow materials saved.")
