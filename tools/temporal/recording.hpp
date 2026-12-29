#pragma once

#include <cassert>
#include <mutex>

namespace metalscaler {

enum class Acquisition { immediate, recovered, stale };

// The caller already checked the candidate under the catalog lock. Never
// wait for the recording mutex while holding the catalog. If we drop the
// catalog, discard cached iterators and recheck epoch and binding identity.
// Both locks remain held on return, including a stale result. Only consume
// newly resolved views under the locks. This performs no GPU synchronization.
template<class Revalidate>
[[nodiscard]] Acquisition acquire_recording(
    std::unique_lock<std::mutex>& catalog,
    std::unique_lock<std::recursive_mutex>& recording,
    Revalidate revalidate) {
    assert(catalog.owns_lock() && recording.mutex() && !recording.owns_lock());
    if (recording.try_lock()) return Acquisition::immediate;
    catalog.unlock();
    recording.lock();
    catalog.lock();
    return revalidate() ? Acquisition::recovered : Acquisition::stale;
}

} // namespace metalscaler
