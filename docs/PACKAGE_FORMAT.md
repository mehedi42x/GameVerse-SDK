# Package format (.gvpkg, formatVersion 2)

Binary, versioned, hash-verified, deterministic: identical inputs produce
byte-identical output (payloads sorted by path, stable-sorted JSON keys, no
timestamps anywhere). All integers little-endian.

Builder/verifier: `tools/gvpack.py` (stdlib-only Python 3).
C++ structural reader: `include/gv/gvpkg.hpp` (`gv::gvpkg::parse`, zero-copy,
bounds-checked; the caller then verifies SHA-256 with platform crypto).

## Layout

```
Header (64 bytes)
  0   8s  magic "GVPKG\0\0\0"
  8   u16 formatVersion = 2
  10  u16 headerSize = 64
  12  u32 flags (bit0: signature section present, bit1: declarations)
  16  u32 sectionCount (1..16)
  20  u32 reserved = 0
  24  u64 totalSize (whole file, trailer included)
  32  u64 sectionTableOffset (= 64)
  40  u64 trailerOffset
  48  16B reserved = 0
Section table (sectionCount * 56 bytes)
  u32 type, u32 reserved, u64 offset, u64 length, 32B SHA-256(payload)
Section payloads, each 8-byte aligned, zero padded between sections
  1 manifest      JSON, stable-sorted keys (fields below)
  2 declarations  JSON: capabilities/runtime/systems/interactions/rules/
                  characterSystem/logic/scene summary, extracted so a host
                  can negotiate capabilities without parsing the scene
  3 index         JSON: {"assets":[{path,kind,mime,offset,size,sha256}]}
                  offset is relative to the assets section start
  4 assets        raw file bytes concatenated (scene JSON verbatim,
                  textures/models/audio with no base64 overhead)
  5 signature     optional, reserved: detached signature over the
                  whole-file SHA-256. Absent in v2.0; the backend's
                  published contentHash/signature remains the authenticity
                  gate until this section is used. Readers (gvpack,
                  C++ `gv/gvpkg.hpp`, TS `native.ts`) reject any v2.0
                  package claiming it (flags bit0 or a type-5 section)
                  and any unknown section type — fail closed, never
                  "verified" with an unchecked signature.
Trailer (40 bytes)
  32B SHA-256 of every preceding byte, then 8s "GVPKGEND"
```

Asset kinds by extension: `scene` (json / entry scene), `texture`
(png/jpg/jpeg/webp), `model` (glb/gltf), `audio` (mp3/ogg/wav), `script`
(js), `data` (txt/md).

## Manifest fields (section 1)

`format: "gameverse-package"`, `formatVersion: 2`, `gameId`, `title`,
`version` (x.y.z), `category`, `entryScene`, `maxPlayers` (developer-chosen
lobby size, 1–50), `sceneFormat`, `sceneVersion`,
`engine: {compatibility, minNativeRuntime, renderers}`, `permissions`,
`assets` (sorted paths), `source: {kind: "scene-json",
legacyManifestSha256}`, and `legacy` (the developer's `manifest.json`
verbatim, for lossless migration).

Developer `manifest.json` input fields: `id` (or `gameId`), `title`,
`version`, `category`, `entryScene`, `maxPlayers`, `sceneFormat`,
`engineCompatibility`, `capabilities`, `permissions`,
`logic: {language, source, sdkVersion, abiVersion}`, `rules`, `systems`.

## Rules enforced by the builder (invalid ⇒ never serialized)

- Entry scene present and a JSON object; version is x.y.z.
- `maxPlayers` integer 1–50; capabilities only from the ABI v1 list
  (see `API_REFERENCE.md`).
- ≤ 500 files, ≤ 100 MiB total, ≤ 25 MiB per file, container ≤ 128 MiB.
- Paths: relative, forward slashes, ≤ 256 chars, no empty/`.`/`..`
  segments, no case-colliding duplicates, allowed extensions only
  (json, js, png, jpg, jpeg, webp, glb, gltf, mp3, ogg, wav, txt, md).
- Protected platform paths are rejected (`character/`, `characters/`,
  `engine/`, `protected/`, `boy.glb`, `girl.glb`, `character-controller`,
  `animation-library`): packages can never carry character/movement/
  animation or engine replacements.
- Project scaffolding (`CMakeLists.txt`, root `README.md`, `manifest.json`
  itself, `*.gvpkg`, hidden/build dirs) is not packaged.
- Developer logic sources (.cpp/.hpp/.h/…) are **declared, not embedded**:
  native code never ships inside a downloadable package.

## Integrity model

Per-asset SHA-256 + per-section SHA-256 + trailer SHA-256 detect
corruption/tampering of any byte; verification fails closed. Authenticity
comes from the server-published contentHash/signature checked before
install — a self-hash alone never proves who produced a package.
