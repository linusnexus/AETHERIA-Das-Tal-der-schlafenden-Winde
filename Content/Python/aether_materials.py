"""Erzeugt alle Materialien von AETHERIA als Unreal-Assets unter /Game/Aetheria/Materials.

Der eigentliche Shader steht in Shaders/*.ush. Hier entsteht nur der Rahmen: je Oberflaeche ein Material mit einem
Custom-Knoten, der eine Funktion aus AetherUnreal.ush aufruft. Aufruf im Editor: siehe init_unreal.py.
Namen und Parameter muessen zu Source/Aetheria/Private/AetherMaterials.cpp passen (geprueft in Tests/unreal/materials_test.py).
"""
import hashlib
import os

import unreal

FOLDER = "/Game/Aetheria/Materials"
INCLUDE = "/Aetheria/AetherUnreal.ush"
VERSION = "8"  # erhoehen, wenn sich dieses Skript aendert, ohne dass sich sein Text aendern wuerde

# Name, Nummer in aether::Mat, Bauart
MATERIALS = [
    ("Terrain", 0, "fest"), ("Rock", 1, "instanz"), ("Planks", 2, "fest"), ("Timber", 3, "fest"), ("Plaster", 4, "fest"),
    ("Stone", 5, "fest"), ("Shingle", 6, "fest"), ("Floor", 7, "fest"), ("Brass", 8, "fest"), ("Iron", 9, "fest"),
    ("Cloth", 10, "stoff"), ("Log", 11, "fest"), ("Rope", 12, "fest"), ("Glass", 13, "glas"), ("Paper", 14, "fest"),
    ("Water", 15, "wasser"), ("Foliage", 16, "laub"), ("Grass", 17, "gras"), ("Bark", 18, "rinde"), ("Skin", 19, "fest"),
    ("Hair", 20, "stoff"), ("Eye", 21, "auge"), ("Glow", 22, "stoff"), ("Vfx", 23, "effekt"), ("Leather", 24, "fest"),
    ("Cloud", 25, "wolken"), ("Glaze", 26, "fest"), ("Marble", 27, "fest"), ("Crystal", 28, "fest"), ("Fur", 29, "fell"), ("Fall", 30, "fall"), ("SkyDome", 31, "himmel"), ("Ink", 32, "tusche"), ("Grade", 33, "farbkurve"),
]

# Kommen an Pflanzen und Steinen vor, die Unreal vielfach setzt (geprueft in Tests/unreal/layer_tests.cpp)
INSTANCED = ("Rock", "Foliage", "Grass", "Bark", "Plaster", "Glow", "Crystal")

MEL = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


