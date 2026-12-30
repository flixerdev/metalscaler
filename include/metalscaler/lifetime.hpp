#pragma once
#include <cstdint>
#include <optional>
#include <unordered_map>

namespace metalscaler {
// Metadata only, with synchronization supplied by the observer. No COM pointer
// is retained or dereferenced after a creation callback.
template<typename Info> class ViewCatalog {
    using ID = std::uint64_t;
public:
    struct Snapshot { ID resource, generation; Info info; };
    void add(ID view, ID resource, Info info) {
        if (!view || !resource) return;
        auto [it, fresh] = resources_.try_emplace(resource, 0);
        if (fresh) it->second = ++generation_;
        views_.insert_or_assign(view, Snapshot{resource, it->second, info});
    }
    void destroyResource(ID resource) { resources_.erase(resource); }
    void destroyView(ID view) { views_.erase(view); }
    std::optional<Snapshot> resolve(ID view) const {
        auto it = views_.find(view);
        if (it == views_.end()) return {};
        auto live = resources_.find(it->second.resource);
        if (live == resources_.end() || live->second != it->second.generation) return {};
        return it->second;
    }
    void clear() { views_.clear(); resources_.clear(); }
private:
    ID generation_{};
    std::unordered_map<ID, ID> resources_;
    std::unordered_map<ID, Snapshot> views_;
};
}

namespace metalscaler {
// Normalize the D3D11 "all remaining mips" sentinel before tracking aliases.
constexpr unsigned textureLevels(unsigned total, unsigned mip, unsigned levels, unsigned samples) {
    if (samples != 1 || mip >= total) return 0;
    if (levels == UINT32_MAX) return total - mip;
    return levels <= total - mip ? levels : 0;
}
struct ViewRange {
    std::uint64_t generation{};
    std::uint32_t mip{}, levels{}, layer{}, layers{};
    bool intersects(ViewRange other) const {
        auto overlap = [](std::uint64_t a, std::uint64_t n, std::uint64_t b, std::uint64_t m) {
            return n && m && a < b + m && b < a + n;
        };
        return generation && generation == other.generation &&
               overlap(mip, levels, other.mip, other.levels) &&
               overlap(layer, layers, other.layer, other.layers);
    }
};
}
