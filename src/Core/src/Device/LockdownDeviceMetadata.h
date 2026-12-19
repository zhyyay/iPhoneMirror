#pragma once

#include "Device/DeviceManager.h"
#include "Device/UsbmuxDeviceDiscovery.h"

namespace iPhoneMirror::device {

// Reads pairing and device metadata over an already discovered usbmux device.
// This module does not enumerate devices or own the metadata cache.
class LockdownDeviceMetadata final {
public:
    static void enrich(const MuxDeviceRecord& source, DeviceRecord& record) noexcept;
};

} // namespace iPhoneMirror::device
