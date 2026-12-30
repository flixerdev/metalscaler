#include "retire.hpp"
#include "transition.hpp"
#include "order.hpp"
#include "metalscaler/lifetime.hpp"
#include "metalscaler/profile.hpp"
#include "metalscaler/odyssey.hpp"
#include "metalscaler/capture.hpp"
#include "metalscaler/history.hpp"
#include "metalscaler/present.hpp"
#include "metalscaler/boundary.hpp"
#include <iomanip>
#include <dxgi.h>
#ifdef MS_SHADOW
#include "d3d11-helpers.hpp"
#include "odyssey_normalize.inc"
#include "nvsdk_ngx.h"
#include "nvngx.hpp"
#include "gate-code.inc"
#endif
#include <Windows.h>
#include <d3d11.h>
#ifdef __MINGW32__
static const unsigned char unused_reshade_uuid[16]{};
#undef __uuidof
#define __uuidof(T) unused_reshade_uuid
#endif
#include <reshade.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <mutex>
#include <memory>
#include <unordered_map>
#include <vector>

namespace {
namespace api = reshade::api;
using reshade::addon_event;

std::mutex lock;
std::unordered_map<std::uint64_t, std::uint32_t> shaders;
std::unordered_map<std::uint32_t, unsigned> logged;
bool msaaFilter = false;
bool observeOdysseyConstants = false;
std::uint64_t observationEpoch{};
struct JitterCandidate {
    metalscaler::TemporalAA sample;
    std::uint64_t epoch{};
    DWORD recordingThread{};
    std::array<float,4> depthTerms{};
};
std::unordered_map<std::uint64_t, JitterCandidate> odysseyConstants;
struct ViewInfo {
    unsigned width, height, samples, allocation, format, mip, layer, levels, layers;
    metalscaler::ViewRange range(std::uint64_t generation) const {
        return {generation, mip, levels, layer, layers};
    }
};
metalscaler::ViewCatalog<ViewInfo> catalog;
struct DrawState {
    api::viewport viewport{};
    unsigned viewportCount{}, stencilRef{};
    D3D11_DEPTH_STENCIL_DESC depthState{};
    bool hasDSV{};
    std::uint32_t writerShader{},shader{};
    std::array<api::resource_view, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT> ps{};
    std::array<api::buffer_range, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT> psConstants{};
    std::array<api::resource_view, 3> outputs{};
};
std::unordered_map<api::command_list *, DrawState> odysseyState;

// Record only identities. D3D11 retains the views used by a recorded command
// list. These values are compared but never dereferenced during playback.
struct TracePass {
    std::uint32_t shader{};
    metalscaler::ViewRange output{};
    std::vector<std::pair<unsigned, metalscaler::ViewRange>> inputs;
    std::uint64_t recordedEpoch{};
    bool copied{};
};
metalscaler::CaptureEvidence submittedCopies;
struct TraceList {
    metalscaler::Journal writers;
    std::vector<TracePass> passes;
    bool closed{}, overflow{};
};
constexpr std::size_t traceLimit = 64;
std::unordered_map<api::command_list *, TraceList> recordingLists, finishedLists;
std::unordered_map<api::command_list *, std::vector<metalscaler::ViewRange>> submittedResolves;
bool odyssey_temporal(std::uint32_t hash) {
    return metalscaler::odyssey.matches(hash, metalscaler::Role::temporal);
}
bool odyssey_composite(std::uint32_t hash) {
    return metalscaler::odyssey.matches(hash, metalscaler::Role::sdr) ||
           metalscaler::odyssey.matches(hash, metalscaler::Role::hdr);
}
std::atomic<unsigned> bufferDiagnostics{0}, producerDiagnostics{0};
struct Mapping { const void *data; unsigned bytes; unsigned pending = 1; DWORD thread = GetCurrentThreadId(); };
std::unordered_map<std::uint64_t, Mapping> mappedBackground;
struct Projection { unsigned width{}, height{}; float x{}, y{}; };
std::unordered_map<api::device *, Projection> projections;
std::unordered_map<std::uint64_t, std::array<float, 4>> backgroundTail;
struct Producer {
    std::uint64_t velocity{}, resolvedVelocity{};
    unsigned depthFormat{}, width{}, height{}, samples{};
    std::array<float, 4> tail{};
    bool hasTail{};
    Projection projection{};
};
std::unordered_map<api::command_list *, Producer> producers;
std::atomic<unsigned> drawDiagnostics{0}, bindingDiagnostics{0};
void log(const char *message);

constexpr auto crcTable = [] {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t value = 0; value < table.size(); ++value) {
        auto entry = value;
        for (int bit = 0; bit < 8; ++bit)
            entry = (entry >> 1) ^ (0xedb88320u & (0u - (entry & 1u)));
        table[value] = entry;
    }
    return table;
}();

std::uint32_t crc32(const void *code, std::size_t size) {
    std::uint32_t crc = ~0u;
    const auto *bytes = static_cast<const unsigned char *>(code);
    for (std::size_t i = 0; i != size; ++i)
        crc = (crc >> 8) ^ crcTable[(crc ^ bytes[i]) & 0xffu];
    return ~crc;
}

void init_pipeline(api::device *device, api::pipeline_layout, std::uint32_t count,
                   const api::pipeline_subobject *objects, api::pipeline pipeline) {
    if (device->get_api() != api::device_api::d3d11) return;
    for (std::uint32_t i = 0; i != count; ++i) {
        if (objects[i].type != api::pipeline_subobject_type::pixel_shader ||
            objects[i].count != 1 || !objects[i].data) continue;
        const auto &shader = *static_cast<const api::shader_desc *>(objects[i].data);
        if (!shader.code || !shader.code_size) continue;
        const auto hash = crc32(shader.code, shader.code_size);
        // Keep unknown PS hashes for final-writer attribution only.
        std::lock_guard guard(lock);
        shaders[pipeline.handle] = hash;
        if (!msaaFilter && (odyssey_temporal(hash) || odyssey_composite(hash))) {
            char line[120];
            std::snprintf(line, sizeof(line), "[MetalScaler TAA] recognized Odyssey %s shader CRC32=%08x",
                          odyssey_temporal(hash) ? "temporal" : "composite", hash);
            log(line);
        }
    }
}

