# Versioning — every module separate

Each module has its **own semantic version** and its **own git tag**, so
one module can update without forcing the others.

- Manifest: `modules.json` (name, version, path, CMake target, deps),
  plus the umbrella `sdkVersion`, `abiVersion`, `packageFormatVersion`,
  and `minEngineVersion`.
- CMake: each C++ module is an independent header-only target
  (`gv::sdk`, `gv::sdk::version`, `gv::sdk::validation`,
  `gv::sdk::package`) carrying `GV_MODULE_NAME` / `GV_MODULE_VERSION`
  properties. Consumers link only what they need.
- Tag convention: `<module>/v<version>`
  - `sdk-headers/v0.1.0`, `sdk-validation/v0.2.0`,
    `package-builder/v0.1.1`, `templates/v0.3.0`, …
  - Whole-SDK release tag: `v<sdkVersion>` (e.g. `v0.1.0`).
- SemVer per module: breaking API/ABI/format change = major, new
  capability/module = minor, fix = patch. A module may only depend on
  modules listed in `modules.json`; dependency cycles are forbidden.
- Bump procedure: change the version in `modules.json` **and** the
  module's CMake declaration (C++ modules) together, add a `CHANGELOG.md`
  entry under that module, run `python3 tools/check_modules.py`, tag
  `<module>/v<new-version>` after merge.
- ABI and package-format versions are wire contracts, not SemVer: they
  only move when the wire changes, under the rules in
  `docs/COMPATIBILITY.md`.
