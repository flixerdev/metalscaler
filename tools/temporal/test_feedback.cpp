#include "feedback.hpp"
#include <cassert>

int main() {
    Feedback f;
    f.submit(90);
    f.submit(91);
    f.submit(92);
    assert(!f.confirm(91, 91, 1, 16200));
    assert(f.reset(93));
    f.submit(93);
    // A quarantined frame from before the recovery must not restart history.
    assert(!f.confirm(92, 92, 2, 16200));
    assert(!f.reset(94));
    assert(f.confirm(93, 93, 0, 16200));
    assert(f.confirm(90, 90, 0, 16200));
    assert(f.accepted == 2 && f.rejected == 2 && f.resets == 2);
    f.submit(94);
    assert(!f.confirm(94, 93, 0, 16200));
    assert(f.reset(95));
    f.submit(95);
    assert(!f.confirm(95, 95, 0, 16199));
    assert(f.reset(96));
    f.submit(96);
    assert(f.reset(98));
    assert(!f.reset(97));
    f.breakStream();
    assert(f.reset(97));

    // A pose mismatch and its delayed dependent receipt cause one reset.
    f.submit(97);
    f.submit(98);
    assert(!f.confirm(97, 97, 4, 16200));
    assert(f.reset(99));
    f.submit(99);
    assert(!f.confirm(98, 98, 2, 16200));
    assert(f.confirm(99, 99, 0, 16200));
    assert(!f.reset(100));
}
