# Makes release/SoulSwapper-<version>.zip: the built mod, the starter data and the notices. Nothing else goes in.
#   python tools/make_release.py [path to soulswapper.asi]     (default: release/<version>/soulswapper.asi)
# SPDX-License-Identifier: GPL-3.0-or-later
import os, re, sys, zipfile

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
version = re.search(r'SOULSWAPPER_VERSION "([^"]+)"', open(os.path.join(root, "src", "game.hpp"), encoding="utf-8").read()).group(1)
asi = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, "release", version, "soulswapper.asi")
out = os.path.join(root, "release", "SoulSwapper-%s.zip" % version)
files = [(asi, "soulswapper.asi")]
for name in sorted(os.listdir(root)):
    if name in ("README.md", "LICENSE") or (name.startswith("NOTICE") and name.endswith(".md")):
        files.append((os.path.join(root, name), name))
for folder, _, names in sorted(os.walk(os.path.join(root, "defaults"))):
    for name in sorted(names):
        path = os.path.join(folder, name)
        files.append((path, "soulswapper/" + os.path.relpath(path, os.path.join(root, "defaults")).replace("\\", "/")))
# Only starter data goes in: never anybody's saved characters, their own women, or what the mod keeps while it runs.
starter = re.compile(r"soulswapper/((bikinis|body|donor|eyes)\.txt|soulswapper\.ini|default_people/[0-9a-f]{16}-\d+\.txt)")
personal = [name for _, name in files if name.startswith("soulswapper/") and not starter.fullmatch(name)]
if personal:
    sys.exit("NOT MADE: this is not starter data, take it out of defaults: " + ", ".join(personal))
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for path, name in files:
        info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))  # no dates of the computer it was made on
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o644 << 16
        z.writestr(info, open(path, "rb").read())
print("%s: %d files, %d KB" % (out, len(files), os.path.getsize(out) // 1024))
