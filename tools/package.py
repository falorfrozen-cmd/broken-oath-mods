"""Builds the two release archives in ModSource\dist:
  BrokenOathModLoader-1.0.0.zip  (dwmapi.dll, example plugin, docs, SDK)
  BrokenOathPlus-0.6.0.zip       (Mods\BrokenOathPlus)
Both are rooted at BrokenOath\ so they extract into the game folder "Broken Oath Playtest"."""
import hashlib
import os
import zipfile

SRC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIST = os.path.join(SRC, "dist")
W64 = "BrokenOath/Binaries/Win64/"
LOADER_VERSION = "1.0.0"
PLUS_VERSION = "0.6.0"

notices = open(os.path.join(SRC, "THIRD_PARTY_NOTICES.txt"), encoding="utf-8").read()


def notices_for(dll):
    return notices.replace("compiled into dwmapi.dll and BrokenOathPlus.dll", "compiled into " + dll)


LOADER = [
    (W64 + "dwmapi.dll", "build/dwmapi.dll"),
    (W64 + "Mods/ExamplePlugin/mod.json", "examples/ExamplePlugin/mod.json"),
    (W64 + "Mods/ExamplePlugin/ExamplePlugin.dll", "build/plugin/ExamplePlugin.dll"),
    (W64 + "BrokenOathModLoader/README.md", "release/loader/README.md"),
    (W64 + "BrokenOathModLoader/README_TR.md", "release/loader/README_TR.md"),
    (W64 + "BrokenOathModLoader/docs/MODDING.md", "docs/MODDING.md"),
    (W64 + "BrokenOathModLoader/sdk/dml_plugin.h", "sdk/dml_plugin.h"),
    (W64 + "BrokenOathModLoader/sdk/example/ExamplePlugin.c", "sdk/example/ExamplePlugin.c"),
    (W64 + "BrokenOathModLoader/sdk/example/ExamplePlugin.rc", "sdk/example/ExamplePlugin.rc"),
    (W64 + "BrokenOathModLoader/LICENSE.txt", "LICENSE"),
    (W64 + "BrokenOathModLoader/THIRD_PARTY_NOTICES.txt", ("text", notices_for("dwmapi.dll"))),
]
PLUS = [
    (W64 + "Mods/BrokenOathPlus/mod.json", "plus/mod.json"),
    (W64 + "Mods/BrokenOathPlus/BrokenOathPlus.dll", "build/plus/BrokenOathPlus.dll"),
    (W64 + "Mods/BrokenOathPlus/README.md", "release/plus/README.md"),
    (W64 + "Mods/BrokenOathPlus/README_TR.md", "release/plus/README_TR.md"),
    (W64 + "Mods/BrokenOathPlus/LICENSE.txt", "LICENSE"),
    (W64 + "Mods/BrokenOathPlus/THIRD_PARTY_NOTICES.txt", ("text", notices_for("BrokenOathPlus.dll"))),
]


def build(name, entries):
    os.makedirs(DIST, exist_ok=True)
    path = os.path.join(DIST, name)
    flat = os.path.join(DIST, os.path.splitext(name)[0])  # loose copies for per-file scans
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for arc, src in entries:
            data = src[1].encode("utf-8") if isinstance(src, tuple) else open(os.path.join(SRC, src), "rb").read()
            z.writestr(arc, data)
            out = os.path.join(flat, arc.replace(W64, ""))
            os.makedirs(os.path.dirname(out), exist_ok=True)
            open(out, "wb").write(data)
            print("  %-60s %8d  %s" % (arc.replace(W64, ""), len(data), hashlib.sha256(data).hexdigest()[:16]))
    print(name, os.path.getsize(path), "bytes")


build("BrokenOathModLoader-%s.zip" % LOADER_VERSION, LOADER)
build("BrokenOathPlus-%s.zip" % PLUS_VERSION, PLUS)
