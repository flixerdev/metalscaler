#pragma once
#include <array>
#include <cstdint>

namespace metalscaler {
// Recognition hints only. A CRC match never enables reconstruction.
constexpr bool includesStage(std::uint32_t mask, std::uint32_t stage) {
    return (mask & stage) == stage;
}
enum class Role { temporal, sdr, hdr };
struct Signature { std::uint32_t crc; Role role; };
template<std::size_t N> struct ObservationProfile {
    std::array<Signature,N> passes;
    unsigned color, motion, depth;
    constexpr bool recognizes(std::uint32_t crc) const {
        for (auto pass : passes) if (pass.crc == crc) return true;
        return false;
    }
    constexpr bool matches(std::uint32_t crc, Role role) const {
        for (auto pass : passes)
            if (pass.crc == crc && pass.role == role) return true;
        return false;
    }
};
inline constexpr ObservationProfile<5> odyssey{
    {{{0x3d5de43a, Role::temporal}, {0x563bf0e5, Role::temporal},
      {0xfe20a993, Role::temporal}, {0x1416ca7a, Role::sdr}, {0x7ca1d842, Role::hdr}}},
    85, 86, 87
};
// ShaderDataDX11 RDEF texture declarations, bit 0 = pixel t85.
// These are observation masks, not a reconstruction eligibility test.
constexpr unsigned odysseyInputs(std::uint32_t crc) {
    switch (crc) {
    case 0xfe20a993: return 0x3f;
    case 0x563bf0e5: return 0x7e;
    case 0x3d5de43a: return 0x39;
    case 0x1416ca7a: return 0x03;
    case 0x7ca1d842: return 0x0b;
    default: return 0;
    }
}
}