void destroy_pipeline(api::device *, api::pipeline pipeline) {
    std::lock_guard guard(lock);
    shaders.erase(pipeline.handle);
}

void map_buffer(api::device *device, api::resource resource, std::uint64_t offset,
                std::uint64_t, api::map_access access, void **data) {
    if (device->get_api() != api::device_api::d3d11 || !resource.handle ||
        offset || access != api::map_access::write_discard || !data || !*data) return;
    auto *buffer = reinterpret_cast<ID3D11Buffer *>(resource.handle);
    D3D11_BUFFER_DESC desc{};
    buffer->GetDesc(&desc);
    // The local sample adds a full 16 bytes even to an aligned structure.
    // BackgroundVelocityConstants has 144 data bytes in a 160-byte buffer.
    if (!(desc.BindFlags & D3D11_BIND_CONSTANT_BUFFER)) return;
    if (msaaFilter ? (desc.ByteWidth != 160 && desc.ByteWidth != 96) : desc.ByteWidth != 128) return;

    std::lock_guard guard(lock);
    odysseyConstants.erase(resource.handle);
    auto [entry, inserted] = mappedBackground.try_emplace(resource.handle, Mapping{*data, desc.ByteWidth});
    if (!inserted) {
        // ReShade provides a device but no recording context for Map.
        // Overlapping maps of one handle cannot be attributed safely.
        entry->second.data = nullptr;
        ++entry->second.pending;
    }
    if (desc.ByteWidth == 160 && bufferDiagnostics.fetch_add(1, std::memory_order_relaxed) < 3)
        log("[MetalScaler TAA] observed 160-byte constant-buffer upload");
}

void unmap_buffer(api::device *device, api::resource resource) {
    std::lock_guard guard(lock);
    const auto item = mappedBackground.find(resource.handle);
    if (item == mappedBackground.end()) return;
    if (!item->second.data || item->second.thread != GetCurrentThreadId()) {
        if (--item->second.pending == 0) mappedBackground.erase(item);
        return;
    }
    const auto *bytes = static_cast<const unsigned char *>(item->second.data);
    if (!msaaFilter) {
        std::array<float,32> values{};
        std::memcpy(values.data(), bytes, sizeof(values));
        if (auto sample = metalscaler::readTemporalAA(values))
            odysseyConstants[resource.handle] = {*sample, observationEpoch, GetCurrentThreadId(), {values[28],values[29],values[30],values[31]}};
    } else if (item->second.bytes == 160) {
        std::memcpy(backgroundTail[resource.handle].data(), bytes + 128, 16);
    } else {
        // Candidate ReductionConstants. Check the transposed perspective
        // structure and source dimensions before associating it with a draw.
        float matrix[16], clips[2];
        unsigned dimensions[3];
        std::memcpy(matrix, bytes, sizeof(matrix));
        std::memcpy(clips, bytes + 64, sizeof(clips));
        std::memcpy(dimensions, bytes + 72, sizeof(dimensions));
        const auto width = dimensions[0], height = dimensions[1];
        if (width >= 128 && width <= 16384 && height >= 128 && height <= 16384 &&
            (dimensions[2] == 1 || dimensions[2] == 2 || dimensions[2] == 4 || dimensions[2] == 8) &&
            clips[0] > 0 && clips[1] > clips[0] &&
            matrix[0] > 0 && matrix[5] > 0 && matrix[14] == 1 && matrix[15] == 0 &&
            std::abs(matrix[2] * width * 0.5f) <= 1.f &&
            std::abs(matrix[6] * height * 0.5f) <= 1.f) {
            projections[device] = {width, height, matrix[2] * width * 0.5f, -matrix[6] * height * 0.5f};
        }
    }
    mappedBackground.erase(item);
}

bool resolve(api::command_list *commands, api::resource source, std::uint32_t,
             const api::subresource_box *, api::resource target, std::uint32_t,
             std::uint32_t, std::uint32_t, std::uint32_t, api::format) {
    std::lock_guard guard(lock);
    if (auto item = producers.find(commands); item != producers.end() &&
        item->second.velocity == source.handle) item->second.resolvedVelocity = target.handle;
    return false;
}

void view_created(api::device *device, api::resource resource, api::resource_usage usage,
                  const api::resource_view_desc &, api::resource_view handle) {
    if (device->get_api() != api::device_api::d3d11 || !handle.handle || !resource.handle) return;
    // MinGW and the MSVC proxy disagree on virtual aggregate returns. Only
    // use COM output parameters, including for implicit D3D11 view descriptors.
    unsigned format, mip, levels;
    if (usage == api::resource_usage::shader_resource) {
        D3D11_SHADER_RESOURCE_VIEW_DESC d{};
        reinterpret_cast<ID3D11ShaderResourceView *>(handle.handle)->GetDesc(&d);
        if (d.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D) return;
        format = d.Format;
        mip = d.Texture2D.MostDetailedMip;
        levels = d.Texture2D.MipLevels;
    } else if (usage == api::resource_usage::render_target) {
        D3D11_RENDER_TARGET_VIEW_DESC d{};
        reinterpret_cast<ID3D11RenderTargetView *>(handle.handle)->GetDesc(&d);
        if (d.ViewDimension != D3D11_RTV_DIMENSION_TEXTURE2D) return;
        format = d.Format;
        mip = d.Texture2D.MipSlice;
        levels = 1;
    } else return;
    // A successfully created Texture2D view guarantees a Texture2D resource.
    D3D11_TEXTURE2D_DESC t{};
    reinterpret_cast<ID3D11Texture2D *>(resource.handle)->GetDesc(&t);
    levels = metalscaler::textureLevels(t.MipLevels, mip, levels, t.SampleDesc.Count);
    if (!levels) return;
    std::lock_guard guard(lock);
    catalog.add(handle.handle, resource.handle, {t.Width, t.Height, t.SampleDesc.Count,
                unsigned(t.Format), format, mip, 0, levels, 1});
}

