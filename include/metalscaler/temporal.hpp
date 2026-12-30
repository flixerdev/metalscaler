#pragma once

#include <cstdint>
#include <optional>

namespace metalscaler::temporal {

struct Extent {
    std::uint32_t width{}, height{};
    bool operator==(const Extent &) const = default;
};

struct Surface {
    // Adapter identity of the resource and subresource alias group. Borrowed
    // through process(), bound to the current graphics device and command stream.
    std::uint64_t resource{};
    Extent extent{};
    std::uint32_t format{}, samples{};
    bool operator==(const Surface &) const = default;
};

struct Vector2 {
    float x{}, y{};
};

struct PassSignature {
    std::uint32_t pixelShader{};
    std::uint32_t vertices{};
    bool operator==(const PassSignature &) const = default;
};

// Adapter-issued identities, not borrowed pointers. Bump generation on
// destruction, reuse, alias transitions and resource reinitialization.
struct HistoryView {
    std::uint64_t resource{}, generation{};
    std::uint32_t subresource{}, format{};
    bool operator==(const HistoryView &) const = default;
};

struct Lineage {
    std::uint64_t device{}, context{}, provider{};
    HistoryView write{};
    std::optional<HistoryView> read;
};

struct Frame {
    PassSignature pass{};
    std::uint64_t serial{};
    Surface color{}, depth{}, motion{}, output{};
    std::optional<Surface> exposure;
    std::optional<Vector2> jitterPixels;
    // Signed scale converting encoded vectors to previous-minus-current pixels.
    std::optional<Vector2> motionToPixels;
    Extent renderExtent{}, outputExtent{};
    std::optional<float> preExposure;
    bool reversedDepth{};
    bool jitteredMotion{};
    bool reset{};
    // Opt in per adapter. Use reset on cuts, pause/resume or changed
    // viewport origin. Keep independent streams per device and context.
    std::optional<Lineage> lineage;
};

enum class Decision {
    otherPass, duplicate, invalidInputs, noBackend, declined, replaced
};

class Backend {
public:
    virtual ~Backend() = default;
    // A true result commits the replacement to frame.output in the same GPU
    // dependency chain before returning, with the original draw still pending.
    // A false result leaves frame.output and the game's bindings intact.
    // Acquire any retained GPU references before returning. Do not retain Frame.
    virtual bool process(const Frame &frame) noexcept = 0;
};

class Interceptor {
public:
    // One instance per device/context/history stream.
    explicit Interceptor(PassSignature pass) noexcept : expected_(pass) {}
    Decision intercept(Frame frame, Backend *backend) noexcept;
    void invalidate() noexcept { history_.reset(); previous_.reset(); }

private:
    struct History {
        Extent renderExtent{}, outputExtent{}, colorExtent{}, depthExtent{}, motionExtent{}, outputAllocation{};
        std::uint32_t colorFormat{}, depthFormat{}, motionFormat{}, outputFormat{}, exposureFormat{};
        bool hasExposure{}, reversedDepth{}, jitteredMotion{};
        bool operator==(const History &) const = default;
    };

    PassSignature expected_;
    std::optional<History> history_;
    std::optional<std::uint64_t> lastSeen_;
    std::optional<Lineage> previous_;
    bool requiresLineage_ = false;
    const Backend *lastBackend_{};
};

} // namespace metalscaler::temporal
