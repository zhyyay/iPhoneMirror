#include "Device/DeviceManager.h"

#include "Device/AppleUsbDiscovery.h"
#include "Device/UsbmuxDeviceDiscovery.h"
#include "Device/LockdownDeviceMetadata.h"
#include "Device/UsbEnvironmentProbe.h"
#include "Device/DeviceMetadataCache.h"
#include "Device/DeviceRecordAssembler.h"

#include <Windows.h>

#include <algorithm>
#include <cctype>
#include <utility>

namespace iPhoneMirror::device {

DeviceManager::DeviceManager() : metadata_cache_(std::make_unique<DeviceMetadataCache>()) {}
DeviceManager::~DeviceManager() = default;

namespace {




} // namespace

std::string detail::canonical_device_udid(std::string_view serial) {
    if (serial.size() == 25 && serial[8] == '-') {
        auto compact = std::string(serial.substr(0, 8));
        compact.append(serial.substr(9));
        return canonical_device_udid(compact);
    }
    if (serial.size() != 24 && serial.size() != 40) return {};
    std::string result;
    for (const auto c : serial) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) return {};
        result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    if (result.size() == 24) result.insert(8, 1, '-');
    return result;
}


EnvironmentRecord DeviceManager::environment() const {
    return UsbEnvironmentProbe::collect();
}

std::vector<DeviceRecord> DeviceManager::refresh(bool refresh_metadata,
    const std::vector<std::string>& excluded_identities) {
    auto devices = UsbmuxDeviceDiscovery::discover();

    // Snapshot the cache decisions under the lock, then run the network-bound
    // enrichment outside so concurrent refresh/environment callers are not
    // blocked for the duration of USB/lockdownd roundtrips.
    struct WorkItem {
        std::string serial;
        const MuxDeviceRecord* source;
        DeviceRecord record;
        bool metadata_needed;
        bool had_cache;
        DeviceRecord cached_snapshot;
    };
    const auto cached_records = metadata_cache_->snapshot();
    std::vector<WorkItem> work;
    work.reserve(devices.size());
    {
        for (const auto& [serial, source] : devices) {
            WorkItem item{};
            item.serial = serial;
            item.source = &source;
            item.record = DeviceRecordAssembler::make_presence_record(source);
            const auto cached = cached_records.find(serial);
            item.had_cache = cached != cached_records.end();
            auto identity = serial;
            std::transform(identity.begin(), identity.end(), identity.begin(),
                [](unsigned char c) { return c >= 'A' && c <= 'Z'
                    ? static_cast<char>(c - 'A' + 'a') : static_cast<char>(c); });
            const auto excluded = std::find(excluded_identities.begin(),
                excluded_identities.end(), identity) != excluded_identities.end();
            item.metadata_needed = detail::needs_device_metadata_refresh(
                refresh_metadata, item.record,
                item.had_cache ? &cached->second : nullptr, excluded);
            if (item.had_cache) item.cached_snapshot = cached->second;
            if (!item.metadata_needed && item.had_cache)
                DeviceRecordAssembler::apply_cached_metadata(item.record, item.cached_snapshot);
            work.push_back(std::move(item));
        }
    }

    // Network roundtrips happen here, with no lock held.
    for (auto& item : work)
        if (item.metadata_needed)
            LockdownDeviceMetadata::enrich(*item.source, item.record);

    const auto physical = discover_physical_apple_usb_devices();
    std::vector<DeviceRecord> result;
    result.reserve(work.size());
    std::vector<std::pair<std::string, DeviceRecord>> cache_updates;
    for (auto& item : work) {
        if (item.metadata_needed) cache_updates.emplace_back(item.serial, item.record);
        result.push_back(std::move(item.record));
    }
    metadata_cache_->commit_and_append(cache_updates, result, physical);
    return result;
}

} // namespace iPhoneMirror::device
