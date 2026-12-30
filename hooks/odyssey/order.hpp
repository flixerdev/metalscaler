#pragma once
#include <mutex>
// Caller revalidates the epoch and looks up every binding again on contention.
inline bool acquireRecording(std::unique_lock<std::mutex>& catalog,std::unique_lock<std::recursive_mutex>& work){
    if(work.try_lock())return false;
    catalog.unlock();
    work.lock();
    catalog.lock();
    return true;
}
