#pragma once
#include <cstdint>

// One instance per stream. The owner submits monotonically increasing, nonzero
// 32-bit epochs and retires each receipt exactly once, possibly out of order.
// The GPU independently gates presentation before these receipts are available.
struct Feedback {
    std::uint64_t last{}, reset_epoch{};
    unsigned accepted{}, rejected{}, submitted{}, resets{};

    bool reset(std::uint64_t epoch) const {
        return !last || epoch <= last || epoch - last != 1;
    }

    void breakStream() { last = 0; }

    void submit(std::uint64_t epoch) {
        if (reset(epoch)) {
            ++resets;
            reset_epoch = epoch;
        }
        last = epoch;
        ++submitted;
    }

    bool confirm(std::uint64_t expected, unsigned stamp, unsigned error, unsigned groups) {
        if (expected && expected == stamp && !error && groups == 16200) {
            ++accepted;
            return true;
        }
        ++rejected;
        if (expected >= reset_epoch) breakStream();
        return false;
    }

    // Camera receipts are retired in submission order. Only a complete,
    // contiguous dependency on a rejected camera transition shares its budget.
    unsigned hardFailures{}, transitionRun{};
    std::uint64_t lastTransition{};

    bool confirmCamera(std::uint64_t expected, unsigned stamp, unsigned error,
                       unsigned groups, bool resumed) {
        if (confirm(expected, stamp, error, groups)) {
            if (resumed) transitionRun = 0;
            lastTransition = 0;
            return true;
        }
        const bool dependent = error == 2 && lastTransition && expected == lastTransition + 1;
        if (expected && stamp == expected && groups == 16200 && !resumed &&
            (error == 4 || dependent)) {
            ++transitionRun;
            lastTransition = expected;
        } else {
            ++hardFailures;
            lastTransition = 0;
        }
        return false;
    }

    bool exhausted() const {
        return hardFailures > 12 || transitionRun > 12;
    }
};
