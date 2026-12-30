#pragma once
#include <cstdint>

namespace metalscaler {
// The caller holds the recording-list lock. Only the two passes which
// recorded post-draw copies can authorize readback for this present.
struct CaptureEvidence {
    const void *context{};
    std::uint64_t epoch{};
    unsigned stage{};
    bool invalid{};

    void submit(const void *destination, std::uint64_t current,
                std::uint64_t recorded, std::uint32_t shader, bool copied) {
        if (shader != 0xfe20a993 && shader != 0x1416ca7a) return;
        if (!copied || !destination || !current || current != recorded ||
            (stage && (context != destination || epoch != current)) ||
            stage >= 2 || shader != (stage ? 0x1416ca7a : 0xfe20a993)) {
            invalid = true;
            return;
        }
        context = destination;
        epoch = current;
        ++stage;
    }

    bool accepts(const void *owner, std::uint64_t current) const {
        return !invalid && stage == 2 && context == owner && epoch == current;
    }
};
}
