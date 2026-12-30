#include "metalscaler/lifetime.hpp"
#include <cassert>
int main() {
    metalscaler::ViewCatalog<int> c;
    c.add(4,8,42);
    c.add(5,8,44);
    auto old = c.resolve(4);
    assert(old && old->info == 42 && c.resolve(5)->generation == old->generation);
    c.destroyView(4);
    assert(!c.resolve(4));
    c.destroyResource(8);
    assert(!c.resolve(5));
    c.add(4,8,46);
    assert(c.resolve(4)->generation != old->generation && !c.resolve(5));
    auto now = c.resolve(4);
    c.clear();
    assert(!c.resolve(4));
    c.add(4,8,49);
    assert(c.resolve(4)->generation != now->generation);
    // A view spanning the remaining levels must stop at the allocation boundary.
    using metalscaler::textureLevels;
    assert(textureLevels(4,1,UINT32_MAX,1) == 3);
    assert(textureLevels(4,1,1,1) == 1);
    assert(!textureLevels(4,4,1,1));
    assert(!textureLevels(4,3,2,1));
    assert(!textureLevels(4,1,0,1));
    assert(!textureLevels(1,0,1,4));
    assert(!textureLevels(0,0,1,1));
    using metalscaler::ViewRange;
    ViewRange output{1,1,1,2,1};
    assert(output.intersects({1,0,2,1,2}));
    assert(!output.intersects({1,0,1,1,2}));
    assert(!output.intersects({1,0,2,0,2}));
    assert(!output.intersects({2,0,2,1,2}));
    assert(output.intersects({1,1,UINT32_MAX,0,UINT32_MAX}));
}
