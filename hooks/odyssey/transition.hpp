#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace metalscaler {

// Fixed Odyssey 70% SDR profile. Each phase was observed at the temporal draw.
// An unexpected sample revokes continuity. Phase alone never establishes it.
inline int jitterPhase(float x, float y) {
    constexpr int xs[] = {-4, 4, -6, 2, -2, 6, -7, 0};
    constexpr int ys[] = {-3, -5, 7, 1, -7, 5, -1, 3};
    for (int i = 0; i < 8; ++i)
        if (std::abs(x - xs[i] / 16.f) < 1e-5f && std::abs(y - ys[i] / 18.f) < 1e-5f)
            return i;
    return -1;
}

struct Planes {
    std::uint64_t color, mask;
    bool operator==(const Planes&) const = default;
};

struct TemporalSample {
    std::uint64_t epoch;
    int phase;
    std::array<float, 4> depth;
    Planes input, output;
};

enum class Route { invalid, seed, gap, jitter, projection, history, resume, steady };

class Transition {
    TemporalSample previous{};
    bool linked{};

public:
    void breakStream() { previous = {}; linked = false; }

    // Call once at ordered producer playback. Resolve identities to allocation
    // generations, check formats and reject incomplete submissions upstream.
    Route observe(const TemporalSample& s) {
        const auto old = previous;
        const bool continuing = linked;
        breakStream();
        if (!s.epoch || s.phase < 0 || s.phase >= 8) return Route::invalid;
        for (auto v : s.depth) if (!std::isfinite(v)) return Route::invalid;
        const std::uint64_t ids[] = {s.input.color, s.input.mask, s.output.color, s.output.mask};
        for (int i = 0; i < 4; ++i) {
            if (!ids[i]) return Route::invalid;
            for (int j = 0; j < i; ++j) if (ids[j] == ids[i]) return Route::invalid;
        }
        previous = s;
        if (!old.epoch) return Route::seed;
        if (s.epoch != old.epoch + 1) return Route::gap;
        if (s.phase != (old.phase + 1) % 8) return Route::jitter;
        if (s.depth != old.depth) return Route::projection;
        if (old.output != s.input || old.input != s.output) return Route::history;
        linked = true;
        return continuing ? Route::steady : Route::resume;
    }
};

} // namespace metalscaler
