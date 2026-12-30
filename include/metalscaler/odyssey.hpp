#pragma once

#include "metalscaler/temporal.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace metalscaler {
// Odyssey build 17083392, TemporalAA_cbuffer from PS b6. Raw observations
// only. IsolationVars.x is not by itself a camera cut indicator.
struct TemporalAA {
    temporal::Extent full, low;
    temporal::Vector2 jitter;
    std::uint32_t isolation;
};
inline std::optional<TemporalAA> readTemporalAA(const std::array<float,32>& v) {
    for (unsigned i : {4u,5u,8u,9u}) {
        if (!std::isfinite(v[i]) || v[i]<16 || v[i]>16384 || std::floor(v[i])!=v[i] ||
            !std::isfinite(v[i+2]) || std::abs(v[i]*v[i+2]-1.f)>=.001f) return {};
    }
    if (std::bit_cast<std::uint32_t>(v[0])>1 || !std::isfinite(v[12]) || !std::isfinite(v[13]) ||
        std::abs(v[12])>8 || std::abs(v[13])>8) return {};
    return TemporalAA{{unsigned(v[4]),unsigned(v[5])}, {unsigned(v[8]),unsigned(v[9])},
                      {v[12],v[13]}, std::bit_cast<std::uint32_t>(v[0])};
}

// Scalar reference for the packed object branch only (fe20a993, 563bf0e5).
// Current UV minus previous UV. Sky and neighborhood selection are separate.
inline temporal::Vector2 packedMotionUV(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    auto decode=[](unsigned code) {
        const float d=std::clamp(code*std::bit_cast<float>(0x3a001002u)-1.f,-1.f,1.f);
        const float square=d*d;
        return std::copysign(.2f*square*square,d);
    };
    return {decode((r<<4)|(g>>4)),decode(((g&15)<<8)|b)};
}

constexpr bool captureTile(std::uint64_t epoch, unsigned w,unsigned h,unsigned ow,unsigned oh) {
    return epoch>=900 && epoch%900<2 && w==1608 && h==904 && ow==1920 && oh==1080;
}
}

namespace metalscaler {
// Odd interval rotates through all eight jitter phases. One complete period
// plus its successor for consecutive history comparisons.
constexpr bool captureChain(std::uint64_t epoch) {
    return epoch >= 617 && epoch % 617 < 9;
}
}

namespace metalscaler {
constexpr bool shadowSequence(std::array<std::uint32_t,4> shaders,unsigned count) {
    return count==4 && shaders==std::array<std::uint32_t,4>{0xfe20a993,0x3d5de43a,0x563bf0e5,0x1416ca7a};
}
}

namespace metalscaler {
constexpr bool odyssey70Composite(unsigned shader, unsigned vertices, unsigned instances,
                                  unsigned first, unsigned base, temporal::Extent scene,
                                  temporal::Extent ui) {
    return shader==0x1416ca7a && vertices==4 && instances==1 && !first && !base &&
           scene==temporal::Extent{1344,756} && ui==temporal::Extent{1920,1080};
}

// Only a separate, single SDR composite list is eligible. The three TAA
// passes must already have been submitted, with distinct scene and UI views.
constexpr bool canRouteOdyssey(unsigned prior, unsigned incoming, std::uint32_t shader,
                               std::uint64_t output,std::uint64_t scene,std::uint64_t ui) {
    return prior==3 && incoming==1 && shader==0x1416ca7a &&
           output && output==scene && ui && ui!=scene;
}
}

namespace metalscaler {
constexpr bool odysseyReset(std::uint64_t last, std::uint64_t epoch, unsigned sent, bool sampling) {
    return !last || last+1!=epoch || (sampling && sent==16);
}
}