void view_destroyed(api::device *, api::resource_view view) {
    std::lock_guard guard(lock);
    catalog.destroyView(view.handle);
    for (auto &[_,state] : odysseyState) {
        for (auto &slot : state.ps) if (slot.handle == view.handle) slot = {};
        for (auto &slot : state.outputs) if (slot.handle == view.handle) slot = {};
    }
}

void viewports(api::command_list *commands, std::uint32_t first, std::uint32_t count,
               const api::viewport *views) {
    if (first) return;
    std::lock_guard guard(lock);
    auto &state = odysseyState[commands];
    state.viewportCount = count;
    state.viewport = count && views ? views[0] : api::viewport{};
}

void destroy_resource(api::device *, api::resource resource) {
    std::lock_guard guard(lock);
    catalog.destroyResource(resource.handle);
    mappedBackground.erase(resource.handle);
    backgroundTail.erase(resource.handle);
    odysseyConstants.erase(resource.handle);
}

void destroy_device(api::device *device) {
    std::lock_guard guard(lock);
    projections.erase(device);
    if (!msaaFilter) {
        catalog.clear();
        odysseyState.clear();
        submittedResolves.clear();
        recordingLists.clear();
        finishedLists.clear();
        odysseyConstants.clear();
    }
}

#ifdef MS_SHADOW
#include "odyssey_shadow.inc"
Shadow shadow;
#endif
#ifdef MS_CHAIN
#include "odyssey_chain.inc"
#endif
void destroy_list(api::command_list *commands) {
#ifdef MS_SHADOW
    {
        std::lock_guard scoped(shadow.guard);
        shadow.abandon(commands);
    }
#endif
#ifdef MS_CHAIN
    end_chain(commands,false);
#endif
    std::lock_guard guard(lock);
    producers.erase(commands);
    odysseyState.erase(commands);
    recordingLists.erase(commands);
    finishedLists.erase(commands);
    submittedResolves.erase(commands);
}

void descriptors(api::command_list *commands, api::shader_stage stages, api::pipeline_layout,
                 std::uint32_t, const api::descriptor_table_update &update) {
    if (!metalscaler::includesStage(unsigned(stages), unsigned(api::shader_stage::pixel)) || !update.descriptors) return;
    if (!msaaFilter) {
        if (observeOdysseyConstants && update.type == api::descriptor_type::constant_buffer &&
            commands->get_device()->get_api() == api::device_api::d3d11) {
            std::lock_guard guard(lock);
            auto &slots = odysseyState[commands].psConstants;
            if (update.binding >= slots.size()) return;
            const auto *ranges = static_cast<const api::buffer_range *>(update.descriptors);
            const auto count = (std::min)(std::size_t(update.count), slots.size() - update.binding);
            for (std::size_t i = 0; i != count; ++i) slots[update.binding + i] = ranges[i];
            return;
        }
        if (update.type != api::descriptor_type::shader_resource_view) return;
        if (commands->get_device()->get_api() != api::device_api::d3d11) return;
        std::lock_guard guard(lock);
        auto &slots = odysseyState[commands].ps;
        if (update.binding >= slots.size()) return;
        const auto *views = static_cast<const api::resource_view *>(update.descriptors);
        const auto count = (std::min)(std::size_t(update.count), slots.size() - update.binding);
        for (std::size_t i = 0; i != count; ++i) slots[update.binding + i] = views[i];
        return;
    }
    if (update.type != api::descriptor_type::shader_resource_view || update.binding != 0 || update.count < 4) return;
    if (bindingDiagnostics.fetch_add(1, std::memory_order_relaxed) >= 12) return;
    const auto *views = static_cast<const api::resource_view *>(update.descriptors);
    char line[160];
    std::snprintf(line, sizeof(line), "[MetalScaler TAA] PS descriptor update count=%u slot presence=%d%d%d%d",
                  update.count, bool(views[0].handle), bool(views[1].handle),
                  bool(views[2].handle), bool(views[3].handle));
    log(line);
}

template <class T>
struct ViewSet {
    std::array<T *, 4> views{};
    ~ViewSet() { for (auto *view : views) if (view) view->Release(); }
};

void log(const char *message) { reshade::log::message(reshade::log::level::info, message); }

struct Texture {
    std::uint64_t resource{};
    D3D11_TEXTURE2D_DESC desc{};
};

Texture texture(ID3D11View *view) {
    if (!view) return {};
    ID3D11Resource *resource = nullptr;
    view->GetResource(&resource);
    if (!resource) return {};
    D3D11_RESOURCE_DIMENSION dimension{};
    resource->GetType(&dimension);
    Texture result{};
    if (dimension == D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
        result.resource = reinterpret_cast<std::uintptr_t>(resource);
        static_cast<ID3D11Texture2D *>(resource)->GetDesc(&result.desc);
    }
    resource->Release();
    return result;
}

