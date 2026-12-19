#include "Device/DeviceManager.h"

#include "Device/AppleUsbDiscovery.h"
#include "Device/WindowsAppleDeviceDiscovery.h"
#include "Device/UsbmuxDeviceDiscovery.h"
#include "Device/LockdownDeviceMetadata.h"
#include "Device/UsbEnvironmentProbe.h"

#include <Windows.h>

#include <algorithm>
#include <cctype>
#include <utility>

namespace iPhoneMirror::device {
namespace {

std::wstring widen(std::string_view utf8) {
    if (utf8.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(),
        static_cast<int>(utf8.size()), nullptr, 0);
    if (size <= 0) return L"<invalid UTF-8>";
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(),
        static_cast<int>(utf8.size()), result.data(), size);
    return result;
}

DeviceRecord make_presence_record(const MuxDeviceRecord& source) {
    DeviceRecord record;
    record.device_id = source.device.device_id;
    record.mux_port = source.port;
    record.usb_connected = true;
    record.state = ConnectionState::Connected;
    const auto udid = detail::canonical_device_udid(source.device.serial);
    record.udid = widen(udid.empty() ? source.device.serial : udid);
    record.connection_type = widen(source.device.connection_type.empty()
        ? "USB" : source.device.connection_type);
    record.name = L"iPhone";
    record.status = L"USB connected";
    return record;
}

void apply_cached_metadata(DeviceRecord& target, const DeviceRecord& cached) {
    target.pair_record_present = cached.pair_record_present;
    target.lockdown_accessible = cached.lockdown_accessible;
    target.state = cached.state;
    detail::preserve_cached_device_display_metadata(target, cached);
    target.status = cached.status;
}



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
    std::vector<WorkItem> work;
    work.reserve(devices.size());
    {
        std::scoped_lock metadata_lock(metadata_mutex_);
        for (const auto& [serial, source] : devices) {
            WorkItem item{};
            item.serial = serial;
            item.source = &source;
            item.record = make_presence_record(source);
            const auto cached = metadata_cache_.find(serial);
            item.had_cache = cached != metadata_cache_.end();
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
                apply_cached_metadata(item.record, item.cached_snapshot);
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
    {
        std::scoped_lock metadata_lock(metadata_mutex_);
        for (auto& item : work) {
            if (item.metadata_needed) {
                // A transient explicit refresh must not erase known
                // model/name data.
                if (!item.record.lockdown_accessible && item.had_cache) {
                    detail::preserve_cached_device_display_metadata(
                        item.record, item.cached_snapshot);
                }
                // A failed fresh read revokes cached readiness. Keep the
                // display fields, and retry unreadable devices on later polls.
                if (item.had_cache) {
                    if (item.record.device_color.empty()) item.record.device_color = item.cached_snapshot.device_color;
                    if (item.record.enclosure_color.empty() && item.record.housing_color.empty()) {
                        item.record.enclosure_color = item.cached_snapshot.enclosure_color;
                        item.record.housing_color = item.cached_snapshot.housing_color;
                    }
                }
                metadata_cache_.insert_or_assign(item.serial, item.record);
            }
            result.push_back(std::move(item.record));
        }
        WindowsAppleDeviceDiscovery::append_devices(result, physical, metadata_cache_);
    }
    return result;
}

} // namespace iPhoneMirror::device
