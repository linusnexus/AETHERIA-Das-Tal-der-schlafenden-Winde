"""Nachbau der benutzten Teile der Unreal-Python-API. Er kennt nur, was in der Dokumentation (5.7) steht, und beschwert
sich ueber alles andere. Er zeichnet die Materialgraphen auf, damit der Test sie pruefen und als HLSL uebersetzen kann."""
import os
import sys
import types

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
U = types.ModuleType("unreal")


def enum(name, *values):
    cls = type(name, (), {})
    for v in values:
        setattr(cls, v, "%s.%s" % (name, v))
    setattr(U, name, cls)


enum("MaterialProperty", "MP_EMISSIVE_COLOR", "MP_OPACITY", "MP_OPACITY_MASK", "MP_BASE_COLOR", "MP_METALLIC", "MP_SPECULAR", "MP_ROUGHNESS", "MP_NORMAL", "MP_WORLD_POSITION_OFFSET", "MP_SUBSURFACE_COLOR", "MP_AMBIENT_OCCLUSION")
enum("CustomMaterialOutputType", "CMOT_FLOAT1", "CMOT_FLOAT2", "CMOT_FLOAT3", "CMOT_FLOAT4")
enum("BlendMode", "BLEND_OPAQUE", "BLEND_MASKED", "BLEND_TRANSLUCENT")
enum("MaterialShadingModel", "MSM_UNLIT", "MSM_DEFAULT_LIT", "MSM_TWO_SIDED_FOLIAGE")
enum("TranslucencyLightingMode", "TLM_SURFACE_PER_PIXEL_LIGHTING")
enum("MaterialDomain", "MD_SURFACE", "MD_POST_PROCESS")
enum("BlendableLocation", "BL_SCENE_COLOR_BEFORE_DOF", "BL_REPLACING_TONEMAPPER")
enum("WorldPositionIncludedOffsets", "WPT_DEFAULT", "WPT_EXCLUDE_ALL_SHADER_OFFSETS")
enum("SceneTextureId", "PPI_POST_PROCESS_INPUT0", "PPI_POST_PROCESS_INPUT1", "PPI_SCENE_DEPTH", "PPI_WORLD_NORMAL", "PPI_SHADING_MODEL_ID")


class LinearColor:
    def __init__(self, r=0, g=0, b=0, a=0):
        self.v = (r, g, b, a)


class Obj:
    props = ()

    def __init__(self):
        self.p = {}

    def set_editor_property(self, k, v):
        if k not in self.props:
            raise Exception("%s kennt %s nicht" % (type(self).__name__, k))
        self.p[k] = v

    def get_name(self):
        return type(self).__name__


def cls(name, props=(), ins=(), outs=("",)):
    c = type(name, (Obj,), {"props": tuple(props), "ins": tuple(ins), "outs": tuple(outs)})
    setattr(U, name, c)
    return c


RGBA = ("", "R", "G", "B", "A")
cls("CustomInput", ["input_name"])
cls("CustomOutput", ["output_name", "output_type"])
cls("CustomDefine", ["define_name", "define_value"])
cls("MaterialExpressionWorldPosition", ["world_position_shader_offset"])
cls("MaterialExpressionTruncateLWC", [], ["Input"])
cls("MaterialExpressionCameraPositionWS")
cls("MaterialExpressionCameraVectorWS")
cls("MaterialExpressionVertexNormalWS")
cls("MaterialExpressionTwoSidedSign")
cls("MaterialExpressionTextureCoordinate", ["coordinate_index"])
cls("MaterialExpressionVertexColor", outs=RGBA)
cls("MaterialExpressionScalarParameter", ["parameter_name", "default_value"])
cls("MaterialExpressionVectorParameter", ["parameter_name", "default_value"], outs=RGBA)
cls("MaterialExpressionPerInstanceCustomData3Vector", ["data_index", "const_default_value"])
cls("MaterialExpressionVertexInterpolator", [], ["VS"])
cls("MaterialExpressionComponentMask", ["r", "g", "b", "a"], ["Input"])
cls("MaterialExpressionShadowReplace", [], ["Default", "Shadow"])
cls("MaterialExpressionSceneDepth")
cls("MaterialExpressionPixelDepth")
cls("MaterialExpressionSceneTexture", ["scene_texture_id", "filtered"], outs=("Color", "Size", "InvSize"))
cls("MaterialExpressionCustom", ["description", "output_type", "inputs", "additional_outputs", "additional_defines", "include_file_paths", "code"])
Material = cls("Material", ["two_sided", "tangent_space_normal", "blend_mode", "opacity_mask_clip_value", "shading_model", "translucency_lighting_mode", "used_with_instanced_static_meshes", "used_with_nanite", "material_domain", "blendable_location", "is_sky", "has_pixel_animation"])
cls("MaterialFactoryNew")


