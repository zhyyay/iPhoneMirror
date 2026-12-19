#pragma once

#include "Device/DeviceManager.h"
#include "Device/AppleUsbDiscovery.h"

#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace iPhoneMirror::device {

class DeviceMetadataCache final {
public:
    using Records = std::unordered_map<std::string, DeviceRecord>;
    using Snapshot = Records;

    [[nodiscard]] Snapshot snapshot() const;
    void commit_and_append(
        const std::vector<std::pair<std::string, DeviceRecord>>& updates,
        std::vector<DeviceRecord>& records,
        const std::vector<PhysicalAppleDevice>& physical_devices);

private:
    mutable std::mutex mutex_;
    Records records_;
};

} // namespace iPhoneMirror::device