void describe(ID3D11View *view, const char *binding) {
    const auto t = texture(view);
    if (!t.resource) return;
    char line[160];
    std::snprintf(line, sizeof(line), "[MetalScaler TAA] %s DXGI=%u size=%ux%u samples=%u",
                  binding, unsigned(t.desc.Format), t.desc.Width, t.desc.Height, t.desc.SampleDesc.Count);
    log(line);
}

#ifdef MS_TILES
#include "odyssey_tiles.inc"
#endif
bool deferred_context(api::command_list *);
#include "writers.inc"
#include "boundary.inc"
Owner<api::swapchain> streamOwner;
void retire_stream(api::swapchain *swap,bool resize){
    std::lock_guard scoped(shadow.guard);
    if(streamOwner.retire(swap,shadow)){
        tracing=false;
        log(resize?"[MetalScaler TAA] native after swap reset":"[MetalScaler TAA] stream retired");
    }
}
void odyssey_present(api::command_queue *queue, api::swapchain *swap, const api::rect *source,
                     const api::rect *dest, std::uint32_t dirty, const api::rect *) {
    std::uint64_t epoch;
#ifdef MS_SHADOW
    bool order=false;
    metalscaler::Journal journal;

    if (!swap || source || dest || dirty) return;
#endif
    {
        std::lock_guard guard(lock);
#ifdef MS_SHADOW
        if (!streamOwner.accepts(swap)) return;
        order=metalscaler::shadowSequence(shadow.sequence,shadow.count) &&
            submittedCopies.accepts(reinterpret_cast<void *>(queue->get_native()),observationEpoch);
        submitted.close(queue->get_native(),observationEpoch);
        journal=std::move(submitted);submitted={};
        submittedCopies={};
        shadow.count=0;
#endif
        epoch = ++observationEpoch;
        odysseyConstants.clear();
        submittedResolves.clear();
    }
#ifdef MS_TILES
    collect_tiles(queue,epoch);
#elif defined(MS_CHAIN)
    collect_chain(queue,epoch);
#elif defined(MS_SHADOW)
    auto *ctx=reinterpret_cast<ID3D11DeviceContext *>(queue->get_native());
    if (ctx && ctx->GetType()==D3D11_DEVICE_CONTEXT_IMMEDIATE) {
        std::lock_guard scoped(shadow.guard);
        try {
            if(!streamOwner.accepts(swap))return;
            shadow.tick(ctx,epoch-1,order);
            if(shadow.armed && !streamOwner.bind(swap))return;
            tracing=shadow.armed && !shadow.stopped && !shadow.failed;
            if(tracing && shadow.feature && shadow.captureOwner.Get()==ctx){
                shadow.invalidateTicket(ctx);
                refreshStream(reinterpret_cast<IDXGISwapChain *>(swap->get_native()),ctx);
            }
        }
        catch (const std::exception &e) {
            tracing=false;shadow.stopped=true;
            shadow.releaseFeature();
            log("[MetalScaler TAA] shadow stopped");log(e.what());
        }
        if(shadow.sceneEpoch<=epoch-1)shadow.sdrResource.Reset();
    }
#endif
}

void odyssey_bind_pipeline(api::command_list *commands, api::pipeline_stage stages, api::pipeline pipeline) {
#ifdef MS_JITTER
    if (stages == api::pipeline_stage::depth_stencil) {
        D3D11_DEPTH_STENCIL_DESC desc{};
        if (pipeline.handle && commands->get_device()->get_api() == api::device_api::d3d11)
            reinterpret_cast<ID3D11DepthStencilState *>(pipeline.handle)->GetDesc(&desc);
        std::lock_guard guard(lock);
        odysseyState[commands].depthState = desc;
        return;
    }
#endif
    if ((stages & api::pipeline_stage::pixel_shader) != api::pipeline_stage::pixel_shader ||
        commands->get_device()->get_api() != api::device_api::d3d11) return;
    std::lock_guard guard(lock);
    const auto item = shaders.find(pipeline.handle);
#ifdef MS_SHADER_ONLY
    if (item != shaders.end()) {
        auto &count = logged[item->second];
        if (++count == 1 || count % 300 == 0) {
            char line[160];
            std::snprintf(line, sizeof(line), "[MetalScaler TAA] PS binding CRC32=%08x count=%u", item->second,count);
            log(line);
        }
    }
#else
    odysseyState[commands].writerShader=item==shaders.end()?0:item->second;
    odysseyState[commands].shader = item == shaders.end() || !metalscaler::odyssey.recognizes(item->second) ? 0 : item->second;
#endif
}

void pipeline_states(api::command_list *commands, std::uint32_t count,
                     const api::dynamic_state *states, const std::uint32_t *values) {
    for (unsigned i=0; i<count; ++i) {
        if (states[i] != api::dynamic_state::front_stencil_reference_value) continue;
        std::lock_guard guard(lock);
        odysseyState[commands].stencilRef = values[i];
    }
}

void odyssey_bind_targets(api::command_list *commands, std::uint32_t count,
                          const api::resource_view *views, api::resource_view dsv) {
    if (commands->get_device()->get_api() != api::device_api::d3d11) return;
    std::lock_guard guard(lock);
    odysseyState[commands].hasDSV = dsv.handle != 0;
    auto &targets = odysseyState[commands].outputs;
    targets = {};
    if (views) std::copy_n(views, (std::min)(targets.size(), std::size_t(count)), targets.begin());
}

// Call while holding lock. An overflow breaks the evidence chain.
void append_pass(TraceList &list, TracePass pass) {
    if (list.overflow) return;
    if (list.passes.size() == traceLimit) {
        list.passes.clear();
        list.overflow = true;
        return;
    }
    list.passes.push_back(std::move(pass));
}

