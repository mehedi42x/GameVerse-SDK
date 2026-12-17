# Compatibility

Four version axes, deliberately separate. `modules.json` is the machine
source of truth; `tools/check_modules.py` enforces that the headers agree.

| Axis | Current | Where declared | Rule |
|---|---|---|---|
| SDK release (umbrella SemVer) | 0.1.0 | `GV_SDK_VERSION`, CMake project version | `find_package(GameVerseSDK 0.1)`; SameMajorVersion |
| Module versions | each 0.1.0 | `modules.json`, CMake `GV_MODULE_VERSION` | Bump/tag per module (`<module>/v<x.y.z>`), see VERSIONING.md |
| Host-import ABI | v1 | `gv::sdk::kAbiVersion` | Package logic declares `abiVersion`; host must support it exactly. New imports = new capability bits, never reuse a bit |
| Package format | v2 | `.gvpkg` header `formatVersion` | Readers sniff the `GVPKG\0\0\0` magic; v1 (JSON container) readers reject v2 by formatVersion, v2 readers reject v1 by magic — nothing breaks silently |
| Engine/runtime minimum | 0.1.0 | manifest `engine.minNativeRuntime` + `engine.compatibility` | Host refuses a package needing a newer engine than it provides (fail closed, clear error) |

## What a package declares

```json
{
  "engineCompatibility": ">=0.1.0",
  "logic": { "language": "cpp20", "source": "main.cpp",
             "sdkVersion": "0.1.0", "abiVersion": 1 },
  "capabilities": ["message", "score"]
}
```

The builder copies these into the package manifest/declarations. A host
checks, before install/launch: package format supported → trailer/section/
asset hashes → `minNativeRuntime` ≤ host engine → `abiVersion` supported →
declared capability mask has no unknown bits. Any failure refuses the
package; there is no partial-trust mode.

## Evolution rules

- Adding a host import: new capability bit + new exact name in
  `kHostFunctions` + API reference row + minor version bump of
  `sdk-headers` and `sdk-validation`. Old packages keep working.
- Changing/removing an import, a capability bit, a section type, or a
  manifest field meaning: major bump of the affected module (and a new
  ABI/format version where the wire changes).
- Reserved space that must stay zero until defined: header reserved
  fields, section-entry reserved u32, signature section (type 5).
- The C++ reader (`gv/gvpkg.hpp`), the Python builder (`tools/gvpack.py`),
  and the platform builder must stay byte-compatible; the reader test
  parses a builder-produced package as the cross-language proof.

## Toolchain

- C++ headers: C++20, header-only, no dependencies (standard library only).
- Package builder: Python 3.9+ standard library only.
- Templates/examples build with CMake ≥ 3.20 or any C++20 compiler.
