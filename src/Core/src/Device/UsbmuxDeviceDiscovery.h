#pragma once

#include "Transport/UsbMuxClient.h"

#include <cstdint>
#include <map>
#include <string>

namespace iPhoneMirror::device {

struct MuxDeviceRecord {
    std::uint16_t port{};
    transport::MuxDevice device;
};

// Discovers Apple USB devices exposed by the standard and capture usbmuxd
// endpoints. Metadata/Lockdown enrichment remains owned by DeviceManager.
class UsbmuxDeviceDiscovery final {
public:
    [[nodiscard]] static std::map<std::string, MuxDeviceRecord, std::less<>> discover();
};

} // namespace iPhoneMirror::device