void submit_pass(api::command_list *context, const TracePass &pass) {
    submittedCopies.submit(reinterpret_cast<void *>(context->get_native()),observationEpoch,
                           pass.recordedEpoch,pass.shader,pass.copied);
#ifdef MS_CHAIN
    if (metalscaler::captureChain(observationEpoch)) {
        char line[128];
        std::snprintf(line,sizeof(line),"[MetalScaler TAA] execute=%08x epoch=%llu",
            pass.shader,(unsigned long long)observationEpoch);
        log(line);
    }
#endif
#ifdef MS_SHADOW
    if (shadow.count<4) shadow.sequence[shadow.count]=pass.shader;
    ++shadow.count;
#endif
    auto &targets = submittedResolves[context];
    if (pass.output.generation) {
        if (targets.size() == traceLimit) targets.clear();
        targets.push_back(pass.output);
        return;
    }
    for (const auto &[slot, resource] : pass.inputs) {
        if (std::none_of(targets.begin(), targets.end(), [&](const auto &out) {
                return out.intersects(resource);
            })) continue;
        if (logged[pass.shader] < 2) {
            ++logged[pass.shader];
            char line[160];
            std::snprintf(line, sizeof(line),
                          "[MetalScaler TAA] submitted composite CRC32=%08x binds overlapping resolve view at t%u",
                          pass.shader, slot);
            log(line);
        }
        return;
    }
}

bool deferred_context(api::command_list *context) {
    auto *native = reinterpret_cast<ID3D11DeviceContext *>(context->get_native());
    return native->GetType() == D3D11_DEVICE_CONTEXT_DEFERRED;
}

void note_pass(api::command_list *context, TracePass pass) {
    const bool deferred = deferred_context(context);
    std::lock_guard guard(lock);
    if (deferred) append_pass(recordingLists[context], std::move(pass));
    else submit_pass(context, pass);
}

void odyssey_close_list(api::command_list *context) {
#ifdef MS_SHADOW
    std::uint64_t history{}, sdr{};
    {
        std::lock_guard scoped(shadow.guard);
        shadow.finish(context,history,sdr);
    }
#endif
#ifdef MS_CHAIN
    end_chain(context,true);
#endif
    if (context->get_device()->get_api() != api::device_api::d3d11) return;
    std::lock_guard guard(lock);
    if (auto item = recordingLists.find(context); item != recordingLists.end()) {
        item->second.closed = true;
#ifdef MS_SHADOW
        for (auto &pass : item->second.passes) {
            if (pass.shader == 0xfe20a993) pass.copied = history && history == pass.recordedEpoch;
            if (pass.shader == 0x1416ca7a) pass.copied = sdr && sdr == pass.recordedEpoch;
        }
#endif
    }
}

void odyssey_secondary(api::command_list *destination, api::command_list *source) {
    if (destination->get_device()->get_api() != api::device_api::d3d11) return;
    std::unique_lock guard(lock);
    if (auto closed = recordingLists.find(source); closed != recordingLists.end() && closed->second.closed) {
        // ReShade reports FinishCommandList as (new list, recording context).
        finishedLists[destination] = std::move(closed->second);
        recordingLists.erase(closed);
        return;
    }
    const auto list = finishedLists.find(source);
    if (list == finishedLists.end()) return;
    // ExecuteCommandList reports (receiving context, finished list).
    if (deferred_context(destination)) {
        auto &recording = recordingLists[destination];
        recording.writers.merge(list->second.writers);
        recording.closed = false;
        if (list->second.overflow) {
            recording.overflow = true;
            recording.passes.clear();
        }
        for (const auto &pass : list->second.passes) append_pass(recording, pass);
    } else if (list->second.overflow) {
        submittedCopies.invalid = true;
        submittedResolves.erase(destination);
    } else {
#ifdef MS_SHADOW
        if(!list->second.writers.ops.empty())submitted.receive(destination->get_native());
        submitted.merge(list->second.writers);
        const auto prior=shadow.count;
#endif
        for (const auto &pass : list->second.passes) submit_pass(destination, pass);
#ifdef MS_SHADOW
        if (prior==3 && list->second.passes.size()==1 &&
            metalscaler::shadowSequence(shadow.sequence,shadow.count)) {
            auto *ctx=reinterpret_cast<ID3D11DeviceContext*>(destination->get_native());
            auto epoch=observationEpoch;
            const bool ordered=submittedCopies.accepts(ctx,epoch) && !submitted.lost;
            guard.unlock();
            std::lock_guard scoped(shadow.guard);
            if(tracing && ordered && shadow.feature && !shadow.failed && !shadow.invalid &&
                ctx==shadow.captureOwner.Get() && epoch==shadow.recorded && epoch==shadow.sceneEpoch &&
                epoch==shadow.sdrDone && epoch==shadow.historyDone && shadow.selected==epoch &&
                shadow.attempted!=epoch && epoch<=UINT_MAX &&
                shadow.resolve && shadow.resolve==shadow.views[5] && shadow.expectedRT &&
                shadow.expectedRT==uintptr_t(shadow.sdrResource.Get())){
                try {shadow.produce(ctx,epoch);}
                catch(const std::exception &e){shadow.invalidateTicket(ctx);shadow.failed=true;log(e.what());}
            }
        }
#endif
    }
}

