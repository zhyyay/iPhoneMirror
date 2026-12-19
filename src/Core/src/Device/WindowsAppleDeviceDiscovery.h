#pragma once

#include "Device/DeviceManager.h"

namespace iPhoneMirror::device {

// Converts Windows PnP Apple-device evidence into catalog rows. It does not
// open USB handles or perform usbmux/Lockdown communication.
class WindowsAppleDeviceDiscovery final {
public:
    static void append_devices(std::vector<DeviceRecord>& records,
        const std::vector<PhysicalAppleDevice>& physical,
        const std::unordered_map<std::string, DeviceRecord>& metadata_cache);
};

} // namespace iPhoneMirror::device