class Graph:
    """Kleiner Helfer: legt Knoten an und merkt sich gemeinsame Eingaben."""

    def __init__(self, material):
        self.m = material
        self.cache = {}
        self.y = 0

    def node(self, cls, **props):
        self.y += 120
        n = MEL.create_material_expression(self.m, cls, -1200, self.y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def link(self, a, out, b, inp):
        if not MEL.connect_material_expressions(a, out, b, inp):
            raise RuntimeError("Verbindung %s.%s -> %s fehlgeschlagen" % (a.get_name(), out, inp))

    def shared(self, key, make):
        if key not in self.cache:
            self.cache[key] = make()
        return self.cache[key]

    # jede Eingabe: (Knoten, Ausgang)
    def world(self):
        def make():
            w = self.node(unreal.MaterialExpressionWorldPosition, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
            t = self.node(unreal.MaterialExpressionTruncateLWC)  # Weltlagen sind doppelt genau; die Shader rechnen einfach genau
            self.link(w, "", t, "")
            return t
        return self.shared("world", make), ""

    def camera(self):
        def make():
            t = self.node(unreal.MaterialExpressionTruncateLWC)
            self.link(self.node(unreal.MaterialExpressionCameraPositionWS), "", t, "")
            return t
        return self.shared("camera", make), ""

    def simple(self, key, cls, out="", **props):
        return self.shared(key, lambda: self.node(cls, **props)), out

    def uv(self, i=0):
        return self.simple("uv%d" % i, unreal.MaterialExpressionTextureCoordinate, coordinate_index=i)

    def color(self):
        return self.simple("vc", unreal.MaterialExpressionVertexColor)

    def alpha(self):
        return self.simple("vc", unreal.MaterialExpressionVertexColor, "A")

    def scalar(self, name, value=0.0):
        return self.simple("p" + name, unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)

    def vector(self, name, value, out=""):
        return self.simple("p" + name, unreal.MaterialExpressionVectorParameter, out, parameter_name=name, default_value=unreal.LinearColor(*value))

    def tint(self):
        def make():
            d = self.node(unreal.MaterialExpressionPerInstanceCustomData3Vector, data_index=0, const_default_value=unreal.LinearColor(1, 1, 1, 1))
            v = self.node(unreal.MaterialExpressionVertexInterpolator)
            self.link(d, "", v, "")
            return v
        return self.shared("tint", make), ""

    def custom(self, name, code, out_type, inputs, outputs=(), defines=()):
        c = MEL.create_material_expression(self.m, unreal.MaterialExpressionCustom, -500, 0)
        c.set_editor_property("description", name)
        c.set_editor_property("output_type", out_type)
        ins = []
        for key, _ in inputs:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", key)
            ins.append(i)
        c.set_editor_property("inputs", ins)
        outs = []
        for key, typ in outputs:
            o = unreal.CustomOutput()
            o.set_editor_property("output_name", key)
            o.set_editor_property("output_type", typ)
            outs.append(o)
        c.set_editor_property("additional_outputs", outs)
        defs = []
        for key, val in defines:
            d = unreal.CustomDefine()
            d.set_editor_property("define_name", key)
            d.set_editor_property("define_value", val)
            defs.append(d)
        c.set_editor_property("additional_defines", defs)
        c.set_editor_property("include_file_paths", [INCLUDE])
        c.set_editor_property("code", code)
        for key, (n, out) in inputs:
            self.link(n, out, c, key)
        return c

    def out(self, node, name, prop):
        if not MEL.connect_material_property(node, name, prop):
            raise RuntimeError("Ausgang %s -> %s fehlgeschlagen" % (name, prop))


SKY = ((0, 0, 0, 1), "RGB"), ((0, 0, 0, 1), "A")
OUTS = [("OutN", F3), ("OutMrs", F3), ("OutEmis", F3), ("OutOp", F1), ("OutAo", F1), ("OutSub", F3)]
TAIL = "OutN = o.N; OutMrs = o.Mrs; OutEmis = o.Emis; OutOp = o.Op; OutAo = o.Ao; OutSub = o.Sub; return o.Base;"


def sky_inputs(g):
    return [("InTime", g.scalar("Time")), ("InSky", g.vector("Sky", (0, 0, 0, 1))), ("InGust", g.vector("Sky", (0, 0, 0, 1), "A"))]


def mask(g, node, out, r=False, gg=False, b=False):
    m = g.node(unreal.MaterialExpressionComponentMask, r=r, g=gg, b=b, a=False)
    g.link(node, out, m, "")
    return m


def surface_outputs(g, c, lit=True, opacity=None, sub=False, ao=True):
    if lit:
        g.out(c, "", MP.MP_BASE_COLOR)
        g.out(c, "OutN", MP.MP_NORMAL)
        g.out(mask(g, c, "OutMrs", r=True), "", MP.MP_METALLIC)
        g.out(mask(g, c, "OutMrs", gg=True), "", MP.MP_ROUGHNESS)
        g.out(mask(g, c, "OutMrs", b=True), "", MP.MP_SPECULAR)
        if ao:
            g.out(c, "OutAo", MP.MP_AMBIENT_OCCLUSION)
    g.out(c, "OutEmis", MP.MP_EMISSIVE_COLOR)
    if opacity:
        g.out(c, "OutOp", opacity)
    if sub:
        g.out(c, "OutSub", MP.MP_SUBSURFACE_COLOR)


def skin_shadow(g, c):
    """Nur Haut und grosse Schwungfedern werfen Schatten, sonst fleckt sich das Fell selbst. UV1: Feld und Saat."""
    k = g.custom("Aetheria Fellschatten", "return InOp * ((InUv1.x > 0.5 && (InUv1.x < 4.5 || InUv1.y < 1.5)) ? 1.0 : 0.0);", F1, [("InOp", (c, "OutOp")), ("InUv1", g.uv(1))])
    s = g.node(unreal.MaterialExpressionShadowReplace)
    g.link(c, "OutOp", s, "Default")
    g.link(k, "", s, "Shadow")
    g.out(s, "", MP.MP_OPACITY_MASK)


def world_inputs(g):
    """Himmel, Tiefe, Wolkendecke und wie weit Elysara schon aus dem Dunst getreten ist (2 = alles offen)."""
    return [("InWorld", g.vector("World", (0, 0, 0, 2))), ("InOpen", g.vector("World", (0, 0, 0, 2), "A"))]


def optional(obj, name, value):
    """Eigenschaft, die es nicht in jeder Unreal-Fassung gibt."""
    try:
        obj.set_editor_property(name, value)
    except Exception as e:
        unreal.log_warning("AETHERIA: %s nicht gesetzt (%s)" % (name, e))


def build_surface(m, num, kind):
    g = Graph(m)
    two = kind in ("stoff", "laub", "gras", "glas", "auge", "fell")
    masked = kind in ("laub", "rinde", "auge", "fell")
    inst = kind in ("instanz", "laub", "gras", "rinde")
    m.set_editor_property("two_sided", two)
    m.set_editor_property("tangent_space_normal", False)
    if masked:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        m.set_editor_property("opacity_mask_clip_value", 0.5)
    if kind in ("laub", "gras", "fell"):
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    if kind == "glas":
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    if kind == "fest":
        optional(m, "used_with_nanite", True)
    uv = "AeUeUv(InUv, InUv1)" if kind in ("auge", "fell") else "InUv"
    tint = "InTint" if inst else "float3(1.0, 1.0, 1.0)"
    sight = "float4(InSight, InSightR)" if kind in ("laub", "rinde") else "float4(0.0, 0.0, 0.0, 0.0)"
    code = "AeOut o = AeUeSurface(%d.0, InWp, InN, InSide, %s, InVc, InVa, %s, InTime, float4(InSky, InGust), InView, InCam, %s, Parameters.SvPosition.xy, InSun, float4(InWorld, InOpen)); %s" % (num, uv, tint, sight, TAIL)
    ins = [("InWp", g.world()), ("InN", g.simple("n", unreal.MaterialExpressionVertexNormalWS)), ("InSide", g.simple("side", unreal.MaterialExpressionTwoSidedSign)),
           ("InUv", g.uv()), ("InVc", g.color()), ("InVa", g.alpha()), ("InView", g.simple("view", unreal.MaterialExpressionCameraVectorWS)), ("InCam", g.camera()), ("InSun", g.vector("Sun", (0.5, -0.5, 0.7, 0)))] + world_inputs(g) + sky_inputs(g)
    if kind in ("auge", "fell"):
        ins.append(("InUv1", g.uv(1)))
    if inst:
        ins.append(("InTint", g.tint()))
    if kind in ("laub", "rinde"):
        ins += [("InSight", g.vector("Sight", (0, 0, 0, 0))), ("InSightR", g.vector("Sight", (0, 0, 0, 0), "A"))]
    c = g.custom("Aetheria Oberflaeche", code, F3, ins, OUTS)
    op = MP.MP_OPACITY_MASK if masked else MP.MP_OPACITY if kind == "glas" else None
    surface_outputs(g, c, opacity=None if kind == "fell" else op, sub=kind in ("laub", "gras", "fell"), ao=kind != "glas")
    if kind == "fell":
        skin_shadow(g, c)
    if kind in ("stoff", "laub", "gras") and num != 22:
        w = g.custom("Aetheria Wind", "return AeUeWind(%d.0, InWp, InVa, InTime, float4(InSky, InGust), float4(InPush, InPushT), InBody);" % num, F3,
                     [("InWp", g.world()), ("InVa", g.alpha())] + sky_inputs(g) + [("InPush", g.vector("Push", (0, 0, 0, 9))), ("InPushT", g.vector("Push", (0, 0, 0, 9), "A")), ("InBody", g.vector("Body", (0, 0, -999, 0)))])
        g.out(w, "", MP.MP_WORLD_POSITION_OFFSET)
    if num in (10, 16, 17, 19, 20, 21, 24, 29):
        optional(m, "has_pixel_animation", True)  # hilft der zeitlichen Glaettung bei bewegten Eckpunkten


def build_special(m, num, kind):
    g = Graph(m)
    trans = kind in ("wasser", "fall", "effekt")
    if trans:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("two_sided", True)
    if kind == "wolken":  # die Wolkendecke ueber dem Tal reisst auf
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        m.set_editor_property("opacity_mask_clip_value", 0.5)
    if kind in ("wasser", "fall", "wolken"):
        m.set_editor_property("tangent_space_normal", False)
    if kind in ("wasser", "fall"):
        m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    col = [("InVc", g.color()), ("InVa", g.alpha()), ("InTime", g.scalar("Time"))]
    if kind == "wasser":
        c = g.custom("Aetheria Wasser", "AeOut o = AeUeWater(InWp, InUv, InVc, InVa, InTime, InView, InDepth, InPix); " + TAIL, F3,
                     [("InWp", g.world()), ("InUv", g.uv()), ("InView", g.simple("view", unreal.MaterialExpressionCameraVectorWS)), ("InDepth", g.simple("sd", unreal.MaterialExpressionSceneDepth)), ("InPix", g.simple("pd", unreal.MaterialExpressionPixelDepth))] + col, OUTS)
        surface_outputs(g, c, opacity=MP.MP_OPACITY, ao=False)
    elif kind == "fall":
        c = g.custom("Aetheria Wasserfall", "AeOut o = AeUeFall(InUv, InVc, InVa, InTime, InWp, InCam, float4(InWorld, InOpen)); " + TAIL, F3, [("InUv", g.uv()), ("InWp", g.world()), ("InCam", g.camera())] + world_inputs(g) + col, OUTS)
        surface_outputs(g, c, opacity=MP.MP_OPACITY, ao=False)
    elif kind == "effekt":
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        c = g.custom("Aetheria Effekt", "AeOut o = AeUeVfx(AeUeUv(InUv, InUv1), InVc, InVa, InTime); " + TAIL, F3, [("InUv", g.uv()), ("InUv1", g.uv(1))] + col, OUTS)
        surface_outputs(g, c, lit=False, opacity=MP.MP_OPACITY)
    elif kind == "wolken":
        c = g.custom("Aetheria Wolkenmeer", "AeOut o = AeUeCloud(InWp, InN, InVc, InVa, InTime); " + TAIL, F3, [("InWp", g.world()), ("InN", g.simple("n", unreal.MaterialExpressionVertexNormalWS))] + col, OUTS)
        surface_outputs(g, c, opacity=MP.MP_OPACITY_MASK)
    elif kind == "himmel":
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        m.set_editor_property("two_sided", True)
        optional(m, "is_sky", True)
        c = g.custom("Aetheria Himmel", "return AeUeSky(InWp, InCam, InSun, InTime, float4(InSky, InGust), float4(InWorld, InOpen));", F3, [("InWp", g.world()), ("InCam", g.camera()), ("InSun", g.vector("Sun", (0.5, -0.5, 0.7, 0)))] + world_inputs(g) + sky_inputs(g))
        g.out(c, "", MP.MP_EMISSIVE_COLOR)
    elif kind == "tusche":
        m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
        m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
        ids = unreal.SceneTextureId
        # Die vier Knoten melden dem Uebersetzer, welche Bilder gebraucht werden; gelesen wird im Custom-Knoten
        tex = [("InC", ids.PPI_POST_PROCESS_INPUT0), ("InD", ids.PPI_SCENE_DEPTH), ("InNrm", ids.PPI_WORLD_NORMAL), ("InId", ids.PPI_SHADING_MODEL_ID)]
        code = ("float2 px = View.BufferSizeAndInvSize.zw * max(1.0, View.ViewSizeAndInvSize.y / 1080.0); float3 keep = (InC.rgb + InD.rgb + InNrm.rgb + InId.rgb) * 0.0; "
                "return AeUePost(GetDefaultSceneTextureUV(Parameters, 14), GetDefaultSceneTextureUV(Parameters, 1), px, GetViewportUV(Parameters), InTime, InUnder, InInk) + min(keep, 0.0);")
        c = g.custom("Aetheria Tusche", code, F3, [(k, g.simple(k, unreal.MaterialExpressionSceneTexture, "Color", scene_texture_id=v)) for k, v in tex] + [("InTime", g.scalar("Time")), ("InUnder", g.scalar("Under")), ("InInk", g.scalar("Ink", 1.0))], defines=[("AETHER_POSTPROCESS", "1")])
        g.out(c, "", MP.MP_EMISSIVE_COLOR)
    elif kind == "farbkurve":
        # Ersetzt Unreals Filmkurve: ihr Fuss dunkelt schwache Farbkanaele ab, blaues und oranges Licht wird dann grell
        m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
        m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_REPLACING_TONEMAPPER)
        ids = unreal.SceneTextureId
        code = "float2 q = GetViewportUV(Parameters); return AeFinal(max(InC.rgb, 0.0) * View.OneOverPreExposure, max(InB.rgb, 0.0) * View.OneOverPreExposure, InExp, q, q * View.ViewSizeAndInvSize.xy);"
        c = g.custom("Aetheria Farbkurve", code, F3, [("InC", g.simple("InC", unreal.MaterialExpressionSceneTexture, "Color", scene_texture_id=ids.PPI_POST_PROCESS_INPUT0)),
                     ("InB", g.simple("InB", unreal.MaterialExpressionSceneTexture, "Color", scene_texture_id=ids.PPI_POST_PROCESS_INPUT1, filtered=True)), ("InExp", g.scalar("Exposure", 1.0))])
        g.out(c, "", MP.MP_EMISSIVE_COLOR)


def fingerprint():
    """Pruefsumme ueber Skript und Shader: aendert sie sich, werden die Materialien neu gebaut."""
    h = hashlib.sha1(VERSION.encode())
    root = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    files = [os.path.join(root, "Content", "Python", "aether_materials.py")] + [os.path.join(root, "Shaders", n) for n in ("AetherCommon.ush", "AetherSurface.ush", "AetherPost.ush", "AetherUnreal.ush")]
    for f in files:
        with open(f, "rb") as fh:
            h.update(fh.read().replace(b"\r\n", b"\n"))
    return h.hexdigest()


def outdated():
    lib = unreal.EditorAssetLibrary
    want = fingerprint()
    return [q for q in MATERIALS if not lib.does_asset_exist("%s/M_%s" % (FOLDER, q[0])) or str(lib.get_metadata_tag(lib.load_asset("%s/M_%s" % (FOLDER, q[0])), "AetherKey")) != want]


def build(force=False):
    """Baut fehlende und veraltete Materialien. Liefert die Zahl der gebauten."""
    lib = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    todo = MATERIALS if force else outdated()
    key = fingerprint()
    with unreal.ScopedSlowTask(max(1, len(todo)), "AETHERIA: Materialien werden gebaut") as task:
        task.make_dialog(False)
        for name, num, kind in todo:
            task.enter_progress_frame(1, "Material %s" % name)
            path = "%s/M_%s" % (FOLDER, name)
            if lib.does_asset_exist(path):
                m = lib.load_asset(path)
                MEL.delete_all_material_expressions(m)
            else:
                m = tools.create_asset("M_" + name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
            if name in INSTANCED:
                m.set_editor_property("used_with_instanced_static_meshes", True)
            if kind in ("fest", "instanz", "stoff", "laub", "gras", "rinde", "glas", "auge", "fell"):
                build_surface(m, num, kind)
            else:
                build_special(m, num, kind)
            MEL.recompile_material(m)
            lib.set_metadata_tag(m, "AetherKey", key)
            lib.save_loaded_asset(m, False)
    if todo:
        unreal.log("AETHERIA: %d Materialien gebaut." % len(todo))
    return len(todo)