void odyssey_draw(api::command_list *commands, bool triangle, const char *kind, unsigned count) {
    DrawState state{};
    TracePass composite{};
    std::array<metalscaler::ViewCatalog<ViewInfo>::Snapshot,10> surfaces{};
    std::uint64_t epoch{};
    {
        std::unique_lock guard(lock);
        auto item = odysseyState.find(commands);
        if (item == odysseyState.end() || !item->second.shader ||
            (!triangle && !odyssey_temporal(item->second.shader) && !odyssey_composite(item->second.shader)))
            return;
        std::unique_lock<std::recursive_mutex> work(shadow.guard,std::defer_lock);
        if(tracing && (item->second.shader==0x1416ca7a || item->second.shader==0xfe20a993)){
            auto before=observationEpoch;
            auto hash=item->second.shader;
            if(acquireRecording(guard,work)){
                item=odysseyState.find(commands);
                if(observationEpoch!=before || item==odysseyState.end() || item->second.shader!=hash){
                    ++shadow.crossed;return;
                }
                if(hash==0x1416ca7a)++shadow.recoveredSDR;else ++shadow.recoveredTAA;
            }
        }
        state = item->second;
        epoch = observationEpoch;
        if (odyssey_composite(state.shader)) {
            composite.shader = state.shader;
            const auto mask = metalscaler::odysseyInputs(state.shader);
            for (unsigned i = 0; i < 7; ++i) {
                if (!(mask & (1u << i))) continue;
                const auto slot = metalscaler::odyssey.color + i;
                if (auto v = catalog.resolve(state.ps[slot].handle))
                    composite.inputs.emplace_back(slot, v->info.range(v->generation));
            }
        }
        // Capture every declared input, even when only a subset is bound.
        // Never consult a view handle again after releasing this lock.
        for (unsigned i = 0; i < surfaces.size(); ++i) {
            const auto handle = i < 7 ? state.ps[metalscaler::odyssey.color + i] : state.outputs[i - 7];
            if (auto v = catalog.resolve(handle.handle)) surfaces[i] = *v;
        }
#ifdef MS_SHADOW
        try {if(work.owns_lock())shadow.capture(commands,epoch,state,surfaces);}
        catch(const std::exception &e){shadow.failed=true;log(e.what());}
#endif
    }
#ifdef MS_TILES
    if (state.shader==0xfe20a993) sample_tiles(commands,epoch,surfaces);
#elif defined(MS_CHAIN)
    begin_chain(commands,epoch,state,surfaces);
#endif
    if (composite.shader) {
        composite.recordedEpoch=epoch;
        if (!composite.inputs.empty()) note_pass(commands, std::move(composite));
    } else if (surfaces[7].generation) {
        note_pass(commands, {state.shader, surfaces[7].info.range(surfaces[7].generation), {}, epoch});
    }
#ifdef MS_SHADOW
    return; // No recurring pass dumps during play.
#endif
    {
        std::lock_guard guard(lock);
        static std::unordered_map<unsigned, unsigned> samples;
        auto &seen = samples[state.shader];
        if (++seen > 16 && epoch % 900 >= 32 && !metalscaler::captureChain(epoch)) return;
    }
    char line[1024];
#ifdef MS_CHAIN
    std::snprintf(line,sizeof(line),"[MetalScaler TAA] geometry=%08x epoch=%llu kind=%s count=%u",
        state.shader,(unsigned long long)epoch,kind,count);
    log(line);
#endif
    const auto &v = state.viewport;
    int pos = std::snprintf(line, sizeof(line),
        "[MetalScaler TAA] pass=%08x epoch=%llu viewport=%.0f,%.0f,%.0fx%.0f declared=%02x",
        state.shader, (unsigned long long)epoch, v.x,v.y,v.width,v.height, metalscaler::odysseyInputs(state.shader));
    constexpr const char *names[] = {"t85","t86","t87","t88","t89","t90","t91","RT0","RT1","RT2"};
    for (unsigned i=0;i<surfaces.size() && pos>=0 && std::size_t(pos)<sizeof(line);++i) {
        const auto &t = surfaces[i].info;
        if (!surfaces[i].generation) continue;
        pos += std::snprintf(line+pos,sizeof(line)-pos," %s=%llu/%ux%u/%u:%u/m%u+%u",
            names[i], (unsigned long long)surfaces[i].generation, t.width,t.height,t.allocation,t.format,t.mip,t.levels);
    }
    log(line);
    if (!observeOdysseyConstants || !odyssey_temporal(state.shader)) return;
    const auto &range = state.psConstants[6];
    const auto &ds = state.depthState;
    std::snprintf(line, sizeof(line),
        "[MetalScaler TAA] state=%08x epoch=%llu viewports=%u dsv=%u z=%u/%u stencil=%u/%u/%u/%u b6=%d offset=%llu size=%llu",
        state.shader, (unsigned long long)epoch, state.viewportCount, unsigned(state.hasDSV),
        unsigned(ds.DepthEnable), unsigned(ds.DepthFunc), unsigned(ds.StencilEnable),
        unsigned(ds.FrontFace.StencilFunc), unsigned(ds.StencilReadMask), state.stencilRef,
        !!range.buffer.handle, (unsigned long long)range.offset, (unsigned long long)range.size);
    log(line);
    if (state.shader != 0xfe20a993 || range.offset || range.size < 128) return;
    std::lock_guard guard(lock);
    const auto candidate = odysseyConstants.find(range.buffer.handle);
    if (candidate == odysseyConstants.end()) return;
    const auto &record = candidate->second;
    if (record.epoch != epoch || observationEpoch != epoch ||
        record.recordingThread != GetCurrentThreadId()) return;
    const auto &sample = record.sample;
    std::snprintf(line, sizeof(line),
        "[MetalScaler TAA] PS b6 epoch=%llu full=%ux%u low=%ux%u jitter=(%.7f,%.7f) isolation=%u",
        (unsigned long long)epoch, sample.full.width,sample.full.height,sample.low.width,sample.low.height,
        sample.jitter.x,sample.jitter.y,sample.isolation);
    log(line);
}

