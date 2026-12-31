#include "pair.hpp"
#include <cassert>
int main() {
    PairWindow run;
    assert(!run.next(99,true) && !run.start);
    assert(run.next(104,true) && run.start==104);
    for(unsigned i=1;i<=2880;i++){
        assert(run.mode(104+i)==(i<=720 || i>2160 ? 1:2));
        assert(run.next(104+i,true)==(i!=2880));
    }
    assert(!run.mode(2985) && !run.next(2992,true));
    PairWindow interrupted;
    assert(interrupted.next(8,true));
    assert(!interrupted.next(16,false));
    assert(!interrupted.next(24,true) && !interrupted.mode(25));
}