class MaterialEditingLibrary:
    @staticmethod
    def create_material_expression(m, c, x=0, y=0):
        n = c()
        n.links, n.home = {}, m
        m.nodes.append(n)
        return n

    @staticmethod
    def names(n):
        if isinstance(n, U.MaterialExpressionCustom):
            more = [o.p["output_name"] for o in n.p.get("additional_outputs", [])]
            return (["return"] + more if more else [""]), [i.p["input_name"] for i in n.p.get("inputs", [])]
        return list(n.outs), list(n.ins)

    @classmethod
    def connect_material_expressions(c, a, out, b, inp):
        outs, ins = c.names(a)[0], c.names(b)[1]
        if (out and out not in outs) or (inp and inp not in ins) or not ins:
            return False
        b.links[inp or ins[0]] = (a, out or outs[0])
        return True

    @classmethod
    def connect_material_property(c, a, out, prop):
        if out and out not in c.names(a)[0]:
            return False
        a.home.outs_[prop] = (a, out or c.names(a)[0][0])
        return True

    @staticmethod
    def recompile_material(m):
        m.compiled = True

    @staticmethod
    def delete_all_material_expressions(m):
        m.nodes, m.outs_ = [], {}


U.MaterialEditingLibrary, U.LinearColor = MaterialEditingLibrary, LinearColor
ASSETS = {}
STATE = {"saved": "", "ticks": {}, "loading": 0, "world": [], "bakes": 0, "crash": False, "menu": [], "cmd": "UnrealEditor Aetheria.uproject"}


class EditorAssetLibrary:
    does_asset_exist = staticmethod(lambda p: p in ASSETS)
    load_asset = staticmethod(lambda p: ASSETS.get(p))
    get_metadata_tag = staticmethod(lambda a, k: a.tags.get(k, ""))
    save_loaded_asset = staticmethod(lambda a, only_if_dirty=True: setattr(a, "saved", True) or True)

    @staticmethod
    def set_metadata_tag(a, k, v):
        a.tags[k] = v

    @staticmethod
    def list_assets(folder, recursive=True, include_folder=False):
        return [p for p in ASSETS if p.startswith(folder)]

    @staticmethod
    def delete_asset(p):
        return ASSETS.pop(p, None) is not None

    @staticmethod
    def save_asset(p, only_if_dirty=True):
        ASSETS[p].saved = True
        return True


class Tools:
    @staticmethod
    def create_asset(name, folder, c, factory):
        m = c()
        m.nodes, m.outs_, m.tags, m.name = [], {}, {}, name
        ASSETS["%s/%s" % (folder, name)] = m
        return m


class ScopedSlowTask:
    def __init__(self, n, text): pass
    def __enter__(self): return self
    def __exit__(self, *a): return False
    def make_dialog(self, cancel=False): pass
    def enter_progress_frame(self, n=1, text=""): pass


U.EditorAssetLibrary, U.ScopedSlowTask = EditorAssetLibrary, ScopedSlowTask
U.AssetToolsHelpers = type("AssetToolsHelpers", (), {"get_asset_tools": staticmethod(lambda: Tools)})
U.Paths = type("Paths", (), {"project_dir": staticmethod(lambda: ROOT + "/"), "project_saved_dir": staticmethod(lambda: STATE["saved"]), "convert_relative_path_to_full": staticmethod(os.path.abspath)})
WARN = []
U.log = lambda t: None
U.log_warning = WARN.append
U.log_error = WARN.append


class AetherBake:  # Source/Aetheria/Public/AetherBake.h
    @staticmethod
    def missing_meshes():
        return sum("/Game/Aetheria/World/" + n not in ASSETS for n in STATE["world"])

    @staticmethod
    def bake_world():
        STATE["bakes"] += 1
        if STATE["crash"]:
            raise RuntimeError("Absturz")
        for n in STATE["world"]:
            ASSETS.setdefault("/Game/Aetheria/World/" + n, types.SimpleNamespace(saved=False))
        return list(STATE["world"])


class Registry:
    @staticmethod
    def is_loading_assets():
        STATE["loading"] -= 1
        return STATE["loading"] >= 0


class Menu:
    def add_sub_menu(self, owner, section, name, label, tool_tip=""):
        return Menu()

    def add_menu_entry(self, section, e):
        STATE["menu"].append(e)


class Entry:
    def __init__(self, name="None", type=None):
        self.name = name

    def set_label(self, t): self.label = t
    def set_tool_tip(self, t): self.tip = t
    def set_string_command(self, kind, custom, code): self.code = code


enum("MultiBlockType", "MENU_ENTRY")
enum("ToolMenuStringCommandType", "PYTHON")
U.AetherBake, U.ToolMenuEntry = AetherBake, Entry
U.ToolMenus = type("ToolMenus", (), {"get": classmethod(lambda c: c()), "find_menu": lambda s, n: Menu() if n == "LevelEditor.MainMenu" else None, "refresh_all_widgets": lambda s: None})
U.AssetRegistryHelpers = type("AssetRegistryHelpers", (), {"get_asset_registry": staticmethod(lambda: Registry)})
U.SystemLibrary = type("SystemLibrary", (), {"get_command_line": staticmethod(lambda: STATE["cmd"])})


def register_slate_post_tick_callback(f):
    h = object()
    STATE["ticks"][h] = f
    return h


def unregister_slate_post_tick_callback(h):
    del STATE["ticks"][h]


def tick(n=1):
    for _ in range(n):
        for f in list(STATE["ticks"].values()):
            f(0.016)


U.register_slate_post_tick_callback, U.unregister_slate_post_tick_callback = register_slate_post_tick_callback, unregister_slate_post_tick_callback
sys.modules["unreal"] = U
