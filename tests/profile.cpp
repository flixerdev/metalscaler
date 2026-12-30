#include "metalscaler/profile.hpp"
using namespace metalscaler;
static_assert(odyssey.matches(0x3d5de43a, Role::temporal));
static_assert(odyssey.matches(0x563bf0e5, Role::temporal));
static_assert(odyssey.matches(0xfe20a993, Role::temporal));
static_assert(!odyssey.matches(0xb70c085c, Role::temporal));
static_assert(!odyssey.matches(0x1416ca7a, Role::temporal));
static_assert(odyssey.matches(0x1416ca7a, Role::sdr));
static_assert(odyssey.matches(0x7ca1d842, Role::hdr));
static_assert(odyssey.color == 85 && odyssey.motion == 86 && odyssey.depth == 87);
static_assert(odyssey.recognizes(0xfe20a993));
static_assert(odyssey.recognizes(0x1416ca7a));
static_assert(!odyssey.recognizes(0));
static_assert(includesStage(0xffffffffu, 0x80u));
static_assert(!includesStage(0x10u, 0x80u));
int main() {}
static_assert(metalscaler::odysseyInputs(0xfe20a993) == 0x3f);
static_assert(metalscaler::odysseyInputs(0x563bf0e5) == 0x7e);
static_assert(metalscaler::odysseyInputs(0x3d5de43a) == 0x39);
static_assert(metalscaler::odysseyInputs(0x1416ca7a) == 3);
static_assert(metalscaler::odysseyInputs(0x7ca1d842) == 11);
static_assert(!metalscaler::odysseyInputs(0));