bool inspect_draw(api::command_list *commands, bool fixtureTriangle) {
    if ((msaaFilter && !fixtureTriangle) || commands->get_device()->get_api() != api::device_api::d3d11)
        return false;

    auto *context = reinterpret_cast<ID3D11DeviceContext *>(commands->get_native());
    ID3D11PixelShader *shader = nullptr;
    context->PSGetShader(&shader, nullptr, nullptr);
    if (!shader) return false;
    const auto handle = reinterpret_cast<std::uintptr_t>(shader);
    shader->Release();
    const bool diagnostic = msaaFilter && drawDiagnostics.fetch_add(1, std::memory_order_relaxed) < 12;
    if (diagnostic) log("[MetalScaler TAA] fullscreen draw callback and PSGetShader succeeded");
    std::uint32_t hash;
    {
        std::lock_guard guard(lock);
        const auto item = shaders.find(handle);
        if (item == shaders.end()) {
            if (diagnostic) log("[MetalScaler TAA] draw shader unavailable in pipeline callback registry");
            return false;
        }
        hash = item->second;
        if (logged[hash] >= 2) return false;
    }

    ViewSet<ID3D11ShaderResourceView> inputs;
    const UINT firstSlot = msaaFilter ? 0 : 85;
    const UINT inputCount = 3;
    context->PSGetShaderResources(firstSlot, inputCount, inputs.views.data());
    if (diagnostic) {
        char line[160];
        std::snprintf(line, sizeof(line), "[MetalScaler TAA] tracked CRC32=%08x slot presence=%d%d%d%d",
                      hash, inputs.views[0] != nullptr, inputs.views[1] != nullptr,
                      inputs.views[2] != nullptr, inputs.views[3] != nullptr);
        log(line);
    }
    ViewSet<ID3D11RenderTargetView> outputs;
    ViewSet<ID3D11DepthStencilView> depthViews;
    context->OMGetRenderTargets(UINT(outputs.views.size()), outputs.views.data(), depthViews.views.data());
    if (!outputs.views[0]) return false;

    if (msaaFilter && depthViews.views[0]) {
        const auto velocity = texture(outputs.views[0]);
        const auto depth = texture(depthViews.views[0]);
        if (velocity.desc.Format == DXGI_FORMAT_R16G16_FLOAT && depth.resource) {
            ID3D11Buffer *buffer = nullptr;
            context->PSGetConstantBuffers(0, 1, &buffer);
            {
                std::lock_guard guard(lock);
                Producer producer{velocity.resource, 0, unsigned(depth.desc.Format),
                                  depth.desc.Width, depth.desc.Height, depth.desc.SampleDesc.Count};
                if (buffer) {
                    if (auto data = backgroundTail.find(reinterpret_cast<std::uintptr_t>(buffer));
                        data != backgroundTail.end()) {
                        producer.tail = data->second;
                        producer.hasTail = producer.tail[0] == float(producer.width) &&
                                           producer.tail[1] == float(producer.height) &&
                                           std::isfinite(producer.tail[2]) && std::isfinite(producer.tail[3]);
                        backgroundTail.erase(data);
                    }
                }
                if (producerDiagnostics.fetch_add(1, std::memory_order_relaxed) < 4) {
                    char line[180];
                    D3D11_BUFFER_DESC cb{};
                    if (buffer) buffer->GetDesc(&cb);
                    std::snprintf(line, sizeof(line), "[MetalScaler TAA] producer b0 bytes=%u hasDelta=%d tail=(%.3f,%.3f,%.3f,%.3f)",
                                  cb.ByteWidth, producer.hasTail, producer.tail[0], producer.tail[1],
                                  producer.tail[2], producer.tail[3]);
                    log(line);
                }
                if (auto projection = projections.find(commands->get_device()); projection != projections.end()) {
                    if (projection->second.width == producer.width && projection->second.height == producer.height)
                        producer.projection = projection->second;
                    projections.erase(projection);
                }
                producers[commands] = producer;
            }
            if (buffer) buffer->Release();
        }
    }

    for (UINT i = 0; i != inputCount; ++i) if (!inputs.views[i]) return false;
    Producer producer{};
    if (msaaFilter) {
        const auto motion = texture(inputs.views[2]);
        std::lock_guard guard(lock);
        if (auto item = producers.find(commands); item != producers.end()) {
            if (motion.resource == item->second.velocity || motion.resource == item->second.resolvedVelocity)
                producer = item->second;
            producers.erase(item);
        }
    }
    {
        std::lock_guard guard(lock);
        if (logged[hash]++ >= 2) return false;
    }
    char line[160];
    std::snprintf(line, sizeof(line), "[MetalScaler TAA] candidate CRC32=%08x (jitter unverified)", hash);
    log(line);
    for (UINT i = 0; i != inputCount; ++i) {
        char binding[12];
        std::snprintf(binding, sizeof(binding), "t%u", firstSlot + i);
        describe(inputs.views[i], binding);
    }
    describe(outputs.views[0], "RTV0");
    if (producer.velocity) {
        std::snprintf(line, sizeof(line), "[MetalScaler TAA] producer depth DXGI=%u size=%ux%u samples=%u",
                      producer.depthFormat, producer.width, producer.height, producer.samples);
        log(line);
        if (producer.projection.width) {
            std::snprintf(line, sizeof(line), "[MetalScaler TAA] projection offset candidate=(%.6f,%.6f) pixels",
                          producer.projection.x, producer.projection.y);
            log(line);
        }
        if (producer.hasTail) {
            std::snprintf(line, sizeof(line), "[MetalScaler TAA] background PS b0 jitter delta=(%.6f,%.6f)",
                          producer.tail[2], producer.tail[3]);
            log(line);
        }
    }
    return false;
}

