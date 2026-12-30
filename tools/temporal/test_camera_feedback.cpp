#include "feedback.hpp"
#include <cassert>

int main() {
    Feedback f;
    // Camera cuts, dependent frames and successful resets in submission order.
    const unsigned flags[] = {4,2,2,0,4,2,2,2,0,4,2,2,0,4,2,2};
    for (unsigned i = 0; i < 16; ++i) {
        const unsigned epoch = i + 2;
        const bool resumed = flags[i] == 0;
        f.submit(epoch);
        assert(f.confirmCamera(epoch, epoch, flags[i], 16200, resumed) == resumed);
        assert(!f.exhausted());
        assert(f.reset(epoch + 1) == !resumed);
    }
    assert(f.rejected == 13 && f.hardFailures == 0 && f.transitionRun == 3);
    f.submit(18);
    assert(f.confirmCamera(18,18,0,16200,true));
    assert(!f.transitionRun);

    Feedback stuck;
    for (unsigned i = 1; i <= 13; ++i) {
        stuck.submit(i);
        assert(!stuck.confirmCamera(i,i,i == 1 ? 4 : 2,16200,false));
        assert(stuck.exhausted() == (i == 13));
    }
    Feedback bad;
    for (unsigned i = 1; i <= 13; ++i) {
        const unsigned epoch = i * 2;
        bad.submit(epoch);
        assert(!bad.confirmCamera(epoch,epoch,4,16200,false));
        bad.submit(epoch+1);
        assert(bad.confirmCamera(epoch+1,epoch+1,0,16200,true));
        assert(!bad.transitionRun && !bad.hardFailures);
    }
    Feedback errors;
    const unsigned faults[] = {1,2,3,5,6,8,12,16,4,4,2,4,0};
    for (unsigned i = 0; i < 13; ++i) {
        unsigned epoch = 100 + 2*i;
        errors.submit(epoch);
        assert(!errors.confirmCamera(epoch,epoch-(i==9),faults[i],16200-(i==11 || i==12),i==8));
        assert(errors.hardFailures == i+1 && errors.exhausted() == (i==12));
        errors.submit(epoch+1);
        assert(errors.confirmCamera(epoch+1,epoch+1,0,16200,true));
    }
    Feedback late;
    late.submit(90);
    late.submit(91);
    assert(!late.confirmCamera(90,90,4,16200,false));
    late.submit(92);
    assert(!late.confirmCamera(91,91,2,16200,false));
    assert(!late.reset(93));
    assert(late.confirmCamera(92,92,0,16200,true));
    assert(!late.transitionRun && !late.hardFailures);
    assert(!late.confirmCamera(93,93,2,16200,false));
    assert(late.hardFailures == 1);
}
