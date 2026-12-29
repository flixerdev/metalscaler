#include "recording.hpp"

#include <cassert>
#include <future>
#include <thread>

using namespace metalscaler;

static void contended(bool advance_epoch) {
    std::mutex catalog;
    std::recursive_mutex recording;
    int epoch = 5;
    std::unique_lock access(catalog);
    std::unique_lock work(recording, std::defer_lock);
    std::promise<void> blocked;
    auto ready = blocked.get_future();
    std::thread closer([&] {
        std::lock_guard busy(recording);
        blocked.set_value();
        std::lock_guard current(catalog);
        if (advance_epoch) ++epoch;
    });
    ready.wait();
    auto result = acquire_recording(access, work, [&] {
        assert(access.owns_lock() && work.owns_lock());
        return epoch == 5;
    });
    assert(result == (advance_epoch ? Acquisition::stale : Acquisition::recovered));
    assert(access.owns_lock() && work.owns_lock());
    work.unlock();
    access.unlock();
    closer.join();
}

int main() {
    std::mutex catalog;
    std::recursive_mutex recording;
    std::unique_lock access(catalog);
    std::unique_lock work(recording, std::defer_lock);
    auto result = acquire_recording(access, work, [] { return false; });
    assert(result == Acquisition::immediate);
    assert(access.owns_lock() && work.owns_lock());
    contended(false);
    contended(true);
}
