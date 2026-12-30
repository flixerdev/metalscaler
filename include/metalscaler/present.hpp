#pragma once
#include <cstdint>
namespace metalscaler {
inline bool canPresent(std::uint64_t epoch, std::uint64_t accepted,
                       const void *target, const void *backBuffer,
                       bool nativeEqual, bool enabled) {
    return epoch && epoch==accepted && target && target==backBuffer && nativeEqual && enabled;
}
}
