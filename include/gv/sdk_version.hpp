#pragma once
// GameVerse SDK version + compatibility constants. Each SDK module is
// versioned separately (modules.json); this header carries the umbrella
// SDK release version and the wire/ABI versions it speaks.
// SemVer: breaking API/ABI change = major, new capability = minor,
// fix = patch. See docs/COMPATIBILITY.md and docs/VERSIONING.md.
#define GV_SDK_VERSION_MAJOR 0
#define GV_SDK_VERSION_MINOR 1
#define GV_SDK_VERSION_PATCH 0
#define GV_SDK_VERSION "0.1.0"

namespace gv::sdk {
// Umbrella SDK release (SemVer above).
inline constexpr int kSdkVersionMajor = GV_SDK_VERSION_MAJOR;
inline constexpr int kSdkVersionMinor = GV_SDK_VERSION_MINOR;
inline constexpr int kSdkVersionPatch = GV_SDK_VERSION_PATCH;
// Host-import ABI spoken by gv/sdk.hpp (kAbiVersion there must match).
inline constexpr int kSupportedAbiVersion = 1;
// .gvpkg container format written by tools/gvpack.py / read by gv/gvpkg.hpp.
inline constexpr int kPackageFormatVersion = 2;
// Oldest engine/runtime this SDK targets; packages declare their own
// minimum in the manifest (engine.minNativeRuntime) and hosts refuse
// packages that need a newer engine than the host provides.
inline constexpr const char* kMinEngineVersion = "0.1.0";
}  // namespace gv::sdk
