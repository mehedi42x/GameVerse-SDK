// .gvpkg v2 reader tests (gv/gvpkg.hpp, structural parse).
// With an argument, also parses a real package built by tools/gvpack.py:
//   gv_gvpkg_reader_test /tmp/my-game.gvpkg
// That is the cross-language layout proof between the Python builder and
// the C++ reader (hash verification itself is covered by gvpack verify).
#include <cassert>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "gv/gvpkg.hpp"

namespace {
std::vector<std::uint8_t> bytesOf(const std::string& s) {
  return {s.begin(), s.end()};
}

// Build a synthetic v2 container with the exact builder layout
// (hashes zeroed: the reader is structural, gvpack.py verify checks hashes).
std::vector<std::uint8_t> buildContainer() {
  const std::string scene = "{\"format\":\"3d\",\"objects\":[]}";
  const std::string manifest =
      "{\"entryScene\":\"scene.json\",\"formatVersion\":2,\"gameId\":\"demo\","
      "\"maxPlayers\":20,\"version\":\"1.0.0\"}";
  const std::string declarations = "{\"capabilities\":[\"score\"]}";
  const std::string index =
      "{\"assets\":[{\"kind\":\"scene\",\"mime\":\"application/json\","
      "\"offset\":0,\"path\":\"scene.json\",\"sha256\":\"" +
      std::string(64, '0') + "\",\"size\":" + std::to_string(scene.size()) +
      "}]}";
  const std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>>
      sections = {{1, bytesOf(manifest)},
                  {2, bytesOf(declarations)},
                  {3, bytesOf(index)},
                  {4, bytesOf(scene)}};
  auto align8 = [](std::size_t n) { return (n + 7) / 8 * 8; };
  std::size_t cursor =
      gv::gvpkg::kHeaderSize + sections.size() * gv::gvpkg::kSectionEntrySize;
  std::vector<std::size_t> offsets;
  for (const auto& s : sections) {
    cursor = align8(cursor);
    offsets.push_back(cursor);
    cursor += s.second.size();
  }
  const std::size_t trailer = align8(cursor);
  std::vector<std::uint8_t> out(trailer + gv::gvpkg::kTrailerSize, 0);
  std::memcpy(out.data(), gv::gvpkg::kMagic, 8);
  auto put16 = [&](std::size_t at, std::uint16_t v) {
    out[at] = static_cast<std::uint8_t>(v & 0xff);
    out[at + 1] = static_cast<std::uint8_t>(v >> 8);
  };
  auto put32 = [&](std::size_t at, std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      out[at + i] = static_cast<std::uint8_t>(v >> (i * 8));
  };
  auto put64 = [&](std::size_t at, std::uint64_t v) {
    for (int i = 0; i < 8; ++i)
      out[at + i] = static_cast<std::uint8_t>(v >> (i * 8));
  };
  put16(8, 2); put16(10, 64); put32(12, 2); put32(16, 4);
  put64(24, out.size()); put64(32, 64); put64(40, trailer);
  for (std::size_t i = 0; i < sections.size(); ++i) {
    const std::size_t at = 64 + i * gv::gvpkg::kSectionEntrySize;
    put32(at, sections[i].first);
    put64(at + 8, offsets[i]);
    put64(at + 16, sections[i].second.size());
    std::memcpy(out.data() + offsets[i], sections[i].second.data(),
                sections[i].second.size());
  }
  std::memcpy(out.data() + trailer + 32, gv::gvpkg::kTrailerMagic, 8);
  return out;
}

void expectRejected(std::vector<std::uint8_t> b, const char* what) {
  auto pkg = gv::gvpkg::parse(b);
  if (pkg.ok) {
    std::cerr << "FAIL: hostile container accepted: " << what << "\n";
    std::exit(1);
  }
}
}  // namespace

int main(int argc, char** argv) {
  const auto good = buildContainer();
  assert(gv::gvpkg::isNativePackage(good));
  auto pkg = gv::gvpkg::parse(good);
  assert(pkg.ok);
  assert(pkg.sections.size() == 4);
  assert(pkg.assets.size() == 1 && pkg.assets[0].path == "scene.json");
  assert(pkg.manifestJson().find("\"gameId\":\"demo\"") !=
         std::string_view::npos);
  assert(pkg.declarationsJson().find("score") != std::string_view::npos);
  assert(pkg.assetBytes(pkg.assets[0]).size() == pkg.assets[0].size);

  // Hostile / corrupted containers fail closed, never UB.
  expectRejected({}, "empty");
  expectRejected(bytesOf("{\"formatVersion\":1}"), "v1 json");
  { auto b = good; b[0] = 'X'; expectRejected(b, "bad magic"); }
  { auto b = good; b.resize(b.size() - 10); expectRejected(b, "truncated"); }
  { auto b = good; b[8] = 3; expectRejected(b, "formatVersion 3"); }
  { auto b = good; b[b.size() - 1] = 'X'; expectRejected(b, "trailer magic"); }
  { auto b = good; b[16] = 99; expectRejected(b, "section count"); }
  // Signature section is reserved/unverified in v2.0: claiming one
  // (flags bit0) or carrying a type-5 section fails closed.
  { auto b = good; b[12] |= 0b01; expectRejected(b, "signature flag"); }
  { auto b = good; b[64 + 56] = 5; expectRejected(b, "signature section"); }
  { auto b = good; b[64 + 56] = 99; expectRejected(b, "unknown section"); }

  if (argc > 1) {
    std::ifstream in(argv[1], std::ios::binary);
    assert(in && "cannot open package argument");
    std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)),
                                   std::istreambuf_iterator<char>());
    auto real = gv::gvpkg::parse(data);
    if (!real.ok) {
      std::cerr << "FAIL: builder package rejected: " << real.error << "\n";
      return 1;
    }
    std::cout << "builder package OK: " << data.size() << " bytes, "
              << real.assets.size() << " assets, manifest "
              << real.manifestJson().substr(0, 80) << "...\n";
  }
  std::cout << "gvpkg_reader_test OK\n";
  return 0;
}
