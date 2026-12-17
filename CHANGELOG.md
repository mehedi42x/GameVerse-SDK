# Changelog

Per-module entries; tag `<module>/v<version>` (see docs/VERSIONING.md).

## Unreleased

## v0.1.0 — 2026-12-17 (initial extraction)
- sdk-headers/v0.1.0 — C++20 developer API, ABI v1: 35 capability-gated
  host imports + `gv_on_start/update/collect/touch` lifecycle.
- sdk-version/v0.1.0 — umbrella SemVer + ABI/package-format/min-engine
  compatibility constants.
- sdk-validation/v0.1.0 — exact-name host-function table, deny-by-default
  authorization, bounded/typed argument validation.
- package-format/v0.1.0 — `.gvpkg` formatVersion 2 reader
  (`gv/gvpkg.hpp`), zero-copy and bounds-checked.
- package-builder/v0.1.0 — `tools/gvpack.py` build/verify/inspect,
  deterministic and byte-compatible with the platform builder.
- templates/v0.1.0 — `cpp-game` and `minimal` scaffolds +
  `tools/new_project.py`.
- examples/v0.1.0 — quest/inventory, checkpoint/timer, interaction
  examples with a reference host stub.
- docs/v0.1.0 — getting started, API reference, package format,
  compatibility, versioning.
- Extracted from the GameVerse platform/engine repos; no game concepts,
  content, or backend code included.
