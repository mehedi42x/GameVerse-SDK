# Getting started

## 1. Scaffold a game

```sh
python3 tools/new_project.py ~/my-game --title "My Game" --max-players 20
# or: --template minimal   (scene only, no C++ logic)
```

`maxPlayers` is your lobby size, 1–50, chosen by you — never hardcoded by
the platform.

## 2. Declare what your game uses

In `manifest.json`: `id`, `title`, `version`, `maxPlayers`, and the
`capabilities` your logic calls (list in `API_REFERENCE.md`). Undeclared
capabilities are denied by the host, so declare exactly what you use.

## 3. Write logic (C++ template)

`main.cpp` implements the lifecycle (`gv_on_start`, `gv_on_update`,
`gv_on_collect`, `gv_on_touch`) and calls `gv::sdk::*` host imports.
There is no filesystem/network/process access; protected platform systems
(default character, movement, animation, controls) are engine-side and
cannot be replaced. External model/texture/sound assets are allowed;
logic stays in the declared source and is compiled by the platform's
restricted sandbox pipeline — native code never ships in the package.

Local check against the headers:

```sh
cmake -S ~/my-game -B ~/my-game/build -DGV_SDK_DIR=$PWD
cmake --build ~/my-game/build
```

## 4. Build and verify the package

```sh
python3 tools/gvpack.py build ~/my-game --out my-game.gvpkg
python3 tools/gvpack.py verify my-game.gvpkg
python3 tools/gvpack.py inspect my-game.gvpkg
```

The builder validates paths, protected platform paths, file types,
limits, lobby size, and capabilities, then round-trips its own output.
Format details: `PACKAGE_FORMAT.md`.

## 5. Publish

Publishing happens through Studio / the developer portal (developer
account → publish). This SDK produces a verified `.gvpkg`; it does not
upload anything.

## Using the SDK from CMake

```cmake
find_package(GameVerseSDK 0.1 REQUIRED)
target_link_libraries(my_logic gv::sdk)              # developer API
# optional: gv::sdk::validation, gv::sdk::package, gv::sdk::version
```

or as a submodule: `add_subdirectory(GameVerse-SDK)`.
