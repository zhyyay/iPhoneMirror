#pragma once

#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

namespace iPhoneMirror::capture {

// Tracks device identities that are in the process of being captured or
// torn down. This service is independent of the USB transport implementation;
// callers decide which device/session types need an exclusive reservation.
class DeviceSessionReservations final {
public:
    [[nodiscard]] bool reserve(const std::string& identity) {
        if (identity.empty()) return false;
        std::scoped_lock lock(mutex_);
        return identities_.emplace(identity).second;
    }

    void release(const std::string& identity) {
        if (identity.empty()) return;
        std::scoped_lock lock(mutex_);
        identities_.erase(identity);
    }

    [[nodiscard]] std::vector<std::string> snapshot() const {
        std::scoped_lock lock(mutex_);
        return {identities_.begin(), identities_.end()};
    }

    void clear() {
        std::scoped_lock lock(mutex_);
        identities_.clear();
    }

private:
    mutable std::mutex mutex_;
    std::unordered_set<std::string> identities_;
};

} // namespace iPhoneMirror::capture
