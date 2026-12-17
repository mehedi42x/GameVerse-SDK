// SDK validation gate tests: deny-by-default capability authorization,
// exact host-function names, bounded arguments, version consistency.
#include <cassert>
#include <cstring>
#include <iostream>

#include "gv/sdk_validation.hpp"
#include "gv/sdk_version.hpp"

using namespace gv::sdk;

int main() {
  // Version constants agree across headers (check_modules.py enforces the
  // same against modules.json).
  assert(kAbiVersion == kSupportedAbiVersion);
  assert(kPackageFormatVersion == 2);
  assert(std::strcmp(GV_SDK_VERSION, "0.1.0") == 0);

  // Capability masks: all-bits valid, forged/future bit rejected.
  assert(validCapabilityMask(kAllCapabilities));
  assert(validCapabilityMask(0));
  assert(!validCapabilityMask(kAllCapabilities | (1u << 31)));
  assert(hasCapability(bits(Capability::Score), Capability::Score));
  assert(!hasCapability(bits(Capability::Score), Capability::Economy));

  // Every table entry is authorizable with exactly its own capability,
  // and denied without it.
  assert(kHostFunctionCount == 35);
  for (const auto& f : kHostFunctions) {
    (void)f;  // asserts below are compiled out under NDEBUG
    assert(authorizeCall(bits(f.capability), f.name));
    assert(!authorizeCall(0, f.name));
    assert(requiredCapabilityFor(f.name) == bits(f.capability));
  }
  // Exact names only: prefix lookalikes are sandbox escapes, denied even
  // with every capability declared.
  for (const char* evil : {"economy_mint_gvcoin", "npc_admin",
                           "save_wipe_all", "message2", "", "MESSAGE"}) {
    (void)evil;
    assert(findHostFunction(evil) == nullptr);
    assert(!authorizeCall(kAllCapabilities, evil));
  }

  // Argument limits.
  assert(validText("hello"));
  assert(!validText(""));
  assert(!validText(std::string(kMaxTextBytes + 1, 'a')));
  assert(!validText("bad\x01text"));
  assert(validUtf8("caf\xc3\xa9"));        // é
  assert(!validUtf8("\xc0\x80"));          // overlong NUL
  assert(!validUtf8("\xed\xa0\x80"));      // surrogate
  assert(validId("quest-1_a.b"));
  assert(!validId("../etc/passwd"));
  assert(!validId("a/b"));
  assert(!validId(".hidden"));
  assert(validScoreDelta(kMaxScoreDelta) && !validScoreDelta(kMaxScoreDelta + 1));
  assert(validHealDamage(0) && !validHealDamage(-1));
  assert(validInventoryDelta(1) && !validInventoryDelta(0));
  assert(validEconomyAmount(1) && !validEconomyAmount(0) &&
         !validEconomyAmount(-100));  // negative spend would be a mint
  assert(validRandomBound(1) && !validRandomBound(0));
  assert(validObjectId(1) && !validObjectId(kInvalidObject));
  assert(validVec3({0, 0, 0}));
  assert(!validVec3({kMaxSdkCoord + 1, 0, 0}));
  assert(saturatingAddScore(kMaxScore, kMaxScoreDelta) == kMaxScore);
  assert(saturatingAddScore(-kMaxScore, -kMaxScoreDelta) == -kMaxScore);

  std::cout << "sdk_validation_test OK (" << kHostFunctionCount
            << " host functions)\n";
  return 0;
}
