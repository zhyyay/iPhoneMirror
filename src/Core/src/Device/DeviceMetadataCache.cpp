#include "Device/DeviceMetadataCache.h"

#include "Device/WindowsAppleDeviceDiscovery.h"

namespace iPhoneMirror::device {

DeviceMetadataCache::Snapshot DeviceMetadataCache::snapshot() const {
    std::scoped_lock lock(mutex_);
    return records_;
}

void DeviceMetadataCache::commit_and_append(
    const std::vector<std::pair<std::string, DeviceRecord>>& updates,
    std::vector<DeviceRecord>& records,
    const std::vector<PhysicalAppleDevice>& physical_devices) {
    std::scoped_lock lock(mutex_);
    for (const auto& [identity, record] : updates)
        records_.insert_or_assign(identity, record);
    WindowsAppleDeviceDiscovery::append_devices(records, physical_devices, records_);
}

} // namespace iPhoneMirror::device
