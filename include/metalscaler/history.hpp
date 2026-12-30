#pragma once
#include <cstdint>
namespace metalscaler {
struct History {
    std::uint64_t last{};
    bool reset(std::uint64_t epoch, bool cut=false) const {
        return cut || !last || epoch <= last || epoch-last != 1;
    }
    void complete(std::uint64_t epoch, bool accepted) {
        last = accepted ? epoch : 0;
    }
};
}
