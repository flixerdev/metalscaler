#include "metalscaler/temporal.hpp"

#include <cmath>

namespace metalscaler::temporal {
namespace {

bool usable(const Surface &surface, Extent required) noexcept {
    return surface.resource && surface.format && surface.samples == 1 &&
           required.width && required.height &&
           surface.extent.width >= required.width && surface.extent.height >= required.height;
}

bool finite(Vector2 v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y);
}

bool valid(const Frame &f) noexcept {
    const bool renderMotion = f.motion.extent == f.renderExtent;
    const bool outputMotion = f.motion.extent == f.outputExtent;
    if (!usable(f.color, f.renderExtent) || !usable(f.depth, f.renderExtent) ||
        !(renderMotion || outputMotion) || !usable(f.motion, f.motion.extent) ||
        !usable(f.output, f.outputExtent) || !f.jitterPixels || !finite(*f.jitterPixels) ||
        !f.motionToPixels || !finite(*f.motionToPixels) ||
        (f.preExposure && (!std::isfinite(*f.preExposure) || *f.preExposure <= 0)) ||
        (f.exposure && !usable(*f.exposure, {1, 1})))
        return false;

    const auto target = f.output.resource;
    return target != f.color.resource && target != f.depth.resource &&
           target != f.motion.resource && (!f.exposure || target != f.exposure->resource);
}

} // namespace

Decision Interceptor::intercept(Frame frame, Backend *backend) noexcept {
    if (!expected_.vertices || frame.pass != expected_) return Decision::otherPass;
    requiresLineage_ = requiresLineage_ || frame.lineage.has_value();
    if (lastSeen_ && frame.serial <= *lastSeen_) {
        invalidate();
        return Decision::duplicate;
    }
    const bool consecutive = lastSeen_ && frame.serial - *lastSeen_ == 1;
    lastSeen_ = frame.serial;
    if (!valid(frame)) {
        invalidate();
        return Decision::invalidInputs;
    }
    if (!backend) {
        invalidate();
        lastBackend_ = nullptr;
        return Decision::noBackend;
    }
    const History signature{
        frame.renderExtent, frame.outputExtent, frame.color.extent, frame.depth.extent,
        frame.motion.extent, frame.output.extent,
        frame.color.format, frame.depth.format, frame.motion.format, frame.output.format,
        frame.exposure ? frame.exposure->format : 0, bool(frame.exposure),
        frame.reversedDepth, frame.jitteredMotion
    };
    frame.reset = frame.reset || !consecutive || history_ != signature || backend != lastBackend_;
    if (frame.lineage) {
        const auto &now = *frame.lineage;
        if (!now.device || !now.context || !now.provider || !now.write.generation ||
            now.write.resource != frame.output.resource || now.write.format != frame.output.format ||
            (now.read && now.read->resource == now.write.resource)) {
            invalidate();
            return Decision::invalidInputs;
        }
        frame.reset = frame.reset || !previous_ || previous_->device != now.device ||
                      previous_->context != now.context || previous_->provider != now.provider;
        if (!frame.reset && now.read != previous_->write) {
            invalidate();
            return Decision::invalidInputs;
        }
    } else if (requiresLineage_) {
        invalidate();
        return Decision::invalidInputs;
    }
    lastBackend_ = backend;
    if (!backend->process(frame)) {
        invalidate();
        return Decision::declined;
    }
    history_ = signature;
    previous_ = frame.lineage;
    return Decision::replaced;
}

} // namespace metalscaler::temporal
