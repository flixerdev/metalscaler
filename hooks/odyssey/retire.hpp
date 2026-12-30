#pragma once
#include <atomic>

// Only accepts() may run outside the recording guard. A terminal stop avoids
// reusing identity when a later swapchain gets the same address.
template<class Swap> class Owner {
    std::atomic<Swap*> current{};
    std::atomic<bool> retired{};
public:
    bool accepts(Swap *swap) const {
        auto *owner=current.load();
        return swap && !retired.load() && (!owner || owner==swap);
    }
    bool bind(Swap *swap) {
        if (!accepts(swap)) return false;
        current.store(swap);
        return true;
    }
    template<class Stream>
    bool retire(Swap *swap, Stream &s) {
        if (!swap || current.load()!=swap || retired.exchange(true)) return false;
        s.stopped=true;
        s.armed=false;
        s.invalid=true;
        s.expectedRT=0;
        s.stream=nullptr;
        s.resolveList=nullptr;
        s.sdrList=nullptr;
        s.feedback.breakStream();
        s.releaseFeature();
        for(auto &resource:s.pending) resource.Reset();
        s.sdrResource.Reset();
        return true;
    }
};
