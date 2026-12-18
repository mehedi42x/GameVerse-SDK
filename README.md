# GameVerse SDK

Standalone developer SDK for building GameVerse games: C++20 API headers,
capability validation, project templates, examples, and the `.gvpkg`
package builder/verifier. The SDK knows **nothing about any game**: no
genre, no rules, no content. A game is a package carrying its own scene,
assets, declarations, and logic; the engine only loads, sandboxes,
renders, simulates, and executes what the package declares.

Protected platform systems (default character, movement, animation, all
control buttons, engine internals) are not part of this SDK and cannot be
replaced by developer code or package contents.


> **Source of truth (cutover done):** the split `GameVerse-*` repos are
> the source for their areas; deploy sources were repointed to them
> (verified 2026-12-17). The main `Gameverse` repo holds only
> docs/games/packages/scripts (pre-split tree at tag `monorepo-final`)
> and is not the live runtime or shipping source. Local edits in this
> checkout are not uploaded or deployed until the owner approves a
> publish; production deployment always needs that explicit approval.

## Modules (use only what you need)

Each module is versioned separately (SemVer + `<module>/v<version>` tag;
`modules.json`, `docs/VERSIONING.md`).

| Module | Path | CMake target / tool | What it does |
|---|---|---|---|
| sdk-headers | `include/gv/sdk.hpp` | `gv::sdk` | Developer C++20 API, ABI v1 host imports + lifecycle |
| sdk-version | `include/gv/sdk_version.hpp` | `gv::sdk::version` | SDK/ABI/package-format/engine compatibility constants |
| sdk-validation | `include/gv/sdk_validation.hpp` | `gv::sdk::validation` | Deny-by-default capability gate + argument bounds |
| package-format | `include/gv/gvpkg.hpp` | `gv::sdk::package` | `.gvpkg` v2 structural reader (zero-copy, bounds-checked) |
| package-builder | `tools/gvpack.py` | CLI | Build/verify/inspect `.gvpkg` (Python 3 stdlib only) |
| templates | `templates/` | `tools/new_project.py` | `cpp-game` and `minimal` project scaffolds |
| examples | `examples/` | CMake examples | Generic logic examples + reference host stub |
| docs | `docs/` | — | Getting started, API reference, package format, compatibility |

## Quick start

```sh
python3 tools/new_project.py ~/my-game --title "My Game" --max-players 20
python3 tools/gvpack.py build ~/my-game --out my-game.gvpkg
python3 tools/gvpack.py verify my-game.gvpkg
```

Publishing is through Studio / the developer portal; this SDK only
produces a verified package. See `docs/GETTING_STARTED.md`.

## Build and test the SDK itself

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
python3 tools/check_modules.py
```

## Use from another project

```cmake
find_package(GameVerseSDK 0.1 REQUIRED)
target_link_libraries(my_logic gv::sdk)
```

or as a submodule: `add_subdirectory(GameVerse-SDK)`. Module switches:
`GV_SDK_HEADERS`, `GV_SDK_VALIDATION`, `GV_SDK_PACKAGE`,
`GV_SDK_EXAMPLES`, `GV_SDK_TESTS`.

## Versioning and compatibility

Umbrella SDK **0.1.0**, host-import ABI **v1**, package format **v2**,
minimum engine **0.1.0**. Rules and evolution policy:
`docs/COMPATIBILITY.md`, `docs/VERSIONING.md`, `CHANGELOG.md`.

## Status / honest limits

Extracted from the GameVerse platform/engine code (2026-12-17) into a
standalone repo; cutover is done and this split repo is the SDK source
(see banner above); headers and package layout are byte-compatible with the
platform builder/reader. Developer C++ currently runs through the
platform's restricted sandbox pipeline (safe subset); full C++20 to
restricted WASM is the target. The package signature section is reserved
and unused in format v2.0 — authenticity comes from the server-published
content hash/signature. Proprietary: see `LICENSE` (all rights reserved; changing the
terms is the owner's decision).
