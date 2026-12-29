#include "transition.hpp"
#include <cassert>
#include <limits>

using namespace metalscaler;

static TemporalSample sample(unsigned n) {
    return {100 + n, int(n % 8), {1, 2, 3, 4},
            n % 2 ? Planes{22, 32} : Planes{21, 31},
            n % 2 ? Planes{21, 31} : Planes{22, 32}};
}

int main() {
    Transition t;
    assert(t.observe(sample(0)) == Route::seed);
    assert(t.observe(sample(1)) == Route::resume);
    for (unsigned i = 2; i < 10; ++i) assert(t.observe(sample(i)) == Route::steady);
    assert(t.observe(sample(11)) == Route::gap);
    assert(t.observe(sample(12)) == Route::resume);
    auto bad = sample(13);
    bad.input.mask++;
    assert(t.observe(bad) == Route::history);
    assert(t.observe(sample(14)) == Route::history);
    assert(t.observe(sample(15)) == Route::resume);
    bad = sample(16);
    bad.phase = 1;
    assert(t.observe(bad) == Route::jitter);
    assert(t.observe(sample(17)) == Route::jitter);
    assert(t.observe(sample(18)) == Route::resume);
    bad = sample(19);
    bad.depth[1] = 9;
    assert(t.observe(bad) == Route::projection);
    bad.depth[1] = std::numeric_limits<float>::quiet_NaN();
    assert(t.observe(bad) == Route::invalid);
    assert(t.observe(sample(20)) == Route::seed);
    t.breakStream();
    assert(t.observe(sample(21)) == Route::seed);
    bad = sample(22);
    bad.input = bad.output;
    assert(t.observe(bad) == Route::invalid);
    assert(jitterPhase(-.25f, -.166666657f) == 0);
    assert(jitterPhase(0, .166666687f) == 7);
    assert(jitterPhase(0, 0) == -1);
}
