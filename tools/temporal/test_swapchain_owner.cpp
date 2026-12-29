#include "swapchain_owner.hpp"
#include <cassert>

struct Reference {
    bool held = true;
    void Reset() { held = false; }
};

struct Stream {
    bool armed = true, stopped = false, invalid = false;
    int expectedRT = 1;
    int *sdrList = &expectedRT, *resolveList = &expectedRT, *stream = &expectedRT;
    Reference pending[3], sdrResource;
    struct {
        bool broken = false;
        void breakStream() { broken = true; }
    } feedback;
    int calls = 0;

    void releaseFeature() {
        assert(invalid && stopped && !armed && !expectedRT && feedback.broken);
        assert(!stream && !resolveList && !sdrList);
        ++calls;
    }
};

int main() {
    int a, b;
    metalscaler::SwapchainOwner<int> owner;
    Stream stream;
    assert(!owner.bind(nullptr) && !owner.retire(&a, stream));
    assert(owner.accepts(&a) && owner.bind(&a) && owner.bind(&a));
    assert(!owner.accepts(&b) && !owner.bind(&b));
    assert(!owner.retire(&b, stream) && stream.calls == 0 && stream.armed);
    assert(owner.retire(&a, stream) && stream.calls == 1);
    for (auto &r : stream.pending) assert(!r.held);
    assert(!stream.sdrResource.held);
    assert(!owner.retire(&a, stream) && !owner.accepts(&a) && !owner.bind(&a));
    assert(!owner.accepts(&b) && !owner.bind(&b));
}