bool draw(api::command_list *commands, std::uint32_t vertices, std::uint32_t instances,
          std::uint32_t firstVertex, std::uint32_t firstInstance) {
#ifdef MS_SCALE70
    static thread_local bool replaying=false;
    if (replaying) return false;
#endif
    const bool triangle = vertices == 3 && instances == 1 && !firstVertex && !firstInstance;
    if (msaaFilter) return inspect_draw(commands, triangle);
    odyssey_draw(commands, triangle,"draw",vertices);
    if(tracing && vertices==4 && instances==1 && !firstVertex && !firstInstance){
        uint64_t epoch{};
        {
            std::lock_guard g(lock);
            auto it=odysseyState.find(commands);
            if(it==odysseyState.end() || it->second.shader!=0x1416ca7a)return false;
            epoch=observationEpoch;
        }
        std::lock_guard scoped(shadow.guard);
        replaying=true;
        const bool consumed=shadow.recordConsumer(commands,epoch,vertices,instances,firstVertex,firstInstance);
        replaying=false;
        if(!consumed){
            char reason[180];
            std::snprintf(reason,sizeof(reason),"SDR declined code=%u epoch=%llu sameList=%d current=%d",shadow.reason,epoch,shadow.sdrList==commands,shadow.sceneEpoch==epoch);
            log(reason);
        }
        return consumed;
    }
#ifdef MS_SCALE70
    return false;
#else
    return false;
#endif
}

bool draw_indexed(api::command_list *commands, std::uint32_t indices, std::uint32_t,
                  std::uint32_t, std::int32_t, std::uint32_t) {
    odyssey_draw(commands, false,"indexed",indices);
    return false;
}

bool draw_indirect(api::command_list *commands, api::indirect_command type, api::resource,
                   std::uint64_t, std::uint32_t, std::uint32_t) {
    if (type != api::indirect_command::draw && type != api::indirect_command::draw_indexed)
        return false;
    odyssey_draw(commands, false,"indirect",0);
    return false;
}
}

extern "C" {
#ifdef MS_SHADOW
__declspec(dllexport) const char *NAME = "MetalScaler Odyssey";
__declspec(dllexport) const char *DESCRIPTION = "Opt-in temporal reconstruction before the SDR composite.";
#else
__declspec(dllexport) const char *NAME = "MetalScaler Odyssey TAA observer";
__declspec(dllexport) const char *DESCRIPTION = "Reports D3D11 temporal pass candidates without changing rendering.";
#endif
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        wchar_t executable[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
        if (!length || length >= MAX_PATH) return FALSE;
        const auto *separator = wcsrchr(executable, L'\\');
        const auto *basename = separator ? separator + 1 : executable;
        msaaFilter = _wcsicmp(basename, L"MSAAFilter.exe") == 0;
        if (!msaaFilter && _wcsicmp(basename, L"ACOdyssey.exe") != 0) return FALSE;
        wchar_t captureFlag[2]{};
        observeOdysseyConstants = !msaaFilter &&
            GetEnvironmentVariableW(L"METALSCALER_ODYSSEY_CONSTANTS", captureFlag, 2) == 1 &&
            captureFlag[0] == L'1';
        if (!reshade::register_addon(module)) return FALSE;
        reshade::register_event<addon_event::init_pipeline>(init_pipeline);
        reshade::register_event<addon_event::destroy_pipeline>(destroy_pipeline);
#ifdef MS_SHADER_ONLY
        reshade::register_event<addon_event::bind_pipeline>(odyssey_bind_pipeline);
        log("[MetalScaler TAA] shader-only mode, no buffer or resource callbacks");
        return TRUE;
#endif
#ifdef MS_JITTER
        observeOdysseyConstants = !msaaFilter;
        reshade::register_event<addon_event::bind_pipeline_states>(pipeline_states);
        log("[MetalScaler TAA] b6 mode, 128-byte discard uploads only");
#endif
#ifdef MS_VIEWS_ONLY
        observeOdysseyConstants = false;
        log("[MetalScaler TAA] views-only mode, no Map callbacks");
#endif
        reshade::register_event<addon_event::draw>(draw);
        reshade::register_event<addon_event::destroy_command_list>(destroy_list);
        reshade::register_event<addon_event::push_descriptors>(descriptors);
        if (!msaaFilter) {
            reshade::register_event<addon_event::init_resource_view>(view_created);
            reshade::register_event<addon_event::destroy_resource_view>(view_destroyed);
            reshade::register_event<addon_event::bind_viewports>(viewports);
            reshade::register_event<addon_event::destroy_swapchain>(retire_stream);
            reshade::register_event<addon_event::present>(odyssey_present);
            reshade::register_event<addon_event::bind_pipeline>(odyssey_bind_pipeline);
            reshade::register_event<addon_event::bind_render_targets_and_depth_stencil>(odyssey_bind_targets);
            reshade::register_event<addon_event::reset_command_list>(destroy_list);
            reshade::register_event<addon_event::close_command_list>(odyssey_close_list);
            reshade::register_event<addon_event::execute_secondary_command_list>(odyssey_secondary);
            reshade::register_event<addon_event::draw_indexed>(draw_indexed);
            reshade::register_event<addon_event::draw_or_dispatch_indirect>(draw_indirect);
        }
        if (msaaFilter || observeOdysseyConstants) {
            reshade::register_event<addon_event::map_buffer_region>(map_buffer);
            reshade::register_event<addon_event::unmap_buffer_region>(unmap_buffer);
            if (msaaFilter) reshade::register_event<addon_event::resolve_texture_region>(resolve);
        }
        {
            reshade::register_event<addon_event::destroy_resource>(destroy_resource);
            reshade::register_event<addon_event::destroy_device>(destroy_device);
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        reshade::unregister_addon(module);
    }
    return TRUE;
}
