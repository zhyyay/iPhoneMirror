#include "Device/WindowsAppleDeviceDiscovery.h"
#include "Device/DeviceIdentity.h"


#include <Windows.h>

#include <algorithm>

namespace iPhoneMirror::device {
namespace {

std::wstring widen_ascii(std::string_view value) {
    return std::wstring(value.begin(), value.end());
}

} // namespace

void WindowsAppleDeviceDiscovery::append_devices(std::vector<DeviceRecord>& records,
    const std::vector<PhysicalAppleDevice>& physical,
    const std::unordered_map<std::string, DeviceRecord>& metadata_cache) {
    for (const auto& device : physical) {
        if (!is_apple_mobile_capture_parent_instance_id(device.instance_id)) continue;
        const auto separator = device.instance_id.rfind(L'\\');
        const auto serial = device.instance_id.substr(separator + 1);
        if (!std::all_of(serial.begin(), serial.end(), [](wchar_t c) { return c <= 127; })) continue;
        std::string ascii;
        ascii.reserve(serial.size());
        for (const auto c : serial) ascii.push_back(static_cast<char>(c));
        const auto key = DeviceIdentity::canonical_udid(ascii);
        if (key.empty()) continue;
        const auto udid = widen_ascii(key);
        if (std::any_of(records.begin(), records.end(), [&](const auto& present) {
                return present.udid == udid;
            }))
            continue;
        DeviceRecord record;
        record.udid = udid;
        record.name = device.description.empty() ? L"iPhone/iPad" : device.description;
        record.state = ConnectionState::UsbPresentNoMux;
        record.usb_connected = true;
        record.connection_type = L"USB";
        record.status = L"Detected by Windows; Apple communication unavailable";
        if (const auto cached = metadata_cache.find(key); cached != metadata_cache.end())
            detail::preserve_cached_device_display_metadata(record, cached->second);
        records.push_back(std::move(record));
    }
}


} // namespace iPhoneMirror::device
