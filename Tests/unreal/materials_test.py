#!/usr/bin/env python3
"""Prueft das Material-Skript ohne Unreal: laeuft es gegen die dokumentierte API, passen Namen und Parameter zum C++-Teil,
und uebersetzt der erzeugte HLSL-Code (glslangValidator, falls vorhanden) fuer Pixel- und Eckpunktstufe?"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.dont_write_bytecode = True
sys.path[:0] = [HERE, os.path.join(ROOT, "Content", "Python")]
import fake_unreal as F  # noqa: E402
import aether_materials as A  # noqa: E402

bad = []
def check(ok, text):
    if not ok:
        bad.append(text)

n = A.build()
check(n == len(A.MATERIALS), "nicht alle Materialien gebaut")
check(A.outdated() == [] and A.build() == 0, "zweiter Lauf baut noch einmal")
check(A.build(force=True) == len(A.MATERIALS), "Neubau")
check(not F.WARN, "Warnungen: %s" % F.WARN)

# Start des Editors: warten, bauen, einmal backen, Reste loeschen, Absturz ueberstehen, Kommandozeile in Ruhe lassen
import runpy  # noqa: E402
import aether_editor as E  # noqa: E402
with tempfile.TemporaryDirectory() as saved:
    init = os.path.join(ROOT, "Content", "Python", "init_unreal.py")
    F.STATE.update(saved=saved, loading=3, world=["SM_haus_1", "SM_dach_2"])
    F.ASSETS["/Game/Aetheria/World/SM_alt_9"] = F.types.SimpleNamespace(saved=True)
    F.ASSETS["/Game/Aetheria/World/Eigenes"] = F.types.SimpleNamespace(saved=True)
    runpy.run_path(init, run_name="__main__")
    F.tick(3)
    check(F.STATE["bakes"] == 0 and len(F.STATE["ticks"]) == 1, "wartet nicht auf das Verzeichnis")
    F.tick(5)
    got = sorted(p.split("/")[-1] for p in F.ASSETS if "/World/" in p)
    check(F.STATE["bakes"] == 1 and not F.STATE["ticks"] and got == ["Eigenes", "SM_dach_2", "SM_haus_1"], "erster Start: %s" % got)
    check(all(getattr(F.ASSETS[p], "saved") for p in F.ASSETS), "nicht alles gespeichert")
    check(len(F.STATE["menu"]) == 2, "Menue")
    E.start(); F.tick(2)
    check(F.STATE["bakes"] == 1, "backt beim zweiten Start noch einmal")
    F.STATE.update(world=["SM_haus_3"], crash=True); E.start()
    try:
        F.tick(2)
        check(False, "Absturz blieb unbemerkt")
    except RuntimeError:
        pass
    F.STATE["ticks"].clear(); E.start(); F.tick(2)
    check(F.STATE["bakes"] == 2 and F.WARN, "backt nach einem Absturz beim Start erneut")
    F.STATE["crash"] = False
    for e in F.STATE["menu"][:2]:
        exec(e.code, {})
    check(F.STATE["bakes"] == 3 and "/Game/Aetheria/World/SM_haus_3" in F.ASSETS and not os.path.exists(os.path.join(saved, "Aetheria", "backen_laeuft.txt")), "Menue-Befehle")
    F.STATE["cmd"] = "UnrealEditor-Cmd Aetheria.uproject -run=Cook"; runpy.run_path(init, run_name="__main__")
    check(not F.STATE["ticks"], "aendert Assets beim Packen")
    F.STATE["cmd"] = "UnrealEditor Aetheria.uproject -game -windowed"; runpy.run_path(init, run_name="__main__")
    check(not F.STATE["ticks"], "baut Materialien, waehrend das Spiel laeuft")
    for p in [p for p in F.ASSETS if "/World/" in p]:
        del F.ASSETS[p]

# Abgleich mit dem C++-Teil
cpp = open(os.path.join(ROOT, "Source", "Aetheria", "Private", "AetherMaterials.cpp"), encoding="utf8").read()
names = re.search(r"kNames\[[^\]]*\]\s*=\s*\{(.*?)\};", cpp, re.S).group(1)
names = re.findall(r'TEXT\("(\w+)"\)', names)
check(names == [q[0] for q in A.MATERIALS], "Namen im C++-Teil weichen ab: %s" % names)
mats = re.search(r"enum class Mat[^{]*\{(.*?)Count", open(os.path.join(ROOT, "Source", "AetheriaCore", "Public", "Aether", "Mesh.h"), encoding="utf8").read(), re.S).group(1)
core = [q.strip() for q in mats.replace("\n", " ").split(",") if q.strip()]
check(core == [q[0] for q in A.MATERIALS[:len(core)]], "Reihenfolge weicht von aether::Mat ab")
check(A.FOLDER in cpp, "Ordner")
used = set()
TYPES = {"CMOT_FLOAT1": "float", "CMOT_FLOAT2": "float2", "CMOT_FLOAT3": "float3", "CMOT_FLOAT4": "float4"}
def width(node, out):
    k = type(node).__name__.replace("MaterialExpression", "")
    if k == "Custom":
        t = node.p["output_type"] if out in ("return", "") else [o.p["output_type"] for o in node.p["additional_outputs"] if o.p["output_name"] == out][0]
        return TYPES[t.split(".")[1]]
    if k in ("TruncateLWC", "VertexInterpolator", "ShadowReplace"):
        return width(*next(iter(node.links.values())))
    if k == "ComponentMask":
        return "float" + {1: "", 2: "2", 3: "3"}[sum(bool(node.p[c]) for c in "rgb")]
    if k == "TextureCoordinate":
        return "float2"
    if k == "SceneTexture":
        return "float4" if out == "Color" else "float2"
    if k in ("ScalarParameter", "TwoSidedSign", "SceneDepth", "PixelDepth") or out in ("R", "G", "B", "A"):
        return "float"
    return "float3"

WANT = {"BASE_COLOR": "float3", "NORMAL": "float3", "EMISSIVE_COLOR": "float3", "SUBSURFACE_COLOR": "float3", "WORLD_POSITION_OFFSET": "float3"}
jobs = []
for name, num, kind in A.MATERIALS:
    m = F.ASSETS["%s/M_%s" % (A.FOLDER, name)]
    check(m.compiled and m.saved, name + " nicht gespeichert")
    check(len(m.outs_) >= 1, name + " ohne Ausgang")
    check(m.p.get("used_with_instanced_static_meshes", False) == (name in A.INSTANCED), name + ": Freigabe fuer vielfach gesetzte Netze")
    for prop, (node, out) in m.outs_.items():
        p = prop.split(".MP_")[1]
        check(width(node, out) == WANT.get(p, "float"), "%s: %s bekommt %s" % (name, p, width(node, out)))
    if m.p.get("blend_mode", "").endswith("MASKED"):
        check("MaterialProperty.MP_OPACITY_MASK" in m.outs_, name + " ohne Maske")
    if m.p.get("blend_mode", "").endswith("TRANSLUCENT"):
        check("MaterialProperty.MP_OPACITY" in m.outs_, name + " ohne Deckkraft")
    for node in m.nodes:
        if type(node).__name__ in ("MaterialExpressionScalarParameter", "MaterialExpressionVectorParameter"):
            used.add(node.p["parameter_name"])
        ins = F.MaterialEditingLibrary.names(node)[1]
        check(set(ins) == set(node.links), "%s: %s hat offene Eingaenge %s" % (name, node.get_name(), set(ins) - set(node.links)))
        if not isinstance(node, F.U.MaterialExpressionCustom):
            continue
        code = node.p["code"]
        for i in ins:
            check(re.search(r"\b%s\b" % i, code), "%s: Eingang %s bleibt ungenutzt" % (name, i))
        for i in set(re.findall(r"\bIn[A-Z]\w*", code)) - set(ins):
            check(False, "%s: %s ist kein Eingang" % (name, i))
        params = ", ".join(["%s %s" % (width(*node.links[i]), i) for i in ins] + ["out %s %s" % (TYPES[o.p["output_type"].split(".")[1]], o.p["output_name"]) for o in node.p.get("additional_outputs", [])])
        vert = node.p["description"].endswith("Wind")
        defs = "".join("#define %s %s\n" % (d.p["define_name"], d.p["define_value"]) for d in node.p.get("additional_defines", []))
        src = "static const float4 q = float4(0.1, 0.2, 0.3, 0.4);\n"
        args, glob = [], ""
        for k, i in enumerate(ins):
            glob += "%s u%d;\n" % (width(*node.links[i]), k)
            args.append("u%d" % k if vert else "u%d + pos.x * 0.001" % k)
        outs = [o.p["output_name"] for o in node.p.get("additional_outputs", [])]
        decl = "".join("%s r%s = (%s)0; " % (TYPES[o.p["output_type"].split(".")[1]], o.p["output_name"], TYPES[o.p["output_type"].split(".")[1]]) for o in node.p.get("additional_outputs", []))
        total = " + ".join(["r"] + [{"float": "float3(r%s, 0, 0)", "float3": "r%s"}[TYPES[o.p["output_type"].split(".")[1]]] % o.p["output_name"] for o in node.p.get("additional_outputs", [])])
        pre = open(os.path.join(HERE, "unreal_shader.hlsl"), encoding="utf8").read()
        hl = pre + defs + '#include "%s"\n' % node.p["include_file_paths"][0].replace("/Aetheria/", "") + "float3 CustomExpression0(FMaterialPixelParameters Parameters, %s) { %s }\n%s" % (params, code, glob)
        hl += "%s main(float4 pos : %s) : %s { FMaterialPixelParameters Parameters; Parameters.SvPosition = pos; %sfloat3 r = CustomExpression0(Parameters, %s); return float4(%s, 1); }\n" % ("float4", "POSITION" if vert else "SV_Position", "SV_Position" if vert else "SV_Target", decl, ", ".join(args + ["r" + o for o in outs]), total)
        jobs.append((name + (" Wind" if vert else " Schatten" if node.p["description"].endswith("schatten") else ""), "vert" if vert else "frag", hl))

setp = set(re.findall(r'kParam\w+\s*=\s*TEXT\("(\w+)"\)', cpp)) | set(re.findall(r'(?:Scalar|Vector)\(TEXT\("(\w+)"\)', cpp))
check(setp == used, "Parameter: C++ setzt %s, Materialien lesen %s" % (sorted(setp), sorted(used)))

# Farbkurve: Unreal und Vorschau rechnen mit derselben Funktion, Unreals Filmkurve ist ersetzt
check(F.ASSETS[A.FOLDER + "/M_Grade"].p.get("blendable_location", "").endswith("REPLACING_TONEMAPPER"), "Grade ersetzt die Filmkurve nicht")
check("AeFinal(" in open(os.path.join(ROOT, "Tools", "Preview", "viewer.js"), encoding="utf-8").read(), "Vorschau rechnet mit eigener Farbkurve")

# Zufall je Zelle muss in jeder Umformung exakt bleiben, sonst reissen in Unreal alle Muster an den Zellgrenzen
common = open(os.path.join(ROOT, "Shaders", "AetherCommon.ush"), encoding="utf-8").read()
for name in ("AeMix", "AeHash", "AeHash3"):
    body = re.search(r"float %s\([^)]*\) \{(.*)\}" % name, common)
    check(body and "uint" in body.group(0) and "frac" not in body.group(1) and "dot" not in body.group(1), "%s rechnet nicht mit ganzen Zahlen" % name)

tool = shutil.which("glslangValidator")
if tool:
    tmp = tempfile.mkdtemp()
    for f in ("AetherCommon", "AetherSurface", "AetherPost", "AetherUnreal"):
        t = open(os.path.join(ROOT, "Shaders", f + ".ush"), encoding="utf8").read()
        open(os.path.join(tmp, f + ".ush"), "w").write(t.replace("/Aetheria/", ""))
    def run(j):
        f = os.path.join(tmp, j[0].replace(" ", "_") + "." + j[1] + ".hlsl")
        open(f, "w").write(j[2])
        r = subprocess.run([tool, "-D", "-V", "-S", j[1], "-e", "main", "-l", "--target-env", "vulkan1.2", "-I" + tmp, "-o", f + ".spv", f], capture_output=True, text=True)
        return j[0], r.returncode, [l for l in r.stdout.splitlines() if "ERROR" in l][:3]
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        for name, rc, err in ex.map(run, jobs):
            check(rc == 0, "HLSL %s: %s" % (name, err))
    shutil.rmtree(tmp)
print("%d Materialien, %d Shader %s" % (len(A.MATERIALS), len(jobs), "mit glslang als HLSL uebersetzt" if tool else "NICHT uebersetzt (glslangValidator fehlt)"))
for b in bad:
    print("FEHLER", b)
sys.exit(1 if bad else 0)
