#!/usr/bin/env python3
"""Kleiner Ersatz fuer das Unreal Header Tool: schreibt *.generated.h fuer Source/Aetheria und leitet jeden
Unreal-Include auf den Nachbau um. Aufruf: uht.py <ausgabeordner>"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = sys.argv[1]
bad = []


def write(path, text):
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    if not os.path.exists(path) or open(path, encoding="utf8").read() != text:
        open(path, "w", encoding="utf8").write(text)


own = {f for d in ("Public", "Private") for f in os.listdir(os.path.join(ROOT, "Source", "Aetheria", d))}
for d in ("Public", "Private"):
    for f in sorted(os.listdir(os.path.join(ROOT, "Source", "Aetheria", d))):
        text = open(os.path.join(ROOT, "Source", "Aetheria", d, f), encoding="utf8").read()
        incs = re.findall(r'#include "([^"]+)"', text)
        for i in incs:
            if i not in own and not i.startswith("Aether/") and not i.endswith(".generated.h"):
                write(os.path.join(OUT, i), '#pragma once\n#include "Unreal.h"\n')
        if not f.endswith(".h") or "GENERATED_BODY" not in text:
            continue
        if incs[-1] != f[:-2] + ".generated.h":
            bad.append("%s: generated.h muss der letzte Include sein" % f)
        fid = "FID_" + f[:-2]
        o = ["#pragma once", "#undef CURRENT_FILE_ID", "#define CURRENT_FILE_ID " + fid]
        tail = []
        lines = text.split("\n")
        cls = base = None
        body = []
        for n, line in enumerate(lines, 1):
            m = re.match(r"class (?:AETHERIA_API )?([UA]\w+) : public (\w+)", line)
            if m:
                cls, base = m.groups()
                if "UCLASS" not in lines[n - 2]:
                    bad.append("%s: %s ohne UCLASS" % (f, cls))
            if "GENERATED_BODY()" in line:
                rest = "\n".join(lines[n:])
                rest = rest[:rest.index("\n};")]
                decl, defs = [], []
                for spec, name, args in re.findall(r"UFUNCTION\(((?:Server|Client)[^)]*)\) void (\w+)\(([^)]*)\);", rest):
                    pt = re.sub(r"\b\w+$", "", args).strip()
                    decl.append("virtual void %s_Implementation(%s);" % (name, args))
                    arg = args.split()[-1]
                    defs.append("inline void %s::%s(%s) { if (%s.Num() > 2048) { fprintf(stderr, \"RPC zu gross\\n\"); abort(); } shim::post(%s, this, [Bytes](APlayerController* c) { static_cast<%s*>(c)->%s_Implementation(Bytes); }); }" % (cls, name, args, arg, "true" if "Reliable" in spec else "false", cls, name))
                    if "Reliable" not in spec and "Unreliable" not in spec:
                        bad.append("%s: %s ohne Zustellart" % (f, name))
                for sp in re.findall(r"UPROPERTY\(\)\s*([^;=]*?)\s\w+;", rest):
                    if "*" in sp:
                        bad.append("%s: UPROPERTY mit rohem Zeiger: %s" % (f, sp))
                # wie bei Epic: danach gilt private, solange die Klasse nichts anderes sagt
                o.append("#define %s_%d public: using Super = %s; using ThisClass = %s; static UClass* StaticClass(); %s private:" % (fid, n, base, cls, " ".join(decl)))
                make = "[]() -> UObject* { return %s; }" % ("NewObject<%s>(nullptr)" % cls)
                tail.append("inline UClass* %s::StaticClass() { static UClass c{\"%s\", %s}; return &c; }" % (cls, cls, make) + "\n" + "\n".join(defs))
        write(os.path.join(OUT, f[:-2] + ".generated.h"), "\n".join(o) + "\n")
        write(os.path.join(OUT, f[:-2] + ".gen.cpp"), '#include "%s"\n%s\n' % (f, "\n".join(tail).replace("inline ", "")))
for i in re.findall(r'#include "([^"]+)"', open(os.path.join(ROOT, "Source", "AetheriaCore", "Private", "AetheriaCoreModule.cpp"), encoding="utf8").read()):
    write(os.path.join(OUT, i), '#pragma once\n#include "Unreal.h"\n')
for b in bad:
    print("FEHLER", b)
sys.exit(1 if bad else 0)
