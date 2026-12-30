#include "metalscaler/temporal.hpp"
#include <cstdlib>

using namespace metalscaler::temporal;

static void check(bool result) {
    if (!result) std::abort();
}

class FixtureBackend final : public Backend {
public:
    bool process(const Frame &frame) noexcept override {
        ++calls;
        reset = frame.reset;
        if (!accept) return false;
        output = frame.output.resource;
        return true;
    }

    bool accept = true, reset = false;
    unsigned calls = 0;
    std::uint64_t output = 0;
};

int main() {
    const Extent extent{1280, 720};
    Frame frame{};
    frame.pass = {0x1234, 3};
    frame.serial = 1;
    frame.renderExtent = frame.outputExtent = extent;
    frame.color = {1, extent, 10, 1};
    frame.depth = {2, extent, 40, 1};
    frame.motion = {3, extent, 37, 1};
    frame.output = {4, extent, 10, 1};
    frame.jitterPixels = Vector2{0.25f, -0.25f};
    frame.motionToPixels = Vector2{-1280, -720};

    Interceptor stream(frame.pass);
    FixtureBackend backend;
    auto other = frame;
    other.pass.pixelShader = 0x5678;
    check(stream.intercept(other, &backend) == Decision::otherPass);
    check(stream.intercept(frame, &backend) == Decision::replaced);
    check(backend.calls == 1 && backend.reset && backend.output == frame.output.resource);
    ++frame.serial;
    check(stream.intercept(frame, &backend) == Decision::replaced && !backend.reset);
    check(stream.intercept(frame, &backend) == Decision::duplicate && backend.calls == 2);
    ++frame.serial;
    frame.jitterPixels.reset();
    check(stream.intercept(frame, &backend) == Decision::invalidInputs && backend.calls == 2);
    ++frame.serial;
    frame.jitterPixels = Vector2{};
    backend.accept = false;
    check(stream.intercept(frame, &backend) == Decision::declined && backend.reset);
    backend.accept = true;
    ++frame.serial;
    check(stream.intercept(frame, &backend) == Decision::replaced && backend.reset);
    ++frame.serial;
    frame.output.resource = frame.color.resource;
    check(stream.intercept(frame, &backend) == Decision::invalidInputs && backend.calls == 4);
    ++frame.serial;
    frame.output.resource = 4;
    check(stream.intercept(frame, &backend) == Decision::replaced && backend.reset);
    ++frame.serial;
    frame.output.format = 11;
    check(stream.intercept(frame, &backend) == Decision::replaced && backend.reset);
    frame.lineage = Lineage{1,1,1,{4,1,0,11},{}};
    ++frame.serial;
    check(stream.intercept(frame, &backend) == Decision::replaced && backend.reset);
    auto &chain = *frame.lineage;
    chain.read = chain.write;
    chain.write.resource = 5;
    frame.output.resource = 5;
    ++frame.serial;
    check(stream.intercept(frame, &backend) == Decision::replaced && !backend.reset);
    for (int fault=0;fault<4;++fault) {
        chain.read = chain.write;
        chain.write.resource = ++frame.output.resource;
        if (fault == 0) ++chain.read->generation;
        if (fault == 1) ++chain.read->subresource;
        if (fault == 2) ++chain.read->format;
        if (fault == 3) chain.read.reset();
        auto calls = backend.calls;
        ++frame.serial;
        check(stream.intercept(frame,&backend)==Decision::invalidInputs && backend.calls==calls);
        ++frame.serial;
        chain.read.reset();
        check(stream.intercept(frame,&backend)==Decision::replaced && backend.reset);
    }
    for (auto *epoch : {&chain.device, &chain.context, &chain.provider}) {
        ++*epoch;
        ++frame.serial;
        check(stream.intercept(frame,&backend)==Decision::replaced && backend.reset);
    }
    frame.serial += 2;
    check(stream.intercept(frame,&backend)==Decision::replaced && backend.reset);
    ++frame.serial;
    frame.reset = true;
    check(stream.intercept(frame,&backend)==Decision::replaced && backend.reset);
    ++frame.serial;
    chain.write.generation = 0;
    check(stream.intercept(frame,&backend)==Decision::invalidInputs);
    frame.lineage.reset();
    for (int i=0;i<3;i++) {
        ++frame.serial;
        check(stream.intercept(frame,&backend)==Decision::invalidInputs);
        stream.invalidate();
    }
}
