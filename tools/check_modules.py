#!/usr/bin/env python3
"""Enforce the modular versioning contract (docs/VERSIONING.md):

- every module in modules.json has a SemVer version and existing deps/path
- CMake GV_MODULE_VERSION values match modules.json for C++ modules
- include/gv/sdk_version.hpp matches sdkVersion / abiVersion /
  packageFormatVersion / minEngineVersion in modules.json
- gv/sdk.hpp kAbiVersion matches abiVersion; gv/gvpkg.hpp kFormatVersion
  matches packageFormatVersion

Repo-specific superset of the canonical generic checker in
GameVerse-Tools/tools/check_modules.py (CMake/header checks are
SDK-only); keep the shared rules in sync with the canonical copy.
"""
import json
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent
manifest = json.loads((root / "modules.json").read_text())
mods = {m["name"]: m for m in manifest["modules"]}
errors = []

for m in manifest["modules"]:
    if not re.fullmatch(r"\d+\.\d+\.\d+", m["version"]):
        errors.append(f"{m['name']}: bad semver {m['version']}")
    for d in m["dependsOn"]:
        if d not in mods:
            errors.append(f"{m['name']}: unknown dependency {d}")
    if not (root / m["path"]).exists():
        errors.append(f"{m['name']}: path {m['path']} does not exist")

cmake = (root / "CMakeLists.txt").read_text()
declared = dict(re.findall(
    r"gv_sdk_module\(\w+ \w+ ([\w-]+) (\d+\.\d+\.\d+)\)", cmake))
for name, ver in declared.items():
    if name not in mods:
        errors.append(f"{name}: in CMake but not modules.json")
    elif mods[name]["version"] != ver:
        errors.append(f"{name}: CMake {ver} != modules.json {mods[name]['version']}")
for name, m in mods.items():
    if m["target"] and m["target"].startswith("gv::sdk") and name not in declared:
        errors.append(f"{name}: in modules.json but no CMake target")

ver_hpp = (root / "include/gv/sdk_version.hpp").read_text()
for needle, what in [
    (f'#define GV_SDK_VERSION "{manifest["sdkVersion"]}"', "sdkVersion"),
    (f"kSupportedAbiVersion = {manifest['abiVersion']}", "abiVersion"),
    (f"kPackageFormatVersion = {manifest['packageFormatVersion']}",
     "packageFormatVersion"),
    (f'kMinEngineVersion = "{manifest["minEngineVersion"]}"',
     "minEngineVersion"),
]:
    if needle not in ver_hpp:
        errors.append(f"{what} != include/gv/sdk_version.hpp")

sdk_hpp = (root / "include/gv/sdk.hpp").read_text()
if f"kAbiVersion = {manifest['abiVersion']}" not in sdk_hpp:
    errors.append("abiVersion != gv/sdk.hpp kAbiVersion")
gvpkg_hpp = (root / "include/gv/gvpkg.hpp").read_text()
if f"kFormatVersion = {manifest['packageFormatVersion']}" not in gvpkg_hpp:
    errors.append("packageFormatVersion != gv/gvpkg.hpp kFormatVersion")

# Dependency cycles are forbidden.
visiting, done = set(), set()


def visit(name):
    if name in done:
        return
    if name in visiting:
        errors.append(f"dependency cycle at {name}")
        return
    visiting.add(name)
    for d in mods[name]["dependsOn"]:
        if d in mods:
            visit(d)
    visiting.discard(name)
    done.add(name)


for name in mods:
    visit(name)

print("\n".join(errors) if errors else
      f"modules OK: {len(mods)} modules, sdk {manifest['sdkVersion']}, "
      f"abi {manifest['abiVersion']}, package format "
      f"{manifest['packageFormatVersion']}, tags like "
      f"sdk-headers/v{mods['sdk-headers']['version']}")
sys.exit(1 if errors else 0)
