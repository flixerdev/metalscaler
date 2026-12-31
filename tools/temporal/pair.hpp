#pragma once
#include <cstdint>

// One marker, one swapchain. Mode labels apply to the epoch being presented,
// while the state transition at present configures the next recording.
struct PairWindow {
    std::uint64_t start{};
    bool done{};
    unsigned mode(std::uint64_t epoch) const {
        if (!start || done || epoch <= start || epoch-start > 2880) return 0;
        return epoch-start <= 720 || epoch-start > 2160 ? 1 : 2;
    }
    bool next(std::uint64_t epoch, bool marker) {
        if (done || !epoch) return false;
        if (!start) {
            if (epoch%8 || !marker) return false;
            start=epoch;
        }
        if (!marker || epoch-start>=2880) done=true;
        return !done;
    }
};
