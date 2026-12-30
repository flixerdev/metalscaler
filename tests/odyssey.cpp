#include "metalscaler/odyssey.hpp"
#include <cassert>
#include <limits>
using namespace metalscaler;
int main() {
    // Reflected PS b6 has full resolution first. Wrong order would reject a real sub-native draw.
    std::array<float,32> cb{};
    cb[0] = std::bit_cast<float>(std::uint32_t{1});
    cb[4]=1920; cb[5]=1080; cb[6]=1.f/1920; cb[7]=1.f/1080;
    cb[8]=1536; cb[9]=864; cb[10]=1.f/1536; cb[11]=1.f/864;
    cb[12]=-.375f; cb[13]=.25f;
    const auto sample=readTemporalAA(cb);
    assert(sample && sample->full.width==1920 && sample->full.height==1080);
    assert(sample->low.width==1536 && sample->low.height==864);
    assert(sample->jitter.x==-.375f && sample->jitter.y==.25f);
    assert(sample->isolation==1);
    auto bad=cb;
    bad[6]=1.f/1536;
    assert(!readTemporalAA(bad));
    bad=cb; bad[8]=1536.5f;
    assert(!readTemporalAA(bad));
    bad=cb; bad[13]=std::numeric_limits<float>::quiet_NaN();
    assert(!readTemporalAA(bad));
    bad=cb; bad[0]=std::numeric_limits<float>::infinity();
    assert(!readTemporalAA(bad));
    // Two 12-bit channels share G. RGBA8 endpoints and independent nibbles.
    const auto motion = packedMotionUV(0,15,255);
    assert(std::abs(motion.x+.2f)<1e-6f && std::abs(motion.y-.2f)<1e-6f);
    const auto normal = packedMotionUV(128,7,255);
    assert(std::abs(normal.x)<1e-12f && std::abs(normal.y)<1e-12f);
    const auto split = packedMotionUV(63,252,0);
    assert(split.x<-.0124f && split.x>-.0127f);
    assert(split.y>.0124f && split.y<.0127f);
}
static_assert(metalscaler::captureTile(900,1608,904,1920,1080));
static_assert(metalscaler::captureTile(901,1608,904,1920,1080));
static_assert(!metalscaler::captureTile(902,1608,904,1920,1080));
static_assert(!metalscaler::captureTile(900,1776,1000,1920,1080));
static_assert(!metalscaler::captureTile(900,1608,904,1536,864));
static_assert(!metalscaler::captureChain(0));
static_assert(metalscaler::captureChain(617));
static_assert(metalscaler::captureChain(617+8));
static_assert(!metalscaler::captureChain(617+9));
static_assert(metalscaler::captureChain(1234));
static_assert(metalscaler::shadowSequence({0xfe20a993,0x3d5de43a,0x563bf0e5,0x1416ca7a},4));
static_assert(!metalscaler::shadowSequence({0xfe20a993,0x3d5de43a,0x563bf0e5,0x1416ca7a},5));
static_assert(!metalscaler::shadowSequence({0xfe20a993,0x563bf0e5,0x3d5de43a,0x1416ca7a},4));
static_assert(metalscaler::canRouteOdyssey(3,1,0x1416ca7a,22,22,33));
static_assert(!metalscaler::canRouteOdyssey(0,4,0x1416ca7a,22,22,33));
static_assert(!metalscaler::canRouteOdyssey(3,1,0x7ca1d842,22,22,33));
static_assert(!metalscaler::canRouteOdyssey(3,1,0x1416ca7a,22,23,33));
static_assert(!metalscaler::canRouteOdyssey(3,1,0x1416ca7a,22,22,22));
static_assert(!metalscaler::canRouteOdyssey(3,1,0x1416ca7a,0,0,33));

// A normal activation or a missed scene invalidates the previous history.
// The controlled mid-burst reset must never interrupt regular gameplay.
static_assert(metalscaler::odysseyReset(0,200,0,false));
static_assert(!metalscaler::odysseyReset(199,200,16,false));
static_assert(metalscaler::odysseyReset(199,200,16,true));
static_assert(metalscaler::odysseyReset(197,200,19,false));
